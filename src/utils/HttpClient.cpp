#include "HttpClient.h"
#include "Config.h"
#include "Logger.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace
{
constexpr size_t MAX_RESPONSE_BYTES = 16 * 1024 * 1024;

std::string routeTelegram(const std::string& url)
{
    const std::string prefix = "https://api.telegram.org/bot";
    if (url.compare(0, prefix.size(), prefix) != 0)
        return url;

    std::string base = Config::loadProxyUrl();
    if (base.empty())
        return url;
    if (base.rfind("https://", 0) != 0)
        throw std::invalid_argument("Telegram proxy URL must use HTTPS");

    // Replace only the Telegram host. Preserve the full /bot<TOKEN>/method path.
    const auto hostEnd = url.find('/', std::string("https://").size());
    if (hostEnd == std::string::npos)
        return url;

    while (!base.empty() && base.back() == '/')
        base.pop_back();

    return base + url.substr(hostEnd);
}

std::string curlConfigQuote(const std::string& value)
{
    std::string result = "\"";
    for (char c : value)
    {
        if (c == '\r' || c == '\n' || c == '\0')
            throw std::invalid_argument("HTTP configuration contains a control character");
        if (c == '\\' || c == '"')
            result += '\\';
        result += c;
    }
    result += "\"";
    return result;
}

std::string makeCurlConfig(const std::string& originalUrl, const std::string* data)
{
    const std::string url = routeTelegram(originalUrl);
    if (url.rfind("https://", 0) != 0 && url.rfind("http://", 0) != 0)
        throw std::invalid_argument("Only HTTP and HTTPS URLs are allowed");

    std::string config;
    config += "silent\nshow-error\nlocation\nmax-time = 30\n";
    config += "url = " + curlConfigQuote(url) + "\n";

    // routeTelegram() has already rewritten Telegram URLs when a proxy is configured.
    // Therefore inspect the proxy setting, not the rewritten URL, to decide whether
    // the proxy authentication header is required. Direct Telegram calls need no secret.
    if (!Config::loadProxyUrl().empty())
    {
        const std::string secret = Config::loadProxySecret();
        if (secret.empty())
        {
            Logger::error("PROXY_SECRET is required when PROXY_URL is configured");
            throw std::runtime_error("PROXY_SECRET is required when PROXY_URL is configured");
        }
        config += "header = " + curlConfigQuote("X-Proxy-Secret: " + secret) + "\n";
    }

    if (data)
    {
        config += "request = \"POST\"\n";
        config += "header = \"Content-Type: application/x-www-form-urlencoded\"\n";
        config += "data-binary = " + curlConfigQuote(*data) + "\n";
    }
    return config;
}

#ifdef _WIN32

std::string runCurl(const std::string& config)
{
    SECURITY_ATTRIBUTES security{ sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE };
    HANDLE childInput = nullptr, parentInput = nullptr;
    HANDLE parentOutput = nullptr, childOutput = nullptr;

    if (!CreatePipe(&childInput, &parentInput, &security, 0) ||
        !CreatePipe(&parentOutput, &childOutput, &security, 0))
    {
        if (childInput) CloseHandle(childInput);
        if (parentInput) CloseHandle(parentInput);
        if (parentOutput) CloseHandle(parentOutput);
        if (childOutput) CloseHandle(childOutput);
        throw std::runtime_error("Unable to create curl communication pipes");
    }

    SetHandleInformation(parentInput, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(parentOutput, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = childInput;
    startup.hStdOutput = childOutput;
    startup.hStdError = childOutput;

    std::wstring commandLine = L"curl.exe --config -";
    PROCESS_INFORMATION process{};
    const BOOL created = CreateProcessW(nullptr, commandLine.data(), nullptr, nullptr,
        TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process);

    CloseHandle(childInput);
    CloseHandle(childOutput);
    if (!created)
    {
        CloseHandle(parentInput);
        CloseHandle(parentOutput);
        throw std::runtime_error("Unable to start curl.exe (Windows error " +
            std::to_string(GetLastError()) + ")");
    }

    size_t written = 0;
    while (written < config.size())
    {
        DWORD count = 0;
        const DWORD requested = static_cast<DWORD>(
            (std::min)(config.size() - written, size_t{ 1 << 20 }));
        if (!WriteFile(parentInput, config.data() + written, requested, &count, nullptr) || count == 0)
            break;
        written += count;
    }
    CloseHandle(parentInput);

    std::string output;
    std::array<char, 8192> buffer{};
    bool tooLarge = false;
    for (;;)
    {
        DWORD count = 0;
        if (!ReadFile(parentOutput, buffer.data(), static_cast<DWORD>(buffer.size()), &count, nullptr) || count == 0)
            break;
        if (output.size() + count > MAX_RESPONSE_BYTES)
        {
            tooLarge = true;
            TerminateProcess(process.hProcess, 1);
            break;
        }
        output.append(buffer.data(), count);
    }
    CloseHandle(parentOutput);

    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(process.hProcess, &exitCode);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);

    if (written != config.size() || tooLarge || exitCode != 0)
        return {};
    return output;
}
#else
std::string runCurl(const std::string& config)
{
    int inputPipe[2]{ -1, -1 };
    int outputPipe[2]{ -1, -1 };
    if (pipe(inputPipe) != 0 || pipe(outputPipe) != 0)
    {
        if (inputPipe[0] >= 0) { close(inputPipe[0]); close(inputPipe[1]); }
        if (outputPipe[0] >= 0) { close(outputPipe[0]); close(outputPipe[1]); }
        throw std::runtime_error("Unable to create curl communication pipes");
    }

    const pid_t child = fork();
    if (child < 0)
    {
        close(inputPipe[0]); close(inputPipe[1]);
        close(outputPipe[0]); close(outputPipe[1]);
        throw std::runtime_error("Unable to start curl");
    }

    if (child == 0)
    {
        dup2(inputPipe[0], STDIN_FILENO);
        dup2(outputPipe[1], STDOUT_FILENO);
        close(inputPipe[0]); close(inputPipe[1]);
        close(outputPipe[0]); close(outputPipe[1]);
        char executable[] = "curl";
        char option[] = "--config";
        char configInput[] = "-";
        char* const arguments[] = { executable, option, configInput, nullptr };
        execvp(executable, arguments);
        _exit(127);
    }

    close(inputPipe[0]);
    close(outputPipe[1]);

    size_t written = 0;
    while (written < config.size())
    {
        const ssize_t count = write(inputPipe[1], config.data() + written, config.size() - written);
        if (count < 0)
        {
            if (errno == EINTR) continue;
            break;
        }
        if (count == 0) break;
        written += static_cast<size_t>(count);
    }
    close(inputPipe[1]);

    std::string output;
    std::array<char, 8192> buffer{};
    bool tooLarge = false;
    for (;;)
    {
        const ssize_t count = read(outputPipe[0], buffer.data(), buffer.size());
        if (count < 0)
        {
            if (errno == EINTR) continue;
            break;
        }
        if (count == 0) break;
        if (output.size() + static_cast<size_t>(count) > MAX_RESPONSE_BYTES)
        {
            tooLarge = true;
            kill(child, SIGKILL);
            break;
        }
        output.append(buffer.data(), static_cast<size_t>(count));
    }
    close(outputPipe[0]);

    int status = 0;
    while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
    if (written != config.size() || tooLarge || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
        return {};
    return output;
}
#endif
} // namespace

std::string urlEncode(const std::string& value)
{
    std::string result;
    const char hex[] = "0123456789ABCDEF";
    for (unsigned char c : value)
    {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~')
        {
            result += static_cast<char>(c);
        }
        else
        {
            result += '%';
            result += hex[c >> 4];
            result += hex[c & 15];
        }
    }
    return result;
}

std::string HttpClient::get(const std::string& url)
{
    return runCurl(makeCurlConfig(url, nullptr));
}

std::string HttpClient::post(const std::string& url, const std::string& data)
{
    return runCurl(makeCurlConfig(url, &data));
}

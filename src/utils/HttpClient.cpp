#include "HttpClient.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

#ifdef _WIN32
#define POPEN _popen
#define PCLOSE _pclose
#define CURL_COMMAND "curl.exe"
#else
#define POPEN popen
#define PCLOSE pclose
#define CURL_COMMAND "curl"
#endif

static std::string shellQuote(const std::string& value)
{
    std::string result = "'";
    for (char c : value)
    {
        if (c == '\'')
            result += "'\\''";
        else
            result += c;
    }
    result += "'";
    return result;
}

static std::string routeTelegram(const std::string& url)
{
    const std::string prefix = "https://api.telegram.org/bot";

    if (url.compare(0, prefix.size(), prefix) != 0)
        return url;

    const char* proxy = std::getenv("PROXY_URL");
    if (!proxy || !*proxy)
        return url;

    const auto slash = url.find('/', prefix.size());
    if (slash == std::string::npos)
        return url;

    std::string base = proxy;
    while (!base.empty() && base.back() == '/')
        base.pop_back();

    return base + url.substr(slash);
}

static std::string runCurl(
    const std::string& url,
    const std::string* data)
{
    std::string command =
        std::string(CURL_COMMAND) +
        " -sS -L --max-time 30 ";

    const std::string prefix = "https://api.telegram.org/bot";
    const bool isTelegram =
        url.compare(0, prefix.size(), prefix) == 0;

    if (isTelegram)
    {
        const char* secret = std::getenv("PROXY_SECRET");
        if (!secret || !*secret)
        {
            std::fprintf(stderr, "PROXY_SECRET is missing\n");
            return "";
        }

        command += " -H " +
            shellQuote(std::string("X-Proxy-Secret: ") + secret);
    }

    if (data)
    {
        command += " -X POST";
        command += " -H 'Content-Type: application/x-www-form-urlencoded'";
        command += " --data-binary " + shellQuote(*data);
    }

    command += " " + shellQuote(routeTelegram(url));

    std::array<char, 4096> buffer{};
    std::string result;

    std::unique_ptr<FILE, decltype(&PCLOSE)>
        pipe(POPEN(command.c_str(), "r"), PCLOSE);

    if (!pipe)
        return "";

    while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe.get()))
        result += buffer.data();

    return result;
}

std::string urlEncode(const std::string& v)
{
    std::string r;
    const char h[] = "0123456789ABCDEF";

    for (unsigned char c : v)
    {
        if ((c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~')
        {
            r += static_cast<char>(c);
        }
        else
        {
            r += '%';
            r += h[c >> 4];
            r += h[c & 15];
        }
    }

    return r;
}

std::string HttpClient::get(const std::string& url)
{
    return runCurl(url, nullptr);
}

std::string HttpClient::post(
    const std::string& url,
    const std::string& data)
{
    return runCurl(url, &data);
}

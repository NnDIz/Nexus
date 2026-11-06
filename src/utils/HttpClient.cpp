#include "HttpClient.h"

#include <array>
#include <cstdio>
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
    std::string command =
        std::string(CURL_COMMAND) +
        " -s -L --max-time 15 \"" +
        url +
        "\"";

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

std::string HttpClient::post(const std::string& url, const std::string& data)
{
    std::string command =
        std::string("printf '%s' '") +
        data +
        "' | " +
        CURL_COMMAND +
        " -s -L --max-time 15 -X POST --data-binary @- \"" +
        url +
        "\"";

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

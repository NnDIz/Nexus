#pragma once
#include <string>
std::string urlEncode(const std::string& value);
class HttpClient{public:static std::string get(const std::string& url);static std::string post(const std::string& url,const std::string& data);};

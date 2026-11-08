#pragma once

#include <string>
#include <functional>

class UpdateHandler
{
public:
    using MessageCallback =
        std::function<void(long long, const std::string&)>;

    void process(
        const std::string& response,
        long long& lastUpdateId,
        const MessageCallback& callback
    );
};
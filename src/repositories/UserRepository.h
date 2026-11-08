#pragma once

#include <map>
#include <string>
#include "../models/UserSettings.h"

class UserRepository
{
public:
    explicit UserRepository(const std::string& filePath = "data/users.txt");

    void load();
    void save() const;

    UserSettings& get(long long userId);

    std::map<long long, UserSettings>& getAll();

private:
    std::string filePath;
    std::map<long long, UserSettings> users;
};
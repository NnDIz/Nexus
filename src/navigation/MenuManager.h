#pragma once

#include <string>

enum class MenuState
{
    Main,
    Weather,
    Schedule,
    Reminders,
    Tasks,
    Notes,
    Other,
    Settings,
    Help,
    CitySelection,
    NotificationTime
};

class MenuManager
{
public:
    static std::string getKeyboard(MenuState state);
    static MenuState getParent(MenuState state);
};

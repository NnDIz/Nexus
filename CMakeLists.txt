cmake_minimum_required(VERSION 3.20)

project(WeatherBot)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(WeatherBot
    src/main.cpp
    src/app/Application.cpp
    src/telegram/TelegramBot.cpp
    src/telegram/TelegramAPI.cpp
    src/utils/HttpClient.cpp
    src/utils/Config.cpp
    src/weather/WeatherAPI.cpp
    src/telegram/UpdateHandler.cpp
    src/handlers/MessageHandler.cpp
    src/handlers/CommandHandler.cpp
    src/weather/WeatherService.cpp
    src/weather/WeatherModule.cpp
    src/repositories/UserRepository.cpp 
    src/reminders/ReminderService.cpp
    src/utils/Logger.cpp
)   

target_include_directories(WeatherBot PRIVATE
    ${CMAKE_SOURCE_DIR}/libs
)

if(MSVC)
    target_compile_options(WeatherBot PRIVATE /utf-8)
endif()


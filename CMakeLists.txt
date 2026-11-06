cmake_minimum_required(VERSION 3.20)

project(WeatherBot)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(WeatherBot
    src/main.cpp
    src/telegram/TelegramBot.cpp
    src/utils/HttpClient.cpp
    src/utils/Config.cpp
    src/weather/WeatherAPI.cpp
)

target_include_directories(WeatherBot PRIVATE
    ${CMAKE_SOURCE_DIR}/libs
)

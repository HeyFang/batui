cmake_minimum_required(VERSION 3.20)

project(batui VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSTIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SQLite3 REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(batui
    src/main.cpp
    src/battery.cpp
    src/database.cpp
    src/collector.cpp
    src/activity.cpp
)

target_include_directories(batui PRIVATE include)

target_link_libraries(batui PRIVATE
    SQLite::SQLite3
    nlohmann_json::nlohmann_json    
)

target_compile_options(batui PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

install(TARGETS batui RUNTIME DESTINATION bin)

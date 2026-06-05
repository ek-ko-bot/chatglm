cmake_minimum_required(VERSION 3.16)
project(VoiceAssistant VERSION 2.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt: try Qt6 first, fall back to Qt5 for embedded compatibility
find_package(Qt6 QUIET COMPONENTS Widgets Sql Network)
if(NOT Qt6_FOUND)
    find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets Sql Network)
    set(QT_VERSION_MAJOR 5)
else()
    set(QT_VERSION_MAJOR 6)
endif()

option(BUILD_CLIENT "Build embedded client" ON)
option(BUILD_SERVER "Build PC server" ON)

add_subdirectory(common)

if(BUILD_CLIENT)
    add_subdirectory(client)
endif()

if(BUILD_SERVER)
    add_subdirectory(server)
endif()

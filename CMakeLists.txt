cmake_minimum_required(VERSION 3.20)

project(SurvivalShooterCourseProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include(CTest)

find_package(QT NAMES Qt6 Qt5 QUIET COMPONENTS Core Widgets Test)
if(QT_FOUND)
    find_package(Qt${QT_VERSION_MAJOR} QUIET COMPONENTS Core Widgets Test)
endif()

add_subdirectory(code)

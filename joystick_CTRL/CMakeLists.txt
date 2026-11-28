cmake_minimum_required(VERSION 3.21)

project(joystick_CTRL LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core)

# 🔍 SDL2 без pkg-config (модуль уже подключён из корневого CMakeLists.txt,
# повторный include безопасен — стоит include_guard)
if(NOT TARGET SDL2::Local)
    include(${CMAKE_SOURCE_DIR}/cmake/SDL2Local.cmake)
endif()

# Статическая библиотека: на Windows не нужно экспортировать символы из DLL
# и не нужно тащить в поставку ещё один .dll
add_library(joystick_CTRL STATIC
  joystick_CTRL_global.h
  joystick_ctrl.cpp
  joystick_ctrl.h
)

target_link_libraries(joystick_CTRL PUBLIC
    Qt${QT_VERSION_MAJOR}::Core
PRIVATE
    SDL2::Local
)

target_compile_definitions(joystick_CTRL PRIVATE JOYSTICK_CTRL_LIBRARY)

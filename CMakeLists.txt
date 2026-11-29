cmake_minimum_required(VERSION 3.21)

project(Magister_work VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network SerialPort Multimedia MultimediaWidgets OpenGLWidgets)

# 🔍 SDL2 — локально установленная библиотека джойстика.
# Ищется в third_party/SDL2, либо в -DSDL2_ROOT=..., либо в системе.
# Никакого pkg-config не требуется (на Windows его обычно нет).
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/SDL2Local.cmake)

add_subdirectory(joystick_CTRL)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        f_select_ctrl.h f_select_ctrl.cpp f_select_ctrl.ui
        f_select_video.h f_select_video.cpp f_select_video.ui
        video_controller.h video_controller.cpp
        mesh.h mesh.cpp
        attitude3dwidget.h attitude3dwidget.cpp
        resources.qrc
        Telemetry_Data.h
        telemetry_receiver.h telemetry_receiver.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(Magister_work
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )
else()
    add_executable(Magister_work
        ${PROJECT_SOURCES}
    )
endif()


# 🔗 Линковка библиотек
target_link_libraries(Magister_work PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
    Qt${QT_VERSION_MAJOR}::SerialPort
    Qt${QT_VERSION_MAJOR}::Multimedia
    Qt${QT_VERSION_MAJOR}::MultimediaWidgets
    Qt${QT_VERSION_MAJOR}::OpenGLWidgets
    SDL2::Local
    joystick_CTRL
)

set_target_properties(Magister_work PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

# 🚚 Чтобы .exe запускался прямо из папки сборки, кладём SDL2.dll рядом с ним.
# (Qt-шные DLL при запуске из Qt Creator берутся из PATH; для «чистой» папки
#  используйте цель install — см. ниже.)
if(WIN32 AND SDL2_DLL_LOCATION)
    add_custom_command(TARGET Magister_work POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SDL2_DLL_LOCATION}"
                "$<TARGET_FILE_DIR:Magister_work>"
        COMMENT "Копирую SDL2.dll рядом с Magister_work.exe"
        VERBATIM
    )
endif()

include(GNUInstallDirs)

install(TARGETS Magister_work
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(WIN32)
    # SDL2.dll в комплект поставки
    if(SDL2_DLL_LOCATION AND EXISTS "${SDL2_DLL_LOCATION}")
        install(FILES "${SDL2_DLL_LOCATION}"
            DESTINATION ${CMAKE_INSTALL_BINDIR})
    endif()

    # Qt DLL + плагины (platforms/qwindows.dll и т.д.) через windeployqt
    if(QT_VERSION VERSION_GREATER_EQUAL 6.3)
        qt_generate_deploy_app_script(
            TARGET Magister_work
            OUTPUT_SCRIPT deploy_script
            NO_UNSUPPORTED_PLATFORM_ERROR
        )
        install(SCRIPT ${deploy_script})
    endif()
endif()

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(Magister_work)
endif()

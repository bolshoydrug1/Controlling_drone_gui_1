#[[
  SDL2Local.cmake — подключение SDL2 без pkg-config.

  Ищет библиотеку в таком порядке:
    1. Уже подключённый target SDL2::SDL2 (например, из vcpkg/MSYS2/родительского проекта).
    2. CMake-конфиг SDL2 (sdl2-config.cmake) — он есть в официальных dev-пакетах
       SDL2, а также в vcpkg и MSYS2.
    3. Ручной поиск заголовков и библиотеки (find_path / find_library).

  Результат — интерфейсный target SDL2::Local:
      target_link_libraries(MyTarget PRIVATE SDL2::Local)

  Он сам добавляет нужные include-пути и определяет SDL_MAIN_HANDLED,
  чтобы SDL2 не подменял main() (на Windows точку входа WinMain предоставляет Qt).

  Подсказки для поиска:
      -DSDL2_ROOT=C:/путь/к/SDL2      — явный путь к распакованному SDL2
      third_party/SDL2                — вариант по умолчанию (см. scripts/fetch_sdl2.ps1)
]]

include_guard(GLOBAL)

if(TARGET SDL2::Local)
    return()
endif()

# ---------------------------------------------------------------------------
# Куда смотреть в первую очередь
# ---------------------------------------------------------------------------
set(_sdl2_hints "")
if(DEFINED SDL2_ROOT AND NOT "${SDL2_ROOT}" STREQUAL "")
    list(APPEND _sdl2_hints "${SDL2_ROOT}")
endif()
list(APPEND _sdl2_hints
    "${CMAKE_SOURCE_DIR}/third_party/SDL2"
    "${CMAKE_SOURCE_DIR}/third_party"
)

set(_sdl2_link_items "")
set(_sdl2_include_dirs "")
set(SDL2_DLL_LOCATION "")

# ---------------------------------------------------------------------------
# 1-2. Штатный поиск конфига SDL2
# ---------------------------------------------------------------------------
find_package(SDL2 CONFIG QUIET HINTS ${_sdl2_hints})

if(SDL2_FOUND AND TARGET SDL2::SDL2)
    list(APPEND _sdl2_link_items SDL2::SDL2)

    if(DEFINED SDL2_INCLUDE_DIRS AND NOT "${SDL2_INCLUDE_DIRS}" STREQUAL "")
        list(APPEND _sdl2_include_dirs ${SDL2_INCLUDE_DIRS})
    else()
        get_target_property(_sdl2_cfg_includes SDL2::SDL2 INTERFACE_INCLUDE_DIRECTORIES)
        if(_sdl2_cfg_includes)
            list(APPEND _sdl2_include_dirs ${_sdl2_cfg_includes})
        endif()
    endif()

    if(WIN32)
        get_target_property(_sdl2_imported SDL2::SDL2 IMPORTED_LOCATION)
        if(_sdl2_imported AND _sdl2_imported MATCHES "\\.dll$")
            set(SDL2_DLL_LOCATION "${_sdl2_imported}")
        endif()
    endif()

    if(DEFINED SDL2_PREFIX AND NOT "${SDL2_PREFIX}" STREQUAL "")
        message(STATUS "SDL2: найден через CMake-конфиг — ${SDL2_PREFIX}")
    else()
        message(STATUS "SDL2: найден через CMake-конфиг")
    endif()

else()
    # -----------------------------------------------------------------------
    # 3. Ручной поиск
    # -----------------------------------------------------------------------
    find_path(SDL2_INCLUDE_ROOT
        NAMES SDL2/SDL.h
        HINTS ${_sdl2_hints}
        PATH_SUFFIXES include
    )
    find_path(SDL2_INCLUDE_SUBDIR
        NAMES SDL.h
        HINTS ${_sdl2_hints}
        PATH_SUFFIXES include include/SDL2
    )
    find_library(SDL2_LIBRARY
        NAMES SDL2 SDL2-static
        HINTS ${_sdl2_hints}
        PATH_SUFFIXES lib lib/x64 lib/x86
    )
    if(WIN32)
        find_file(SDL2_DLL_FILE
            NAMES SDL2.dll
            HINTS ${_sdl2_hints}
            PATH_SUFFIXES bin lib/x64 lib/x86
        )
        if(SDL2_DLL_FILE)
            set(SDL2_DLL_LOCATION "${SDL2_DLL_FILE}")
        endif()
    endif()

    if(NOT SDL2_INCLUDE_SUBDIR OR NOT SDL2_LIBRARY)
        message(FATAL_ERROR
            "\n"
            "SDL2 не найдена.\n"
            "\n"
            "Самый простой способ — положить её внутрь проекта:\n"
            "    powershell -ExecutionPolicy Bypass -File scripts\\fetch_sdl2.ps1\n"
            "    (скачает официальный SDL2 в third_party/SDL2)\n"
            "\n"
            "Либо укажите уже установленную SDL2 явно:\n"
            "    cmake -B build -DSDL2_ROOT=C:/путь/к/SDL2\n"
        )
    endif()

    list(APPEND _sdl2_link_items "${SDL2_LIBRARY}")
    list(APPEND _sdl2_include_dirs "${SDL2_INCLUDE_ROOT}" "${SDL2_INCLUDE_SUBDIR}")

    message(STATUS "SDL2: найден вручную — ${SDL2_LIBRARY}")
endif()

list(REMOVE_DUPLICATES _sdl2_include_dirs)

# ---------------------------------------------------------------------------
# Интерфейсный target для всего проекта
# ---------------------------------------------------------------------------
add_library(SDL2::Local INTERFACE IMPORTED GLOBAL)
target_link_libraries(SDL2::Local INTERFACE ${_sdl2_link_items})
target_include_directories(SDL2::Local INTERFACE ${_sdl2_include_dirs})
target_compile_definitions(SDL2::Local INTERFACE SDL_MAIN_HANDLED)

# Кэш-переменная, чтобы путь к DLL был виден из любого каталога проекта
set(SDL2_DLL_LOCATION "${SDL2_DLL_LOCATION}" CACHE INTERNAL "Путь к SDL2.dll")

unset(_sdl2_hints)
unset(_sdl2_link_items)
unset(_sdl2_include_dirs)

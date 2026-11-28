# Controlling a drone with a joystick (Qt 6)

GUI для управления дроном с джойстика (SDL2) и приёма телеметрии по COM-порту.

---

## Что нужно установить

| Компонент | Версия | Откуда |
|---|---|---|
| Qt | 6.10.0 **MinGW 64-bit** | Qt Maintenance Tool / Online Installer |
| MinGW | 13.1.0 (`C:\Qt\Tools\mingw1310_64`) | ставится вместе с Qt |
| CMake | ≥ 3.21 | идёт в комплекте с Qt или ставится отдельно |
| Ninja | любая | `C:\Qt\Tools\Ninja` |
| SDL2 | 2.32.10 | скачивается скриптом, см. ниже |

Компилятор MSVC тоже подойдёт, но тогда нужен другой архив SDL2 (см. раздел «MSVC»).

---

## Шаг 1. Локальная SDL2 (библиотека джойстика)

Проект больше **не использует pkg-config** — на Windows его обычно нет, и именно
из-за этого исходный `CMakeLists.txt` не конфигурировался.

Библиотека кладётся прямо внутрь проекта:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\fetch_sdl2.ps1
```

Скрипт скачивает официальный `SDL2-devel-2.32.10-mingw.zip` с GitHub и
раскладывает его в `third_party\SDL2`:

```
third_party\SDL2\
├── include\SDL2\*.h        заголовки
├── lib\libSDL2.dll.a       библиотека импорта (+ libSDL2.a статическая)
├── lib\cmake\SDL2\...      CMake-конфиг, по которому всё находится
└── bin\SDL2.dll            сама библиотека для запуска
```

Дальше CMake находит её сам, без дополнительных ключей.

### Если SDL2 уже установлена

Достаточно указать путь — поддерживаются как CMake-конфиг, так и «ручная» раскладка:

```powershell
cmake -B build\win64-release -DSDL2_ROOT=C:/my/SDL2 ...
```

Системная SDL2 (vcpkg, MSYS2, дистрибутив Linux с `sdl2-config.cmake`) находится
автоматически.

---

## Шаг 2. Сборка

Одной командой:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Deploy
```

Или вручную:

```powershell
$env:PATH = "C:\Qt\6.10.0\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;$env:PATH"

cmake -S . -B build\win64-release -G Ninja `
      -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_PREFIX_PATH=C:/Qt/6.10.0/mingw_64 `
      -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe

cmake --build build\win64-release --parallel
```

## Шаг 3. Готовая папка для запуска

```powershell
cmake --install build\win64-release --prefix dist
```

Результат:

```
dist\
├── bin\Magister_work.exe     ← запускать это
├── bin\SDL2.dll              ← копируется автоматически
├── bin\Qt6*.dll, libgcc...   ← windeployqt
├── plugins\platforms\qwindows.dll
├── translations\*.qm
└── bin\qt.conf               → Prefix = ..
```

**Переносить нужно папку `dist` целиком**: `qt.conf` ссылается на `..\plugins`,
поэтому один `bin\Magister_work.exe` без соседних папок не запустится.

---

## Qt Creator

1. `Файл → Открыть файл или проект → CMakeLists.txt`.
2. Если Qt Creator помнит старую папку сборки и ругается на `PkgConfig` —
   удалите её (`build\Desktop_Qt_*`) и нажмите «Configure Project» заново.
3. Запуск из Qt Creator работает без `windeployqt`: Qt и MinGW берутся из `PATH`.

---

## Что пришлось изменить, чтобы собралось под Windows

| Было | Стало | Почему |
|---|---|---|
| `find_package(PkgConfig REQUIRED)` + `pkg_check_modules(SDL2 sdl2)` | `cmake/SDL2Local.cmake` | на Windows нет pkg-config |
| `cmake_minimum_required(VERSION 3.5)` | `3.21` | этого требуют Qt 6.10 и `qt_generate_deploy_app_script` |
| `joystick_CTRL` — `SHARED` | `STATIC` | не нужно экспортировать символы и тащить ещё одну DLL |
| — | `SDL_MAIN_HANDLED` (через `SDL2::Local`) | SDL2 иначе подменяет `main()`, а точку входа даёт Qt |
| — | post-build копирование `SDL2.dll` | чтобы `.exe` запускался из папки сборки |
| — | `qt_generate_deploy_app_script` + `install` | Qt-DLL и плагины в `dist` одной командой |

Исходники (`main.cpp`, `mainwindow.cpp`, `joystick_ctrl.cpp`, `telemetry_receiver.cpp`)
менять не потребовалось — `#include <SDL2/SDL.h>` работает как есть.

---

## Полезно знать

**Нет консоли.** `WIN32_EXECUTABLE TRUE` — окно без консоли, `qDebug()` не виден.
Чтобы видеть отладочный вывод, временно поставьте `FALSE`:

```cmake
set_target_properties(Magister_work PROPERTIES WIN32_EXECUTABLE FALSE)
```

**Джойстик не найден.** Приложение показывает предупреждение и продолжает работу —
это нормально, если геймпад не подключён.

**MSVC.** Схема та же: скачайте `SDL2-devel-<ver>-VC.zip`, распакуйте и соберите с
`-DSDL2_ROOT=C:/path/to/SDL2 -G "Visual Studio 17 2022"`. Модуль `SDL2Local.cmake`
понимает и этот вариант — там есть `lib/cmake/SDL2`.

**Обновить SDL2.** `scripts\fetch_sdl2.ps1 -Version 2.32.10 -Force`.

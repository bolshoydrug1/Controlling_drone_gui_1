<#
.SYNOPSIS
    Собирает проект под Windows (Qt 6 + MinGW + Ninja) и, при -Deploy,
    раскладывает готовую к запуску папку dist.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\build.ps1
    powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Deploy -Config Release
    powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Clean
#>
[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug')]
    [string]$Config = 'Release',

    # Где стоит Qt для MinGW. По умолчанию — из установки Qt Maintenance Tool.
    [string]$QtDir = 'C:\Qt\6.10.0\mingw_64',
    [string]$MinGWDir = 'C:\Qt\Tools\mingw1310_64',

    # Удалить папку сборки (и dist) перед сборкой
    [switch]$Clean,

    # Дополнительно выполнить установку в dist (windeployqt + SDL2.dll)
    [switch]$Deploy
)

$ErrorActionPreference = 'Stop'

$projectRoot = Split-Path $PSScriptRoot -Parent
$buildDir = Join-Path $projectRoot "build\win64-$($Config.ToLower())"

if (-not (Test-Path (Join-Path $QtDir 'bin\qmake.exe'))) {
    throw "Не найден Qt в '$QtDir'. Укажите путь: -QtDir C:\Qt\6.10.0\mingw_64"
}
if (-not (Test-Path (Join-Path $MinGWDir 'bin\g++.exe'))) {
    throw "Не найден MinGW в '$MinGWDir'. Укажите путь: -MinGWDir C:\Qt\Tools\mingw1310_64"
}

# SDL2 кладём внутрь проекта, если её ещё нет
if (-not (Test-Path (Join-Path $projectRoot 'third_party\SDL2\lib'))) {
    Write-Host "SDL2 не найдена — скачиваю ..." -ForegroundColor Yellow
    & (Join-Path $PSScriptRoot 'fetch_sdl2.ps1')
}

if ($Clean) {
    foreach ($dir in @($buildDir, (Join-Path $projectRoot 'dist'))) {
        if (Test-Path $dir) {
            Write-Host "Удаляю $dir" -ForegroundColor DarkGray
            Remove-Item $dir -Recurse -Force
        }
    }
}

# Qt и MinGW должны быть в PATH: windeployqt ищет там runtime-библиотеки
$env:PATH = "$QtDir\bin;$MinGWDir\bin;$env:PATH"

Write-Host "Конфигурация ($Config) ..." -ForegroundColor Cyan
cmake -S $projectRoot -B $buildDir -G Ninja `
    "-DCMAKE_BUILD_TYPE=$Config" `
    "-DCMAKE_PREFIX_PATH=$(($QtDir -replace '\\', '/'))" `
    "-DCMAKE_CXX_COMPILER=$(($MinGWDir -replace '\\', '/'))/bin/g++.exe"
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed ($LASTEXITCODE)" }

Write-Host "Сборка ..." -ForegroundColor Cyan
cmake --build $buildDir --parallel
if ($LASTEXITCODE -ne 0) { throw "Сборка не удалась ($LASTEXITCODE)" }

$exe = Join-Path $buildDir 'Magister_work.exe'
Write-Host "Готово: $exe" -ForegroundColor Green

if ($Deploy) {
    Write-Host "Развёртывание в dist ..." -ForegroundColor Cyan
    cmake --install $buildDir --prefix (Join-Path $projectRoot 'dist')
    if ($LASTEXITCODE -ne 0) { throw "Установка не удалась ($LASTEXITCODE)" }
    Write-Host "Запуск: $(Join-Path $projectRoot 'dist\bin\Magister_work.exe')" -ForegroundColor Green
}

<#
.SYNOPSIS
    Скачивает официальную библиотеку SDL2 (MinGW-w64, x86_64) в third_party/SDL2.

.DESCRIPTION
    Проект использует SDL2 для работы с джойстиком. На Windows нет pkg-config,
    поэтому библиотека кладётся прямо внутрь проекта — CMake находит её сам
    (см. cmake/SDL2Local.cmake).

    После запуска появится:
        third_party/SDL2/include/SDL2/*.h
        third_party/SDL2/lib/libSDL2.a, libSDL2.dll.a, libSDL2main.a, cmake/SDL2/...
        third_party/SDL2/bin/SDL2.dll

.PARAMETER Version
    Версия SDL2. По умолчанию 2.32.10 (последняя ветка 2.32.x со старым SDL2 API).

.PARAMETER Force
    Перекачать, даже если third_party/SDL2 уже существует.

.EXAMPLE
    powershell -ExecutionPolicy Bypass -File scripts\fetch_sdl2.ps1
#>
[CmdletBinding()]
param(
    [string]$Version = '2.32.10',
    [string]$Arch = 'x86_64-w64-mingw32',
    [switch]$Force
)

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$projectRoot = Split-Path $PSScriptRoot -Parent
$destDir = Join-Path $projectRoot 'third_party\SDL2'

if ((Test-Path (Join-Path $destDir 'lib')) -and -not $Force) {
    Write-Host "SDL2 уже на месте: $destDir" -ForegroundColor Green
    Write-Host "Перекачать принудительно: -Force" -ForegroundColor DarkGray
    return
}

$assetName = "SDL2-devel-$Version-mingw.zip"
$url = "https://github.com/libsdl-org/SDL/releases/download/release-$Version/$assetName"

Write-Host "Скачиваю SDL2 $Version ..." -ForegroundColor Cyan
Write-Host "  $url" -ForegroundColor DarkGray

$tmpRoot = Join-Path ([System.IO.Path]::GetTempPath()) ("sdl2_" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force -Path $tmpRoot | Out-Null

try {
    $zipPath = Join-Path $tmpRoot $assetName
    Invoke-WebRequest -Uri $url -OutFile $zipPath -UseBasicParsing

    Write-Host "Распаковываю ..." -ForegroundColor Cyan
    Expand-Archive -Path $zipPath -DestinationPath $tmpRoot -Force

    # В архиве: SDL2-devel-<ver>-mingw/SDL2-<ver>/<arch>/{include,lib,bin}
    $archDir = Get-ChildItem -Path $tmpRoot -Recurse -Directory |
               Where-Object { $_.Name -eq $Arch } |
               Select-Object -First 1

    if (-not $archDir) {
        throw "В архиве не найдена папка $Arch. Структура архива изменилась?"
    }

    if (Test-Path $destDir) { Remove-Item $destDir -Recurse -Force }
    New-Item -ItemType Directory -Force -Path $destDir | Out-Null

    foreach ($sub in 'include', 'lib', 'bin') {
        $src = Join-Path $archDir.FullName $sub
        if (Test-Path $src) {
            Copy-Item -Path $src -Destination $destDir -Recurse -Force
        }
    }

    # Копия лицензии — чтобы было понятно происхождение файлов
    $license = Get-ChildItem -Path $tmpRoot -Recurse -File -Filter 'LICENSE.txt' |
               Select-Object -First 1
    if ($license) { Copy-Item $license.FullName (Join-Path $destDir 'LICENSE.txt') -Force }
}
finally {
    if (Test-Path $tmpRoot) { Remove-Item $tmpRoot -Recurse -Force -ErrorAction SilentlyContinue }
}

$check = Join-Path $destDir 'lib\cmake\SDL2\sdl2-config.cmake'
if (Test-Path $check) {
    Write-Host "Готово: $destDir" -ForegroundColor Green
} else {
    Write-Warning "SDL2 распакована, но CMake-конфиг не найден ($check). CMake всё равно попробует найти её вручную."
}

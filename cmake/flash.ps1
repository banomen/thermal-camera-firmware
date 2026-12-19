# Downloads portable CMake and Ninja once, then builds and flashes. CMake itself downloads the compiler and OpenOCD.
param([ValidateSet("board", "discovery")][string]$Target = "board")

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue" # the progress bar makes Invoke-WebRequest many times slower
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$Root = Split-Path $PSScriptRoot
$Tools = Join-Path $Root ".tools"

function Get-Tool($Name, $Version, $Sha256)
{
    $Folder = Join-Path $Tools $Name
    if (Test-Path "$Folder\.version") { return }

    $File = "xpack-$Name-$Version-win32-x64.zip"
    $Archive = Join-Path $Tools $File
    Write-Host "Скачивание $Name $Version (только при первом запуске)"
    New-Item -ItemType Directory -Force $Tools | Out-Null
    Invoke-WebRequest -UseBasicParsing "https://github.com/xpack-dev-tools/$Name-xpack/releases/download/v$Version/$File" -OutFile $Archive
    if ((Get-FileHash $Archive -Algorithm SHA256).Hash -ne $Sha256) { Remove-Item $Archive; throw "Контрольная сумма $File не совпала" }

    foreach ($Old in $Folder, "$Tools\xpack-$Name-$Version") { if (Test-Path $Old) { Remove-Item -Recurse -Force $Old } }
    Expand-Archive $Archive $Tools
    Rename-Item "$Tools\xpack-$Name-$Version" $Name
    Remove-Item $Archive
    Set-Content "$Folder\.version" $Version
}

try
{
    Get-Tool "cmake" "3.31.9-1" "fbb9233a1a16347ca58ae874d2c148a5744b9358607fe16abb665637a05567e3"
    Get-Tool "ninja-build" "1.13.1-1" "e14c3879dc5d6d4d69e89da5e8c9f3e7ca2c37194283631e56f6b3d90cad7af4"
}
catch
{
    Write-Host "Не удалось подготовить инструменты: $_" -ForegroundColor Red
    exit 1
}

$env:PATH = "$Tools\cmake\bin;$Tools\ninja-build\bin;$env:PATH"
Set-Location $Root
$Device = @{ board = "stm32f303cb"; discovery = "stm32f303vc" }[$Target]
cmake -S . -B "build/$Target" -G Ninja -DCMAKE_BUILD_TYPE=Debug "-DDEVICE=$Device"
if ($LASTEXITCODE -eq 0) { cmake --build "build/$Target" --target flash }
if ($LASTEXITCODE -ne 0)
{
    Write-Host ""
    Write-Host "Прошивка не выполнена. Если сборка прошла, а OpenOCD не нашёл ST-LINK, проверьте кабель и драйвер" -ForegroundColor Red
    Write-Host "ST-LINK (STSW-LINK009) и закройте другие программы, которые его используют." -ForegroundColor Red
    exit 1
}
Write-Host "Готово: прошивка записана, плата запущена." -ForegroundColor Green

@echo off
setlocal
cd /d "%~dp0"

set "VISE_SDK_DIR=%~1"
if not defined VISE_SDK_DIR if exist "%~dp0..\GTAVI+\vise\sdk\include\vise_game.hpp" set "VISE_SDK_DIR=%~dp0..\GTAVI+\vise\sdk"

if not defined VISE_SDK_DIR (
    echo VISE SDK not found. Pass its SDK directory as the first argument.
    echo Example: build.bat "C:\path\to\VISE\sdk"
    exit /b 1
)
if not exist "%VISE_SDK_DIR%\include\vise_game.hpp" (
    echo The VISE SDK must contain include\vise_game.hpp.
    exit /b 1
)

set "BUILD_DIR=%~dp0bin\build"
set "SETUP_NAME=LeonidaCord-Setup.exe"

where cmake >nul 2>nul || (echo cmake is not on PATH. & exit /b 1)

cmake -S . -B "%BUILD_DIR%" -A x64 "-DLEONIDACORD_VISE_SDK:PATH=%VISE_SDK_DIR%" || exit /b 1
cmake --build "%BUILD_DIR%" --config Release || exit /b 1

set "ISCC=%ProgramFiles%\Inno Setup 7\ISCC.exe"
if not exist "%ISCC%" set "ISCC=%ProgramFiles(x86)%\Inno Setup 7\ISCC.exe"
if not exist "%ISCC%" set "ISCC=%LOCALAPPDATA%\Programs\Inno Setup 7\ISCC.exe"
if not exist "%ISCC%" set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" set "ISCC=%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" (
    echo Inno Setup 6 not found, skipping the installer.
    exit /b 0
)

"%ISCC%" /Q "/DPayloadDir=%BUILD_DIR%\Release" installer\LeonidaCord.iss || exit /b 1
echo Installer: %~dp0bin\%SETUP_NAME%

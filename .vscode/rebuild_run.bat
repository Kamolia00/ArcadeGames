@echo off
setlocal
REM Close any running game so Windows releases the lock on dist\ArcadeGames.exe.
taskkill /F /IM ArcadeGames.exe >nul 2>&1

REM Build the project with the CMake that configured these build folders.
"C:\Program Files\JetBrains\CLion 2025.2.3\icpc\CLion 2025.2.3\bin\cmake\win\x64\bin\cmake.exe" --build "%~dp0..\cmake-build-release" --target ArcadeGames -j
if errorlevel 1 (
    echo.
    echo Build FAILED - game was not launched.
    exit /b 1
)

REM Launch the freshly built exe.
start "" "%~dp0..\dist\ArcadeGames.exe"

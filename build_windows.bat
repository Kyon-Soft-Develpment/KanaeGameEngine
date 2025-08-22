@echo off
color 0B
echo.
echo.
echo    _  __     _    _   _    _    _____
echo   ^| ^|/ /    / \  ^| \ ^| ^|  / \  ^| ____^|
echo   ^| ' /    / _ \ ^|  \^| ^| / _ \ ^|  _^|  
echo   ^| . \   / ___ \^| ^|\  ^|/ ___ \^| ^|___ 
echo   ^|_^|\_\ /_/   \_\_^| \_/_/   \_\____^|
echo.
echo                    Kyon Soft Kanae Engine --Chaos Ver 0.5
echo                  Kyon Soft and Kanae Engine property of Maxim Lamas 
echo.
echo ================================================================================
echo                         Building Kanae Engine for Windows...
echo ================================================================================
echo.

REM Ask user confirmation before continuing
set /p continue="Do you want to continue with the build? (y/N): "
if /i not "%continue%"=="y" if /i not "%continue%"=="yes" (
    echo Build cancelled by user.
    pause
    exit /b 0
)

echo Continuing with build...

REM Kill any lingering processes
taskkill /f /im git.exe >nul 2>&1
taskkill /f /im cmake.exe >nul 2>&1
taskkill /f /im msbuild.exe >nul 2>&1

REM Create unique build directory with timestamp
set BUILD_DIR=build_%date:~10,4%%date:~4,2%%date:~7,2%_%time:~0,2%%time:~3,2%%time:~6,2%
set BUILD_DIR=%BUILD_DIR: =0%

echo Creating build directory: %BUILD_DIR%
mkdir %BUILD_DIR%

cd %BUILD_DIR%

REM Configure with CMake (using Visual Studio generator)
echo Configuring project...
"C:\Program Files\CMake\bin\cmake.exe" .. -G "Visual Studio 17 2022" -A x64 -DKANAE_BUILD_EXAMPLES=ON

if %ERRORLEVEL% neq 0 (
    echo CMake configuration failed!
    pause
    exit /b 1
)

REM Build the project
echo Building project...
"C:\Program Files\CMake\bin\cmake.exe" --build . --config Release

if %ERRORLEVEL% neq 0 (
    echo Build failed!
    pause
    exit /b 1
)

echo.
echo ================================================================================
echo                            BUILD COMPLETED SUCCESSFULLY!
echo ================================================================================
echo.
echo                               ___  _  __
echo                              / _ \^| ^|/ /
echo                             ^| ^| ^| ^| ' / 
echo                             ^| ^|_^| ^| . \ 
echo                              \___/^|_^|\_\
echo.
echo                    Executable location: %BUILD_DIR%\Release\KanaeLauncher.exe
echo                           Ready to launch Kanae engine!
echo.
echo ================================================================================
echo.
pause
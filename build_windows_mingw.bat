@echo off
echo Building Kanae Game Engine for Windows (MinGW)...

REM Check if build directory exists
if not exist build_mingw (
    echo Creating build directory...
    mkdir build_mingw
)

cd build_mingw

REM Configure with CMake (using MinGW Makefiles)
echo Configuring project...
cmake .. -G "MinGW Makefiles" -DKANAE_BUILD_EXAMPLES=ON -DCMAKE_BUILD_TYPE=Release

if %ERRORLEVEL% neq 0 (
    echo CMake configuration failed!
    pause
    exit /b 1
)

REM Build the project
echo Building project...
cmake --build .

if %ERRORLEVEL% neq 0 (
    echo Build failed!
    pause
    exit /b 1
)

echo.
echo Build completed successfully!
echo Executable location: build_mingw\KanaeLauncher.exe
echo.
pause
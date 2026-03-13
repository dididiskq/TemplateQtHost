@echo off
echo Building Qt6 Industrial Framework...

set BUILD_TYPE=Release
if "%1"=="debug" set BUILD_TYPE=Debug

if not exist build mkdir build
cd build

cmake .. -G "Visual Studio 17 2022" -DCMAKE_PREFIX_PATH="%QT_DIR%" -DCMAKE_BUILD_TYPE=%BUILD_TYPE%
if errorlevel 1 (
    echo CMake configuration failed!
    cd ..
    exit /b 1
)

cmake --build . --config %BUILD_TYPE% --parallel %NUMBER_OF_PROCESSORS%
if errorlevel 1 (
    echo Build failed!
    cd ..
    exit /b 1
)

echo Build completed successfully!
cd ..

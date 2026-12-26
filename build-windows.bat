@echo off
echo ============================================
echo   Building Morton Rig (Standalone + VST3)
echo ============================================
where git >nul 2>nul
if errorlevel 1 (
    echo [ERROR] Git is not installed or not in PATH. Install Git from https://git-scm.com/
    pause
    exit /b 1
)
where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake is not installed or not in PATH. Install CMake from https://cmake.org/
    pause
    exit /b 1
)

cmake -B build -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 (
    echo [ERROR] CMake configure failed. Make sure Visual Studio 2022 C++ workload is installed.
    pause
    exit /b 1
)

cmake --build build --config Release --parallel
if errorlevel 1 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)

echo.
echo [SUCCESS] Build complete!
echo Standalone App: build\MortonRigVST3_artefacts\Release\Standalone\Morton Rig.exe
echo VST3 Plugin:    C:\Program Files\Common Files\VST3\Morton Rig.vst3
echo.
pause

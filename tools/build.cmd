@echo off
setlocal
cd /d "%~dp0.."
set "VS="
for /f "delims=" %%V in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath') do set "VS=%%V"
if not defined VS (
    echo Install Visual Studio with MSVC x64 and CMake tools. 1>&2
    exit /b 1
)
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
rem Ninja must parse the same localized /showIncludes prefix CMake detects.
chcp 65001 >nul
set "TOOLS=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%TOOLS%\CMake\bin;%TOOLS%\Ninja;%PATH%"
set "QT=%~1"
if not defined QT if exist "%CD%\build\qt-static\install\lib\Qt6Core.lib" set "QT=%CD%\build\qt-static\install"
if not defined QT set "QT=%QTDIR%"
if not defined QT (
    echo Pass the Qt MSVC x64 prefix, set QTDIR, or run tools\build-qt-static.ps1 first. 1>&2
    exit /b 1
)
set "OUT=%~2"
if not defined OUT if exist "%QT%\plugins\platforms\qwindows.lib" set "OUT=build\native"
if not defined OUT set "OUT=build\desktop"
set "TESTS=%~3"
if not defined TESTS set "TESTS=ON"
set "PATH=%QT%\bin;%PATH%"
cmake -S . -B "%OUT%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT%" -DRECEIPT_TESTS=%TESTS% || exit /b 1
cmake --build "%OUT%" --parallel 6 || exit /b 1
if /i "%TESTS%"=="ON" (
    ctest --test-dir "%OUT%" --output-on-failure || exit /b 1
)

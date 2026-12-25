@echo off
chcp 65001 >nul
setlocal EnableExtensions DisableDelayedExpansion

rem Keep double-click builds reviewable; subroutine output is preserved even on failure.
for %%I in ("%~dp0..\..") do set "PROJECT_DIR=%%~fI"
if not exist "%PROJECT_DIR%\.build" mkdir "%PROJECT_DIR%\.build"
if not exist "%PROJECT_DIR%\.build" (
    echo [ERROR] Cannot create build log directory: "%PROJECT_DIR%\.build"
    if not "%POWERCOMMTOOLS_NO_PAUSE%"=="1" pause
    exit /b 1
)
set "BUILD_LOG=%PROJECT_DIR%\.build\build-win.log"
echo [INFO] Building. The result will be shown when the build finishes.
echo [INFO] Full log: "%BUILD_LOG%"
set "SUITE_APPS=PowerCommTools PowerComm104 PowerComm61850 PowerCommModbus PowerComm103 PowerCommFiles PowerCommNetwork"
set "BUILD_COMPLETED="
call :run_build %* > "%BUILD_LOG%" 2>&1
set "BUILD_RESULT=%ERRORLEVEL%"
type "%BUILD_LOG%"
echo.
echo [INFO] Full log: "%BUILD_LOG%"
if "%BUILD_RESULT%"=="0" (
    if defined BUILD_COMPLETED for %%A in (%SUITE_APPS%) do (
        for %%F in ("%INSTALL_DIR%\bin\%%A.exe") do if exist "%%~fF" echo [OUTPUT] "%%~fF"  Modified: %%~tF  Size: %%~zF bytes
    )
) else (
    echo [ERROR] Build failed with exit code %BUILD_RESULT%. See the log above.
)
if not "%POWERCOMMTOOLS_NO_PAUSE%"=="1" pause
exit /b %BUILD_RESULT%

:run_build

rem ============================================================
rem PowerCommTools Windows build: Visual Studio 2022 MSVC x64 and CMake.
rem Keep this batch file ASCII with CRLF endings. CMD may misread non-ASCII
rem command text when the console code page changes during a batch call.
rem PowerShell 7 is preferred, with Windows PowerShell as a fallback.
rem Executables and Qt runtime DLLs are installed under install\bin.
rem
rem Usage: build.bat [Release/Debug] [clean] [-qt QtDir] [-jobs N] [-install-dir Dir]
rem   Release       Default build configuration.
rem   Debug         Build with debug information.
rem   clean         Remove this script's build tree before configuring.
rem   -qt           Override automatic Qt 6.10 or later detection.
rem   -jobs         Build concurrency, defaulting to the CPU count.
rem   -install-dir  Override the installation directory.
rem ============================================================

rem This script is in install\bin, two levels below the repository root.
for %%I in ("%~dp0..\..") do set "PROJECT_DIR=%%~fI"
set "INSTALL_DIR=%PROJECT_DIR%\install"
set "ALTERNATE_INSTALL_ARG=-AllowAlternate"

set "BUILD_CONFIG=Release"
set "CLEAN_BUILD=0"
set "QT_DIR_ARG="
set "BUILD_JOBS=%NUMBER_OF_PROCESSORS%"
if not defined BUILD_JOBS set "BUILD_JOBS=4"

:parse_args
if "%~1"=="" goto :args_done
set "ARG=%~1"
if /i "%ARG%"=="release" (
    set "BUILD_CONFIG=Release"
    shift
    goto :parse_args
)
if /i "%ARG%"=="debug" (
    set "BUILD_CONFIG=Debug"
    shift
    goto :parse_args
)
if /i "%ARG%"=="clean" (
    set "CLEAN_BUILD=1"
    shift
    goto :parse_args
)
if /i "%ARG%"=="-qt" (
    if "%~2"=="" goto :bad_usage
    set "QT_DIR_ARG=%~2"
    shift
    shift
    goto :parse_args
)
if /i "%ARG%"=="-jobs" (
    if "%~2"=="" goto :bad_usage
    set "BUILD_JOBS=%~2"
    shift
    shift
    goto :parse_args
)
if /i "%ARG%"=="-install-dir" (
    if "%~2"=="" goto :bad_usage
    for %%I in ("%~2") do set "INSTALL_DIR=%%~fI"
    set "ALTERNATE_INSTALL_ARG="
    shift
    shift
    goto :parse_args
)
if /i "%ARG%"=="-h" goto :usage
if /i "%ARG%"=="--help" goto :usage
if /i "%ARG%"=="help" goto :usage
echo [ERROR] Unrecognized argument: "%ARG%"
goto :bad_usage

:args_done
if /i "%BUILD_CONFIG%"=="Debug" (
    set "CONFIG_LOWER=debug"
) else (
    set "CONFIG_LOWER=release"
)
set "BUILD_DIR=%PROJECT_DIR%\.build\windows-local-%CONFIG_LOWER%"

echo [INFO] Project directory: "%PROJECT_DIR%"
echo [INFO] Configuration: %BUILD_CONFIG%
echo [INFO] Install directory: "%INSTALL_DIR%"

pushd "%PROJECT_DIR%"

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake was not found. Install CMake 3.22 or later and add it to PATH.
    goto :fail
)

call :setup_msvc
if errorlevel 1 goto :fail

call :setup_powershell

call :resolve_qt
if errorlevel 1 goto :fail

rem Match the Visual Studio 17 2022 x64 generator in CMakePresets.json.
set GEN_ARGS=-G "Visual Studio 17 2022" -A x64
set CONFIG_ARG=--config %BUILD_CONFIG%

if "%CLEAN_BUILD%"=="1" (
    if exist "%BUILD_DIR%" (
        echo [INFO] Cleaning build directory: "%BUILD_DIR%"
        rmdir /s /q "%BUILD_DIR%"
    )
)

if exist "%BUILD_DIR%\build.ninja" (
    echo [ERROR] The build tree uses another generator. Run: build.bat %BUILD_CONFIG% clean
    goto :fail
)

rem A Visual Studio update may remove tools stored by an earlier build.
cmake "-DBUILD_DIR:PATH=%BUILD_DIR%" -P "%PROJECT_DIR%\cmake\windowsbuildcache.cmake"
if errorlevel 1 goto :fail

rem Reconfigure even with an existing cache so older builds also enable all six tools.
echo [INFO] Configuring the workbench and all six tools ...
cmake -S "%PROJECT_DIR%" -B "%BUILD_DIR%" %GEN_ARGS% -DCMAKE_INSTALL_PREFIX="%INSTALL_DIR%" %QT_ARGS% ^
    -DPOWERCOMMTOOLS_BUILD_SUITE=ON -DPOWERCOMMTOOLS_BUILD_IEC104_APP=ON ^
    -DPOWERCOMMTOOLS_BUILD_IEC61850_APP=ON -DPOWERCOMMTOOLS_BUILD_MODBUS_APP=ON ^
    -DPOWERCOMMTOOLS_BUILD_IEC103_APP=ON
if errorlevel 1 goto :fail

rem Share the requested concurrency between MSBuild projects and compiler processes.
rem CL applies /MP to both C and C++ without changing the persistent CMake cache.
set /a "MSBUILD_JOBS=(BUILD_JOBS+1)/2" >nul 2>&1
if not defined MSBUILD_JOBS goto :bad_jobs
if %MSBUILD_JOBS% LSS 1 goto :bad_jobs
set "COMPILER_JOBS=2"
if %MSBUILD_JOBS%==1 if %BUILD_JOBS%==1 set "COMPILER_JOBS=1"
set "CL=%CL% /MP%COMPILER_JOBS%"
set "TOOLCHAIN_CLEAN_MARKER=%BUILD_DIR%\.toolchain-clean-required"
set "TOOLCHAIN_CLEAN_ARG="
if exist "%TOOLCHAIN_CLEAN_MARKER%" (
    echo [INFO] Cleaning stale build outputs before rebuilding with the current MSVC toolchain ...
    set "TOOLCHAIN_CLEAN_ARG=--clean-first"
)
echo [INFO] Building with %MSBUILD_JOBS% parallel projects and %COMPILER_JOBS% compiler tasks per project ...
cmake --build "%BUILD_DIR%" %CONFIG_ARG% --parallel %MSBUILD_JOBS% %TOOLCHAIN_CLEAN_ARG% ^
    --target powercommtools powercomm104 powercomm61850 powercommmodbus powercomm103 powercommfiles powercommnetwork
if errorlevel 1 goto :fail
if defined TOOLCHAIN_CLEAN_ARG (
    del "%TOOLCHAIN_CLEAN_MARKER%"
    if exist "%TOOLCHAIN_CLEAN_MARKER%" goto :fail
)

rem Check the destination before CMake starts replacing any files in it.
set "RESOLVED_INSTALL_DIR="
for /f "usebackq delims=" %%I in (`""%PS_EXE%" -NoProfile -ExecutionPolicy Bypass -File "%PROJECT_DIR%\cmake\windowsinstallprefix.ps1" -InstallDir "%INSTALL_DIR%" -Configuration %BUILD_CONFIG% -Applications "%SUITE_APPS%" %ALTERNATE_INSTALL_ARG%"`) do set "RESOLVED_INSTALL_DIR=%%I"
if not defined RESOLVED_INSTALL_DIR goto :fail
set "INSTALL_DIR=%RESOLVED_INSTALL_DIR%"
echo [INFO] Installing to "%INSTALL_DIR%" ...
cmake --install "%BUILD_DIR%" %CONFIG_ARG% --prefix "%INSTALL_DIR%"
if errorlevel 1 (
    echo [ERROR] Installation failed. A running application may be using files in "%INSTALL_DIR%\bin".
    echo [INFO] If the log reports a file access error, close the application using it and retry.
    echo [INFO] To keep it running, use -install-dir with a separate installation directory.
    goto :fail
)

set "MISSING_EXE="
for %%A in (%SUITE_APPS%) do (
    if exist "%INSTALL_DIR%\bin\%%A.exe" (
        echo [OK] "%INSTALL_DIR%\bin\%%A.exe"
    ) else (
        echo [ERROR] Missing executable: "%INSTALL_DIR%\bin\%%A.exe"
        set "MISSING_EXE=1"
    )
)
if not exist "%INSTALL_DIR%\libexec\libredwg\dwg2dxf.exe" (
    echo [ERROR] Missing decoder: "%INSTALL_DIR%\libexec\libredwg\dwg2dxf.exe"
    set "MISSING_EXE=1"
)
if defined MISSING_EXE (
    echo [ERROR] The installation is incomplete. See the build log above.
    goto :fail
)

set "BUILD_COMPLETED=1"
popd
echo.
echo [OK] Executables installed in "%INSTALL_DIR%\bin"
exit /b 0

:bad_jobs
echo [ERROR] -jobs must be a positive integer.
:fail
popd
echo [ERROR] Build failed. See the log above.
exit /b 1

:usage
echo Usage: build.bat [Release/Debug] [clean] [-qt QtDir] [-jobs N] [-install-dir Dir]
echo Examples: build.bat
echo       build.bat Debug -jobs 8
echo       build.bat Release clean -qt C:\Qt\6.10.3\msvc2022_64
echo       build.bat -install-dir "%PROJECT_DIR%\install\alternate"
exit /b 0

:bad_usage
echo Usage: build.bat [Release/Debug] [clean] [-qt QtDir] [-jobs N] [-install-dir Dir]
exit /b 1

rem ---------- Subroutines ----------

:setup_msvc
set "VS_INSTALL="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [ERROR] vswhere.exe was not found. Install Visual Studio 2022 with Desktop development with C++.
    exit /b 1
)
set "VS_PROBE_FILE=%TEMP%\powercommtools_findvs.txt"
"%VSWHERE%" -latest -version "[17.0,18.0)" -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%VS_PROBE_FILE%"
if errorlevel 1 (
    del "%VS_PROBE_FILE%" >nul 2>nul
    echo [ERROR] Visual Studio detection failed. See the vswhere error above.
    exit /b 1
)
if exist "%VS_PROBE_FILE%" (
    set /p VS_INSTALL=<"%VS_PROBE_FILE%"
    del "%VS_PROBE_FILE%" >nul 2>nul
)
if not defined VS_INSTALL (
    echo [ERROR] Visual Studio 2022 with MSVC x64 tools was not found.
    echo [INFO] Install or repair Desktop development with C++ in Visual Studio Installer.
    exit /b 1
)
set "VCVARS=%VS_INSTALL%\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
    echo [ERROR] vcvars64.bat was not found: "%VCVARS%"
    exit /b 1
)
call "%VCVARS%" >nul
if errorlevel 1 (
    echo [ERROR] Failed to initialize the MSVC x64 build environment.
    exit /b 1
)
where cl.exe >nul 2>nul
if errorlevel 1 (
    echo [ERROR] cl.exe was not found after initializing MSVC.
    echo [INFO] Install or repair the MSVC v143 x64/x86 build tools in Visual Studio Installer.
    exit /b 1
)
echo [INFO] MSVC environment: "%VS_INSTALL%"
exit /b 0

:resolve_qt
set "QT_ARGS="
if defined QT_DIR_ARG (
    call :check_qt "%QT_DIR_ARG%"
    if errorlevel 1 exit /b 1
    set QT_ARGS=-DCMAKE_PREFIX_PATH="%QT_DIR_ARG%"
    exit /b 0
)
if defined QT_DIR (
    call :check_qt "%QT_DIR%"
    if errorlevel 1 exit /b 1
    set QT_ARGS=-DCMAKE_PREFIX_PATH="%QT_DIR%"
    exit /b 0
)
if defined CMAKE_PREFIX_PATH exit /b 0

call :detect_qt
if not defined DETECTED_QT (
    echo [ERROR] Qt 6.10 or later was not found. Specify its directory with -qt.
    echo [INFO] Example: build.bat -qt C:\Qt\6.10.3\msvc2022_64
    exit /b 1
)
call :check_qt "%DETECTED_QT%"
if errorlevel 1 exit /b 1
set QT_ARGS=-DCMAKE_PREFIX_PATH="%DETECTED_QT%"
exit /b 0

:check_qt
if not exist "%~1\lib\cmake\Qt6\Qt6Config.cmake" (
    echo [ERROR] Invalid Qt directory, missing lib\cmake\Qt6\Qt6Config.cmake: "%~1"
    exit /b 1
)
exit /b 0

:setup_powershell
rem Prefer PowerShell 7, falling back to Windows PowerShell 5.1.
set "PS_EXE=powershell"
where pwsh >nul 2>nul
if not errorlevel 1 (
    set "PS_EXE=pwsh"
) else if exist "%ProgramFiles%\PowerShell\7\pwsh.exe" (
    set "PS_EXE=%ProgramFiles%\PowerShell\7\pwsh.exe"
)
echo [INFO] PowerShell: "%PS_EXE%"
exit /b 0

:detect_qt
set "DETECTED_QT="
set "QT_PROBE_FILE=%TEMP%\powercommtools_findqt.txt"
"%PS_EXE%" -NoProfile -ExecutionPolicy Bypass -Command "$roots=@('C:\Qt',(Join-Path $env:ProgramFiles 'Qt'),(Join-Path $env:USERPROFILE 'Qt'));$best=$null;$bestVer=$null;foreach($root in $roots){if(-not (Test-Path $root)){continue};foreach($dir in Get-ChildItem $root -Directory){$ver=$null;if(-not [version]::TryParse($dir.Name,[ref]$ver)){continue};if($ver -lt [version]'6.10.0'){continue};foreach($sub in @('msvc2022_64','msvc2019_64')){$candidate=Join-Path $dir.FullName $sub;if(Test-Path (Join-Path $candidate 'lib\cmake\Qt6\Qt6Config.cmake')){if(($null -eq $bestVer) -or ($ver -gt $bestVer)){$bestVer=$ver;$best=$candidate}}}}};if($best){$best}" > "%QT_PROBE_FILE%" 2>nul
if exist "%QT_PROBE_FILE%" (
    set /p DETECTED_QT=<"%QT_PROBE_FILE%"
    del "%QT_PROBE_FILE%" >nul 2>nul
)
if defined DETECTED_QT echo [INFO] Detected Qt: "%DETECTED_QT%"
exit /b 0

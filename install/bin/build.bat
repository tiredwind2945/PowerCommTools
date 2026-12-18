@echo off
chcp 65001 >nul
setlocal EnableExtensions

rem Keep double-click builds reviewable; subroutine output is preserved even on failure.
for %%I in ("%~dp0..\..") do set "PROJECT_DIR=%%~fI"
if not exist "%PROJECT_DIR%\.build" mkdir "%PROJECT_DIR%\.build"
if not exist "%PROJECT_DIR%\.build" (
    echo [错误] 无法创建构建日志目录：%PROJECT_DIR%\.build
    if not "%POWERCOMMTOOLS_NO_PAUSE%"=="1" pause
    exit /b 1
)
set "BUILD_LOG=%PROJECT_DIR%\.build\build-win.log"
echo [信息] 正在构建，请稍候。完成后会显示结果，窗口将保留。
echo [信息] 完整日志：%BUILD_LOG%
set "SUITE_APPS=PowerCommTools PowerComm104 PowerComm61850 PowerCommModbus PowerComm103 PowerCommFiles PowerCommNetwork"
set "BUILD_COMPLETED="
call :run_build %* > "%BUILD_LOG%" 2>&1
set "BUILD_RESULT=%ERRORLEVEL%"
type "%BUILD_LOG%"
echo.
echo [信息] 完整日志：%BUILD_LOG%
if "%BUILD_RESULT%"=="0" (
    if defined BUILD_COMPLETED for %%A in (%SUITE_APPS%) do (
        for %%F in ("%INSTALL_DIR%\bin\%%A.exe") do if exist "%%~fF" echo [产物] %%~fF  修改时间：%%~tF  大小：%%~zF 字节
    )
) else (
    echo [错误] 构建未完成，退出码：%BUILD_RESULT%。请查看上述日志。
)
if not "%POWERCOMMTOOLS_NO_PAUSE%"=="1" pause
exit /b %BUILD_RESULT%

:run_build

rem ============================================================
rem PowerCommTools Windows 构建脚本（MSVC x64 + CMake）
rem 本脚本放在 install\bin 下，与 Linux 的 install/bin/build.sh 对应；
rem 默认使用本机 Visual Studio 2022 的 MSVC 工具链编译，
rem 辅助脚本优先使用 PowerShell 7（pwsh 7.6 及以上），未安装时回退 Windows PowerShell。
rem 编译完成后安装到仓库根目录的 install，可执行文件和 Qt 运行时 DLL 均位于 install\bin。
rem
rem 用法：build.bat [Release/Debug] [clean] [-qt Qt目录] [-jobs 并行数] [-install-dir 安装目录]
rem   Release  构建配置，默认 Release
rem   Debug    构建配置，输出调试版
rem   clean    清理本脚本专用构建目录后重新配置编译
rem   -qt      显式指定 Qt 目录，默认自动查找 Qt 6.10 及以上版本
rem   -jobs    并行编译任务数，默认取本机 CPU 核数
rem   -install-dir  安装到指定目录，默认使用仓库根目录下的 install
rem ============================================================

rem 脚本位于 install\bin，仓库根目录是其上两级。
for %%I in ("%~dp0..\..") do set "PROJECT_DIR=%%~fI"
set "INSTALL_DIR=%PROJECT_DIR%\install"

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
    shift
    shift
    goto :parse_args
)
if /i "%ARG%"=="-h" goto :usage
if /i "%ARG%"=="--help" goto :usage
if /i "%ARG%"=="help" goto :usage
echo [错误] 无法识别的参数：%ARG%
goto :bad_usage

:args_done
if /i "%BUILD_CONFIG%"=="Debug" (
    set "CONFIG_LOWER=debug"
) else (
    set "CONFIG_LOWER=release"
)
set "BUILD_DIR=%PROJECT_DIR%\.build\windows-local-%CONFIG_LOWER%"

echo [信息] 项目目录：%PROJECT_DIR%
echo [信息] 构建配置：%BUILD_CONFIG%
echo [信息] 安装目录：%INSTALL_DIR%

pushd "%PROJECT_DIR%"

where cmake >nul 2>nul
if errorlevel 1 (
    echo [错误] 未找到 cmake，请安装 CMake 3.22 及以上版本并加入 PATH。
    goto :fail
)

call :setup_msvc
if errorlevel 1 goto :fail

call :setup_powershell

call :resolve_qt
if errorlevel 1 goto :fail

rem 与 CMakePresets.json 保持一致，使用 Visual Studio 17 2022（MSVC x64）生成器。
set GEN_ARGS=-G "Visual Studio 17 2022" -A x64
set CONFIG_ARG=--config %BUILD_CONFIG%

if "%CLEAN_BUILD%"=="1" (
    if exist "%BUILD_DIR%" (
        echo [信息] 清理构建目录：%BUILD_DIR%
        rmdir /s /q "%BUILD_DIR%"
    )
)

if exist "%BUILD_DIR%\build.ninja" (
    echo [错误] 构建目录由其他生成器创建，请执行：build.bat %BUILD_CONFIG% clean
    goto :fail
)

rem Reconfigure even with an existing cache so older builds also enable all six tools.
echo [信息] 配置完整工作台及六个子程序 ...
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
echo [信息] 编译中，项目并行数 %MSBUILD_JOBS%，每个项目最多 %COMPILER_JOBS% 个编译任务 ...
cmake --build "%BUILD_DIR%" %CONFIG_ARG% --parallel %MSBUILD_JOBS% ^
    --target powercommtools powercomm104 powercomm61850 powercommmodbus powercomm103 powercommfiles powercommnetwork
if errorlevel 1 goto :fail

echo [信息] 安装到 %INSTALL_DIR% ...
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
        echo   [完成] %INSTALL_DIR%\bin\%%A.exe
    ) else (
        echo [错误] 未安装：%INSTALL_DIR%\bin\%%A.exe
        set "MISSING_EXE=1"
    )
)
if not exist "%INSTALL_DIR%\libexec\libredwg\dwg2dxf.exe" (
    echo [错误] 未安装：%INSTALL_DIR%\libexec\libredwg\dwg2dxf.exe
    set "MISSING_EXE=1"
)
if defined MISSING_EXE (
    echo [错误] 安装目录缺少程序或 DWG 解码器，请检查上面的编译日志。
    goto :fail
)

set "BUILD_COMPLETED=1"
popd
echo.
echo [完成] 可执行文件已输出到 %INSTALL_DIR%\bin
exit /b 0

:bad_jobs
echo [ERROR] -jobs must be a positive integer.
:fail
popd
echo [错误] 构建失败，请查看上面的日志。
exit /b 1

:usage
echo Usage: build.bat [Release/Debug] [clean] [-qt QtDir] [-jobs N] [-install-dir Dir]
echo 示例：build.bat
echo       build.bat Debug -jobs 8
echo       build.bat Release clean -qt C:\Qt\6.10.3\msvc2022_64
echo       build.bat -install-dir "%PROJECT_DIR%\install\alternate"
exit /b 0

:bad_usage
echo Usage: build.bat [Release/Debug] [clean] [-qt QtDir] [-jobs N] [-install-dir Dir]
exit /b 1

rem ---------- 子过程 ----------

:setup_msvc
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
    echo [错误] 未找到 vswhere.exe，请安装 Visual Studio 2022 的“使用 C++ 的桌面开发”工作负载。
    exit /b 1
)
set "VS_PROBE_FILE=%TEMP%\powercommtools_findvs.txt"
"%VSWHERE%" -latest -version "[17.0,18.0)" -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%VS_PROBE_FILE%" 2>nul
if exist "%VS_PROBE_FILE%" (
    set /p VS_INSTALL=<"%VS_PROBE_FILE%"
    del "%VS_PROBE_FILE%" >nul 2>nul
)
if not defined VS_INSTALL (
    echo [错误] 未找到包含 MSVC x64 生成工具的 Visual Studio 2022。
    exit /b 1
)
set "VCVARS=%VS_INSTALL%\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
    echo [错误] 未找到 vcvars64.bat：%VCVARS%
    exit /b 1
)
call "%VCVARS%" >nul
if errorlevel 1 (
    echo [错误] 初始化 MSVC x64 编译环境失败。
    exit /b 1
)
echo [信息] MSVC 环境：%VS_INSTALL%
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
    echo [错误] 未自动找到 Qt 6.10 及以上版本，请用 -qt 指定 Qt 目录，
    echo        例如：build.bat -qt C:\Qt\6.10.3\msvc2022_64
    exit /b 1
)
call :check_qt "%DETECTED_QT%"
if errorlevel 1 exit /b 1
set QT_ARGS=-DCMAKE_PREFIX_PATH="%DETECTED_QT%"
exit /b 0

:check_qt
if not exist "%~1\lib\cmake\Qt6\Qt6Config.cmake" (
    echo [错误] Qt 目录无效，缺少 lib\cmake\Qt6\Qt6Config.cmake：%~1
    exit /b 1
)
exit /b 0

:setup_powershell
rem 优先使用 PowerShell 7（pwsh，7.6 及以上），未安装时回退到 Windows PowerShell 5.1。
set "PS_EXE=powershell"
where pwsh >nul 2>nul
if not errorlevel 1 (
    set "PS_EXE=pwsh"
) else if exist "%ProgramFiles%\PowerShell\7\pwsh.exe" (
    set "PS_EXE=%ProgramFiles%\PowerShell\7\pwsh.exe"
)
echo [信息] PowerShell：%PS_EXE%
exit /b 0

:detect_qt
set "DETECTED_QT="
set "QT_PROBE_FILE=%TEMP%\powercommtools_findqt.txt"
"%PS_EXE%" -NoProfile -ExecutionPolicy Bypass -Command "$roots=@('C:\Qt',(Join-Path $env:ProgramFiles 'Qt'),(Join-Path $env:USERPROFILE 'Qt'));$best=$null;$bestVer=$null;foreach($root in $roots){if(-not (Test-Path $root)){continue};foreach($dir in Get-ChildItem $root -Directory){$ver=$null;if(-not [version]::TryParse($dir.Name,[ref]$ver)){continue};if($ver -lt [version]'6.10.0'){continue};foreach($sub in @('msvc2022_64','msvc2019_64')){$candidate=Join-Path $dir.FullName $sub;if(Test-Path (Join-Path $candidate 'lib\cmake\Qt6\Qt6Config.cmake')){if(($null -eq $bestVer) -or ($ver -gt $bestVer)){$bestVer=$ver;$best=$candidate}}}}};if($best){$best}" > "%QT_PROBE_FILE%" 2>nul
if exist "%QT_PROBE_FILE%" (
    set /p DETECTED_QT=<"%QT_PROBE_FILE%"
    del "%QT_PROBE_FILE%" >nul 2>nul
)
if defined DETECTED_QT echo [信息] 自动检测到 Qt：%DETECTED_QT%
exit /b 0

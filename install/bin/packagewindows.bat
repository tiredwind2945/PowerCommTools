@echo off
setlocal EnableExtensions
for %%I in ("%~dp0..\..") do set "PROJECT_DIR=%%~fI"

echo Building and packaging PowerCommTools. This may take several minutes.
powershell -NoProfile -ExecutionPolicy Bypass -File "%PROJECT_DIR%\packaging\package_standalone_windows.ps1" -App PowerCommTools -Build -RequireCompleteSuite -OutDir "%PROJECT_DIR%\install\bin" %*
exit /b %ERRORLEVEL%

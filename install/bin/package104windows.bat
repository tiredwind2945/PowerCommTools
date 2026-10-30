@echo off
setlocal EnableExtensions
for %%I in ("%~dp0..\..") do set "PROJECT_DIR=%%~fI"

echo Building and packaging PowerComm104. This may take several minutes.
powershell -NoProfile -ExecutionPolicy Bypass -File "%PROJECT_DIR%\packaging\package_standalone_windows.ps1" -App PowerComm104 -Build -OutDir "%PROJECT_DIR%\install\bin" %*
exit /b %ERRORLEVEL%

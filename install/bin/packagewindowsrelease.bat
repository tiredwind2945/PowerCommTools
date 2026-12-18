@echo off
setlocal EnableExtensions
call "%~dp0packagewindows.bat" -CompressionLevel 9 %*
exit /b %ERRORLEVEL%

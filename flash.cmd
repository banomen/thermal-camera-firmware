@echo off
rem Builds the firmware and flashes it through the ST-LINK: flash [board | discovery]
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0cmake\flash.ps1" %*
set RESULT=%ERRORLEVEL%
rem Started by a double click: keep the window open
if "%~1"=="" pause
exit /b %RESULT%

@echo off
rem Rebuild AquaEngine.vcxproj.filters so that it matches the folder structure.
setlocal
powershell -ExecutionPolicy Bypass -NoProfile -File "%~dp0Project\Engine\Resources\Scripts\FilterAdjust.ps1"
set RESULT=%ERRORLEVEL%
rem Keep the window open when there is an error (1) or a warning (2).
if not "%RESULT%"=="0" pause
exit /b %RESULT%

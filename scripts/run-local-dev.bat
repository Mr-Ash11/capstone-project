@echo off
setlocal
node "%~dp0run-local-dev.mjs"
exit /b %errorlevel%

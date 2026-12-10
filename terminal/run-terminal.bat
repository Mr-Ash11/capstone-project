@echo off
setlocal
cd /d "%~dp0"

echo ============================================================
echo   STOCKROOM 2.0 - NATIVE C TERMINAL LAUNCHER
echo ============================================================

where gcc >nul 2>nul
if errorlevel 1 (
    echo [ERROR] GCC not found in PATH.
    echo Ensure C:\msys64\ucrt64\bin is installed and added to PATH.
    pause
    exit /b 1
)

if not exist "stockroom.exe" (
    echo [INFO] stockroom.exe not found. Building now...
    call "%~dp0build-terminal.bat"
    if errorlevel 1 (
        pause
        exit /b 1
    )
) else (
    echo [INFO] Rebuilding to ensure latest C backend changes...
    call "%~dp0build-terminal.bat"
    if errorlevel 1 (
        pause
        exit /b 1
    )
)

if not exist "..\.env" (
    if not exist ".env" (
        echo.
        echo [WARNING] No .env file found in project root or terminal folder.
        echo Copy .env.example to .env and configure SUPABASE_URL and SUPABASE_SERVICE_ROLE_KEY.
        echo.
    )
)

echo [INFO] Launching shared-database STOCKROOM Terminal...
echo.
"%~dp0stockroom.exe"
set "EXIT_CODE=%ERRORLEVEL%"

echo.
echo Terminal session ended (exit code %EXIT_CODE%).
pause
exit /b %EXIT_CODE%

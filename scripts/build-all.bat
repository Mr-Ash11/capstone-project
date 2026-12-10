@echo off
setlocal
cd /d "%~dp0\.."

echo ============================================================
echo   STOCKROOM 2.0 - FULL BUILD PIPELINE
echo ============================================================

echo [1/4] Building Native C Terminal...
call "%cd%\terminal\build-terminal.bat"
if errorlevel 1 exit /b 1

echo [2/4] Compiling C11 Backend Core to WebAssembly...
call "%cd%\cloudflare\wasm\build-wasm.bat"
if errorlevel 1 exit /b 1

echo [3/4] Typechecking Cloudflare Worker Adapter...
call pnpm --dir "%cd%\cloudflare" run typecheck
if errorlevel 1 exit /b 1

echo [4/4] Building React + TypeScript Frontend...
call pnpm --dir "%cd%\frontend" run build
if errorlevel 1 exit /b 1

echo.
echo [SUCCESS] Native Terminal, C/WASM Core, Worker Adapter, and Frontend all built cleanly.
exit /b 0

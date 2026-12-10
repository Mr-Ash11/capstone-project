@echo off
setlocal
cd /d "%~dp0\.."

echo Starting Cloudflare Worker (C/WASM API on :8787) and React Frontend (:5173)...
start "STOCKROOM Worker (8787)" cmd /k "cd /d ""%cd%\cloudflare"" && pnpm run dev"
start "STOCKROOM Frontend (5173)" cmd /k "cd /d ""%cd%\frontend"" && pnpm run dev"
echo Both servers launched in separate windows.

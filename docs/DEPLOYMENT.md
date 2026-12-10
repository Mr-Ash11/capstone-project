# Deployment & Setup Guide — STOCKROOM 2.0

## 1. Supabase Setup & Migration
1. Create a free Supabase project at https://supabase.com.
2. Open **SQL Editor** and execute the scripts in order:
   1. `database/schema.sql`
   2. `database/migrations/002_rpc_transactions.sql`
   3. `database/migrations/003_rls_and_realtime.sql`
   4. `database/migrations/004_account_permissions.sql`
   5. `database/migrations/005_stock_adjustment_requests.sql`
   For an existing database that already has migrations through 003, apply only 004 and 005 before deploying the updated Worker or using the updated terminal.
3. Copy your Project URL, `anon` public key, and `service_role` secret key from **Project Settings → API**.

---

## 2. Environment Configuration
1. Copy `.env.example` to `.env` in the repository root:
   ```powershell
   copy .env.example .env
   ```
2. Fill in `SUPABASE_URL`, `SUPABASE_ANON_KEY`, `SUPABASE_SERVICE_ROLE_KEY`, and generate a strong `AUTH_SECRET` (at least 32 random characters).
3. The local launcher reads the repository-root `.env` for both services. It passes the project URL and public anon key to Vite. Use `DEV_TRACE` and `VITE_DEV_TRACE` in the root file to control local execution tracing.

---

## 3. Compiling C Backend to WebAssembly (WASM)
Requires Clang + LLD (`MSYS2 UCRT64`: `pacman -S mingw-w64-ucrt-x86_64-clang mingw-w64-ucrt-x86_64-lld`).
```bat
cloudflare\wasm\build-wasm.bat
```
Output: `cloudflare/wasm/stockroom_core.wasm`.

---

## 4. Compiling & Running the Native C Terminal
Requires GCC (`C:\msys64\ucrt64\bin` in `PATH`).
Double-click `terminal\run-terminal.bat` (or run from PowerShell/CMD). It automatically builds `terminal\stockroom.exe`, reads `.env`, connects to Supabase over WinHTTP TLS, and keeps the menu session open.

---

## 5. Local Full-Stack Development
From the repository root, run these commands with Node.js 22 or newer and pnpm 10.

```powershell
pnpm --dir cloudflare install --frozen-lockfile
pnpm --dir frontend install --frozen-lockfile
pnpm dev
```

Open [http://127.0.0.1:5173](http://127.0.0.1:5173). The local Worker listens on port 8787. Press Ctrl+C in the launch terminal to stop both services.

---

## 6. Deploying to Cloudflare Workers

Build the React app from the repository root with these settings. The frontend calls the Worker API on the same origin.

```powershell
$env:VITE_API_BASE_URL = ''
$env:VITE_SUPABASE_URL = node --env-file=.env -p 'new URL(process.env.SUPABASE_URL).origin'
$env:VITE_SUPABASE_ANON_KEY = node --env-file=.env -p 'process.env.SUPABASE_ANON_KEY'
$env:VITE_DEV_TRACE = '0'
pnpm --dir frontend run build
```

For an existing Worker with its secrets configured, deploy the API and built assets together.

```powershell
pnpm --dir cloudflare exec wrangler whoami
pnpm --dir cloudflare run deploy
```

For a first deployment, configure `SUPABASE_URL`, `SUPABASE_SERVICE_ROLE_KEY`, and `AUTH_SECRET` as Worker secrets. Use the Cloudflare dashboard or a recent Wrangler version that supports deploying with a secrets file. Keep service-role credentials out of `VITE_*` settings.

---

## 7. Post-Deployment Verification
1. Visit `/api/health` and `/api/auth/setup-status` on your Worker URL. If the database has no Admin, visit `/setup` to create the first one.
2. Add a product in the Web UI and immediately view it in `terminal\stockroom.exe` → `1) View products`.
3. Verify `DEV_TRACE` is `0` in production (`cloudflare/wrangler.toml`).

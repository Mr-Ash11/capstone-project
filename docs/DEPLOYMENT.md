# Deployment & Setup Guide — STOCKROOM 2.0

## 1. Supabase Setup & Migration
1. Create a free Supabase project at https://supabase.com.
2. Open **SQL Editor** and execute the scripts in order:
   1. `database/schema.sql`
   2. `database/migrations/002_rpc_transactions.sql`
   3. `database/migrations/003_rls_and_realtime.sql`
3. Copy your Project URL, `anon` public key, and `service_role` secret key from **Project Settings → API**.

---

## 2. Environment Configuration
1. Copy `.env.example` to `.env` in the repository root:
   ```powershell
   copy .env.example .env
   ```
2. Fill in `SUPABASE_URL`, `SUPABASE_ANON_KEY`, `SUPABASE_SERVICE_ROLE_KEY`, and generate a strong `AUTH_SECRET` (at least 32 random characters).
3. For local Cloudflare Worker (`wrangler dev`), create `cloudflare/.dev.vars`:
   ```ini
   SUPABASE_URL=https://your-project-ref.supabase.co
   SUPABASE_SERVICE_ROLE_KEY=your-service-role-key
   AUTH_SECRET=your-64-char-random-secret
   DEV_TRACE=1
   ```
4. For the Vite Frontend (`frontend/.env`):
   ```ini
   VITE_API_BASE_URL=http://localhost:8787
   VITE_SUPABASE_URL=https://your-project-ref.supabase.co
   VITE_SUPABASE_ANON_KEY=your-supabase-anon-key
   VITE_DEV_TRACE=1
   ```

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
Run `scripts\run-local-dev.bat` or start both terminals manually:
- Terminal 1 (Cloudflare Worker + C/WASM):
  ```powershell
  pnpm --dir cloudflare run dev
  ```
- Terminal 2 (React Frontend):
  ```powershell
  pnpm --dir frontend run dev
  ```

---

## 6. Deploying to Cloudflare Workers & Cloudflare Pages

### A. Deploy C/WASM Backend Worker
```powershell
cd cloudflare
pnpm wrangler login
pnpm wrangler secret put SUPABASE_URL
pnpm wrangler secret put SUPABASE_SERVICE_ROLE_KEY
pnpm wrangler secret put AUTH_SECRET
pnpm wrangler deploy
```
Note the deployed Worker URL (e.g., `https://stockroom-api-worker.<subdomain>.workers.dev`). Set `ALLOWED_ORIGIN` in `wrangler.toml` `[vars]` to your Cloudflare Pages domain.

### B. Deploy Frontend to Cloudflare Pages
1. Set `VITE_API_BASE_URL` to your deployed Worker URL, `VITE_SUPABASE_URL`, `VITE_SUPABASE_ANON_KEY`, and `VITE_DEV_TRACE=0`.
2. Build:
   ```powershell
   pnpm --dir frontend run build
   ```
3. Deploy `frontend/dist` via Cloudflare Pages (`wrangler pages deploy frontend/dist --project-name stockroom`).

---

## 7. Post-Deployment Verification
1. Visit `/setup` on your Pages URL (or launch `terminal\run-terminal.bat`) to create the first Admin.
2. Add a product in the Web UI and immediately view it in `terminal\stockroom.exe` → `1) View products`.
3. Verify `DEV_TRACE` is `0` in production (`cloudflare/wrangler.toml`).

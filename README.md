# STOCKROOM 2.0 — Inventory & Operations Management System

**STOCKROOM 2.0** transforms the C-only terminal inventory project into a production-ready, full-stack web and native terminal application with **100% of backend business logic written exclusively in C11**, compiled to both:
1. **WebAssembly (`cloudflare/wasm/stockroom_core.wasm`)** for Cloudflare Workers.
2. **Native Windows Executable (`terminal/stockroom.exe`)** for live terminal demonstrations.

Both interfaces connect to **one shared Supabase PostgreSQL database**. Every product created, stock received, sale completed, or account approved in the terminal immediately reflects in the website (and vice versa).

---

## Key Architecture

```
Website (React + TypeScript + Tailwind)
  └─> Cloudflare Worker (minimal HTTP/WASM transport adapter)
        └─> C11 Backend Core compiled to WebAssembly (stockroom_core.wasm)
              └─> Supabase PostgreSQL (Single Source of Truth)

Native C Terminal (terminal/stockroom.exe)
  └─> Shared C11 Backend Core (backend/core/*)
        └─> WinHTTP TLS Adapter (backend/adapters/winhttp_supabase.c)
              └─> Same Supabase PostgreSQL (Single Source of Truth)
```

---

## Quick Start

1. **Configure Environment:**
   ```powershell
   copy .env.example .env
   ```
   Fill in `SUPABASE_URL`, `SUPABASE_ANON_KEY`, `SUPABASE_SERVICE_ROLE_KEY`, and a strong `AUTH_SECRET`.

2. **Apply Database Migrations:**
   Run the SQL files in Supabase SQL Editor in order:
   - `database/schema.sql`
   - `database/migrations/002_rpc_transactions.sql`
   - `database/migrations/003_rls_and_realtime.sql`

3. **Build Everything (`scripts/build-all.bat`):**
   - Builds Native C Terminal (`terminal/stockroom.exe`)
   - Compiles C11 Backend to WebAssembly (`cloudflare/wasm/stockroom_core.wasm`)
   - Builds React Frontend (`frontend/dist`)
   - Builds & runs C Unit + Integration Tests

4. **Launch Terminal (One-Click):**
   Double-click `terminal/run-terminal.bat`.

5. **Run Web App Locally (`scripts/run-local-dev.bat`):**
   - Starts Cloudflare Worker locally on `http://localhost:8787`
   - Starts Vite React Frontend on `http://localhost:5173`

---

## Documentation Index

- [docs/README.md](docs/README.md) — Overview & documentation guide
- [docs/FEATURE_TRACEABILITY.md](docs/FEATURE_TRACEABILITY.md) — Complete feature-to-C-source traceability matrix
- [docs/DEMO_GUIDE.md](docs/DEMO_GUIDE.md) — Step-by-step live university presentation & viva script
- [docs/VIVA_QUESTIONS.md](docs/VIVA_QUESTIONS.md) — 32 teacher Q&A answers with source references
- [docs/CODEBASE_MAP.md](docs/CODEBASE_MAP.md) — Directory and module map
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) — System & security architecture
- [docs/DATABASE.md](docs/DATABASE.md) — PostgreSQL schema, constraints, RPCs, and RLS
- [docs/API.md](docs/API.md) — REST API endpoint reference
- [docs/MIGRATION.md](docs/MIGRATION.md) — Legacy TXT persistence to PostgreSQL migration
- [docs/TESTING.md](docs/TESTING.md) — Unit, integration, API, and E2E test suite
- [docs/DEPLOYMENT.md](docs/DEPLOYMENT.md) — Supabase & Cloudflare deployment guide

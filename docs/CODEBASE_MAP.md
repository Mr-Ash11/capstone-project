# Codebase Map — STOCKROOM 2.0

A quick directory tour for navigating directly to any module during a viva or code walkthrough.

```
f:\capstone project final\
├── backend/
│   ├── core/                        # 100% of business logic (shared by WASM & Native Terminal)
│   │   ├── common/
│   │   │   ├── core_libc.c/.h       # Freestanding C11 string, memory, snprintf helpers
│   │   │   ├── sha256.c/.h          # SHA-256, HMAC-SHA256, PBKDF2-HMAC-SHA256
│   │   │   ├── hash.c/.h            # Salted PBKDF2 password/code hashing & verification
│   │   │   ├── questions.c/.h       # 5 canonical security questions
│   │   │   ├── json.c/.h            # Zero-allocation JSON writer & parser
│   │   │   ├── trace.c/.h           # Structured dev execution trace collector
│   │   │   ├── types.h              # Domain structs & limits (User, Product, Order, Movement)
│   │   │   └── result.h             # Result{ok, http_status, message}
│   │   ├── validation/validate.c/.h # Gmail/BD mobile, password, money cents, ID, label checks
│   │   ├── authentication/
│   │   │   ├── first_admin.c/.h     # auth_has_admin(), auth_create_first_admin()
│   │   │   ├── login.c/.h           # auth_login()
│   │   │   ├── forgot_password.c/.h # auth_recovery_start/verify/reset()
│   │   │   ├── change_password.c/.h # auth_change_password()
│   │   │   └── session.c/.h         # session_create_token(), session_verify_token()
│   │   ├── registration/
│   │   │   ├── registration.c/.h      # auth_register()
│   │   │   └── accept_invitation.c/.h # auth_accept_invitation()
│   │   ├── products/
│   │   │   ├── add_product.c/.h     # product_add()
│   │   │   ├── view_products.c/.h   # product_list(), product_find()
│   │   │   ├── edit_product.c/.h    # product_update()
│   │   │   └── delete_product.c/.h  # product_delete()
│   │   ├── inventory/
│   │   │   ├── receive_stock.c/.h   # inventory_receive_stock()
│   │   │   └── adjust_stock.c/.h    # inventory_adjust_stock()
│   │   ├── sales/record_sale.c/.h   # sale_create_draft(), sale_complete(), sale_cancel()
│   │   ├── orders/view_orders.c/.h  # order_get_all()
│   │   ├── stock_history/
│   │   │   ├── stock_history.c/.h   # stock_history_get()
│   │   │   └── edit_movement_note.c/.h # movement_note_update()
│   │   ├── reports/reports.c/.h     # report_generate(), report_format_text()
│   │   └── accounts/manage_accounts.c/.h # account_list/rename/invite/action()
│   ├── database/
│   │   ├── database_types.h         # List & RPC outcome types
│   │   └── repository.c/.h          # Supabase PostgREST/RPC calls + WASM replay cache
│   ├── api/
│   │   ├── api_router.c/.h          # REST route dispatcher & C auth guard
│   │   └── wasm_entry.c             # WASM exports (wasm_api_start, wasm_api_resume)
│   ├── adapters/
│   │   ├── db_adapter.h             # Transport abstraction interface
│   │   ├── winhttp_supabase.c/.h    # Windows WinHTTP TLS client for Supabase
│   │   ├── env_config.c/.h          # .env & environment variable loader
│   │   ├── platform_native.c        # BCryptGenRandom / /dev/urandom & UNIX time
│   │   └── memory_db_adapter.c/.h   # In-memory DB emulator for offline C tests
│   └── main.c                       # Native C backend diagnostic executable
│
├── cloudflare/
│   ├── worker/index.ts              # Cloudflare Worker HTTP/CORS/rate-limit transport
│   ├── runtime-adapter/wasm-bridge.ts # WASM linear memory + Supabase fetch() bridge
│   ├── wasm/stockroom_core.wasm     # Compiled C11 WebAssembly binary
│   └── wasm/build-wasm.bat/.sh      # Clang -> wasm32 build scripts
│
├── terminal/
│   ├── build-terminal.bat           # Native GCC C11 build script
│   ├── run-terminal.bat             # One-click Windows terminal launcher
│   ├── stockroom.exe                # Compiled native Windows terminal binary
│   └── src/                         # Menu-driven terminal UI modules + Demo/Debug Menu
│
├── database/
│   ├── schema.sql                   # Canonical PostgreSQL schema
│   ├── migrations/                  # Ordered SQL migrations (schema, RPCs, RLS/Realtime)
│   └── seed/seed_demo.sql           # Optional sample SKU seed script
│
├── frontend/src/                    # React + TypeScript + Tailwind + Lucide + Recharts UI
├── tests/                           # Unit (C), Integration (C + WASM), Database, and E2E tests
├── scripts/                         # Build-all and local dev launcher batch scripts
└── docs/                            # Complete architecture, traceability, demo, & viva docs
```

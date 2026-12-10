@echo off
rem Compiles the shared C11 backend core directly to WebAssembly (stockroom_core.wasm)
rem Requires Clang + LLD (MSYS2 UCRT64: pacman -S mingw-w64-ucrt-x86_64-clang mingw-w64-ucrt-x86_64-lld)
setlocal
cd /d "%~dp0\..\.."

where clang >nul 2>nul
if errorlevel 1 (
    echo [ERROR] clang not found in PATH. Install MSYS2 clang + lld or LLVM.
    exit /b 1
)

echo Compiling C11 backend core to WebAssembly...
clang --target=wasm32 -nostdlib -ffreestanding -fno-builtin -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 ^
  -I. ^
  -Wl,--no-entry ^
  -Wl,--export-dynamic ^
  -Wl,--export=wasm_get_input_ptr ^
  -Wl,--export=wasm_get_input_cap ^
  -Wl,--export=wasm_get_db_resp_ptr ^
  -Wl,--export=wasm_get_db_resp_cap ^
  -Wl,--export=wasm_get_output_ptr ^
  -Wl,--export=wasm_get_output_len ^
  -Wl,--export=wasm_get_db_method_ptr ^
  -Wl,--export=wasm_get_db_path_ptr ^
  -Wl,--export=wasm_get_db_body_ptr ^
  -Wl,--export=wasm_api_start ^
  -Wl,--export=wasm_api_resume ^
  -Wl,-z,stack-size=131072 ^
  backend\core\common\core_libc.c ^
  backend\core\common\sha256.c ^
  backend\core\common\hash.c ^
  backend\core\common\questions.c ^
  backend\core\common\json.c ^
  backend\core\common\trace.c ^
  backend\core\validation\validate.c ^
  backend\core\authentication\session.c ^
  backend\core\authentication\first_admin.c ^
  backend\core\authentication\login.c ^
  backend\core\authentication\forgot_password.c ^
  backend\core\authentication\change_password.c ^
  backend\core\registration\registration.c ^
  backend\core\registration\accept_invitation.c ^
  backend\core\products\add_product.c ^
  backend\core\products\view_products.c ^
  backend\core\products\edit_product.c ^
  backend\core\products\delete_product.c ^
  backend\core\inventory\receive_stock.c ^
  backend\core\inventory\adjust_stock.c ^
  backend\core\inventory\adjustment_requests.c ^
  backend\core\sales\record_sale.c ^
  backend\core\orders\view_orders.c ^
  backend\core\stock_history\stock_history.c ^
  backend\core\stock_history\edit_movement_note.c ^
  backend\core\reports\reports.c ^
  backend\core\accounts\permissions.c ^
  backend\core\accounts\manage_accounts.c ^
  backend\database\repository.c ^
  backend\api\api_router.c ^
  backend\api\wasm_entry.c ^
  -o cloudflare\wasm\stockroom_core.wasm

if errorlevel 1 (
    echo [ERROR] WebAssembly compilation failed.
    exit /b 1
)

echo [OK] Built cloudflare\wasm\stockroom_core.wasm

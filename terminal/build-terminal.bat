@echo off
setlocal
cd /d "%~dp0"

where gcc >nul 2>nul
if errorlevel 1 (
    echo [ERROR] GCC compiler was not found in PATH.
    echo Please install MSYS2 UCRT64 GCC ^(e.g., C:\msys64\ucrt64\bin^) and add it to PATH.
    pause
    exit /b 1
)

echo Building STOCKROOM 2.0 Native C Terminal...
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -I".." ^
  "..\backend\core\common\core_libc.c" ^
  "..\backend\core\common\sha256.c" ^
  "..\backend\core\common\hash.c" ^
  "..\backend\core\common\questions.c" ^
  "..\backend\core\common\json.c" ^
  "..\backend\core\common\trace.c" ^
  "..\backend\core\validation\validate.c" ^
  "..\backend\core\authentication\session.c" ^
  "..\backend\core\authentication\first_admin.c" ^
  "..\backend\core\authentication\login.c" ^
  "..\backend\core\authentication\forgot_password.c" ^
  "..\backend\core\authentication\change_password.c" ^
  "..\backend\core\registration\registration.c" ^
  "..\backend\core\registration\accept_invitation.c" ^
  "..\backend\core\products\add_product.c" ^
  "..\backend\core\products\view_products.c" ^
  "..\backend\core\products\edit_product.c" ^
  "..\backend\core\products\delete_product.c" ^
  "..\backend\core\inventory\receive_stock.c" ^
  "..\backend\core\inventory\adjust_stock.c" ^
  "..\backend\core\inventory\adjustment_requests.c" ^
  "..\backend\core\sales\record_sale.c" ^
  "..\backend\core\orders\view_orders.c" ^
  "..\backend\core\stock_history\stock_history.c" ^
  "..\backend\core\stock_history\edit_movement_note.c" ^
  "..\backend\core\reports\reports.c" ^
  "..\backend\core\accounts\permissions.c" ^
  "..\backend\core\accounts\manage_accounts.c" ^
  "..\backend\database\repository.c" ^
  "..\backend\adapters\platform_native.c" ^
  "..\backend\adapters\env_config.c" ^
  "..\backend\adapters\winhttp_supabase.c" ^
  "src\common\input.c" ^
  "src\common\demo_debug_ui.c" ^
  "src\auth\auth_ui.c" ^
  "src\products\products_ui.c" ^
  "src\inventory\inventory_ui.c" ^
  "src\inventory\adjustment_requests_ui.c" ^
  "src\sales\sales_ui.c" ^
  "src\orders\orders_ui.c" ^
  "src\stock_history\stock_history_ui.c" ^
  "src\reports\reports_ui.c" ^
  "src\accounts\accounts_ui.c" ^
  "src\main.c" ^
  -lwinhttp -lbcrypt -o "stockroom.exe"

if errorlevel 1 (
    echo.
    echo [ERROR] Build failed. Check compiler output above.
    exit /b 1
)

echo [OK] Build successful: "%~dp0stockroom.exe"
exit /b 0

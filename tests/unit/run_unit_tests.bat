@echo off
setlocal
cd /d "%~dp0\..\.."

set "COMMON_C=backend\core\common\core_libc.c backend\core\common\sha256.c backend\core\common\hash.c backend\core\common\questions.c backend\core\common\json.c backend\core\common\trace.c backend\core\validation\validate.c backend\core\authentication\session.c backend\core\authentication\first_admin.c backend\core\authentication\login.c backend\core\authentication\forgot_password.c backend\core\authentication\change_password.c backend\core\registration\registration.c backend\core\registration\accept_invitation.c backend\core\products\add_product.c backend\core\products\view_products.c backend\core\products\edit_product.c backend\core\products\delete_product.c backend\core\inventory\receive_stock.c backend\core\inventory\adjust_stock.c backend\core\inventory\adjustment_requests.c backend\core\sales\record_sale.c backend\core\orders\view_orders.c backend\core\stock_history\stock_history.c backend\core\stock_history\edit_movement_note.c backend\core\reports\reports.c backend\core\accounts\permissions.c backend\core\accounts\manage_accounts.c backend\database\repository.c backend\adapters\platform_native.c backend\adapters\memory_db_adapter.c backend\api\api_router.c"
set "CFLAGS=-std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -I."

echo Building and running C unit and integration tests...
gcc %CFLAGS% tests\unit\test_validation.c %COMMON_C% -lbcrypt -o tests\unit\test_validation.exe || exit /b 1
tests\unit\test_validation.exe || exit /b 1

gcc %CFLAGS% tests\unit\test_hash_session.c %COMMON_C% -lbcrypt -o tests\unit\test_hash_session.exe || exit /b 1
tests\unit\test_hash_session.exe || exit /b 1

gcc %CFLAGS% tests\unit\test_business_logic.c %COMMON_C% -lbcrypt -o tests\unit\test_business_logic.exe || exit /b 1
tests\unit\test_business_logic.exe || exit /b 1

gcc %CFLAGS% tests\integration\test_api_flows.c %COMMON_C% -lbcrypt -o tests\integration\test_api_flows.exe || exit /b 1
tests\integration\test_api_flows.exe || exit /b 1

echo [ALL C TESTS PASSED]
exit /b 0

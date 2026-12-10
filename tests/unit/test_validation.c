#include "backend/core/validation/validate.h"
#include "backend/core/common/types.h"
#include "backend/core/common/core_libc.h"
#include <assert.h>
#include <stdio.h>

static void test_identity_validation(void)
{
    char out[116];
    assert(validate_identity("John.Doe@Gmail.COM", out, sizeof out) == 1);
    assert(c_strcmp(out, "johndoe@gmail.com") == 0);

    assert(validate_identity("user@yahoo.com", out, sizeof out) == 0);
    assert(validate_identity(".dot@gmail.com", out, sizeof out) == 0);
    assert(validate_identity("two..dots@gmail.com", out, sizeof out) == 0);

    assert(validate_identity("+8801712345678", out, sizeof out) == 1);
    assert(c_strcmp(out, "01712345678") == 0);

    assert(validate_identity("01912345678", out, sizeof out) == 1);
    assert(validate_identity("01212345678", out, sizeof out) == 0);
    assert(validate_identity("0171234", out, sizeof out) == 0);
}

static void test_password_validation(void)
{
    assert(validate_password("StrongPass1!") == 1);
    assert(validate_password("weakpass1!") == 0);   /* missing upper */
    assert(validate_password("WEAKPASS1!") == 0);   /* missing lower */
    assert(validate_password("StrongPass!") == 0);  /* missing digit */
    assert(validate_password("StrongPass1") == 0);  /* missing special */
    assert(validate_password("Ab1!xyz") == 0);      /* too short */
    assert(validate_password("Ab1! xxxx") == 0);    /* space forbidden */
}

static void test_numbers_and_money(void)
{
    int64_t val = 0;
    assert(validate_integer("0", MAX_QUANTITY, &val) == 1 && val == 0);
    assert(validate_integer("1000000000", MAX_QUANTITY, &val) == 1 && val == 1000000000LL);
    assert(validate_integer("1000000001", MAX_QUANTITY, &val) == 0);
    assert(validate_integer("-5", MAX_QUANTITY, &val) == 0);
    assert(validate_integer("12a", MAX_QUANTITY, &val) == 0);

    assert(validate_money("450.00", &val) == 1 && val == 45000);
    assert(validate_money("12.5", &val) == 1 && val == 1250);
    assert(validate_money("99", &val) == 1 && val == 9900);
    assert(validate_money("12.345", &val) == 0);
    assert(validate_money(".50", &val) == 0);
}

static void test_labels_answers_ids(void)
{
    char ans[204];
    assert(validate_product_id("SKU_101-A") == 1);
    assert(validate_product_id("SKU 101") == 0);
    assert(validate_product_id("") == 0);

    assert(validate_label("USB Scanner", 80) == 1);
    assert(validate_label("   ", 80) == 0);
    assert(validate_label("Bad|Pipe", 80) == 0);

    assert(validate_answer("  My   First  Pet ", ans, sizeof ans) == 1);
    assert(c_strcmp(ans, "my first pet") == 0);
    assert(validate_answer(" a ", ans, sizeof ans) == 0);
}

int main(void)
{
    test_identity_validation();
    test_password_validation();
    test_numbers_and_money();
    test_labels_answers_ids();
    puts("[PASS] test_validation");
    return 0;
}

/*
 * MODULE: INPUT VALIDATION IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Implements strict input sanitization and validation rules migrated
 * directly from the original STOCKROOM validation module.
 */
#include "backend/core/validation/validate.h"
#include "backend/core/common/core_libc.h"

int validate_label(const char *value, size_t maximum)
{
    size_t length;
    int visible = 0;
    if (!value) return 0;
    length = c_strlen(value);
    if (!length || length > maximum) return 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (c < 32 || c == 127 || c == '|') return 0;
        if (c != ' ') visible = 1;
    }
    return visible;
}

int validate_identity(const char *input, char *output, size_t capacity)
{
    const char *at;
    size_t used = 0;
    if (!input || !output || c_strlen(input) > 100 || capacity < 16) return 0;
    at = c_strchr(input, '@');

    if (at) {
        const char *domain = "@gmail.com";
        if (c_strlen(at) != c_strlen(domain)) return 0;
        for (size_t i = 0; domain[i]; ++i) {
            if (c_tolower((unsigned char)at[i]) != domain[i]) return 0;
        }
        if (at == input || input[0] == '.' || at[-1] == '.') return 0;
        for (const char *p = input; p < at; ++p) {
            unsigned char c = (unsigned char)*p;
            if (c == '.') {
                if (p > input && p[-1] == '.') return 0;
                continue;
            }
            if (!c_isalnum(c)) return 0;
            if (used + 11 >= capacity) return 0;
            output[used++] = (char)c_tolower(c);
        }
        if (used == 0) return 0;
        c_memcpy(output + used, domain, 11);
        return 1;
    }

    if (c_strncmp(input, "+880", 4) == 0) {
        if (c_strlen(input) != 14) return 0;
        output[0] = '0';
        c_memcpy(output + 1, input + 4, 11);
    } else {
        if (c_strlen(input) != 11) return 0;
        c_memcpy(output, input, 12);
    }

    if (output[0] != '0' || output[1] != '1' || output[2] < '3' || output[2] > '9') return 0;
    for (size_t i = 0; i < 11; ++i) {
        if (output[i] < '0' || output[i] > '9') return 0;
    }
    return 1;
}

int validate_password(const char *password)
{
    int upper = 0, lower = 0, digit = 0, special = 0;
    size_t length;
    if (!password) return 0;
    length = c_strlen(password);
    if (length < 8 || length > 128) return 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char c = (unsigned char)password[i];
        if (c < 33 || c > 126) return 0;
        upper   |= (c >= 'A' && c <= 'Z');
        lower   |= (c >= 'a' && c <= 'z');
        digit   |= (c >= '0' && c <= '9');
        special |= (c_ispunct(c) != 0);
    }
    return upper && lower && digit && special;
}

int validate_integer(const char *value, int64_t maximum, int64_t *output)
{
    int64_t number = 0;
    if (!value || !*value || !output) return 0;
    for (; *value; ++value) {
        int digit = *value - '0';
        if (digit < 0 || digit > 9 || digit > maximum || number > (maximum - digit) / 10) return 0;
        number = number * 10 + digit;
    }
    *output = number;
    return 1;
}

int validate_money(const char *value, int64_t *cents)
{
    char whole[24];
    const char *dot;
    int64_t units = 0, fraction = 0;
    size_t length;
    if (!value || !cents) return 0;
    dot = c_strchr(value, '.');
    length = dot ? (size_t)(dot - value) : c_strlen(value);
    if (length == 0 || length >= sizeof whole) return 0;
    c_memcpy(whole, value, length);
    whole[length] = 0;
    if (!validate_integer(whole, 1000000000LL, &units)) return 0;
    if (dot) {
        size_t digits = c_strlen(dot + 1);
        if (digits < 1 || digits > 2 || !validate_integer(dot + 1, 99, &fraction)) return 0;
        if (digits == 1) fraction *= 10;
    }
    *cents = units * 100 + fraction;
    return 1;
}

int validate_answer(const char *input, char *output, size_t capacity)
{
    size_t used = 0;
    int space = 0;
    if (!input || !output || c_strlen(input) > 200) return 0;
    for (; *input; ++input) {
        unsigned char c = (unsigned char)*input;
        if (c < 32 || c == 127) return 0;
        if (c == ' ') {
            if (used) space = 1;
            continue;
        }
        if (used + (size_t)space + 1 >= capacity) return 0;
        if (space) output[used++] = ' ';
        space = 0;
        output[used++] = (char)c_tolower(c);
    }
    if (capacity > 0) output[used] = 0;
    return used >= 2;
}

int validate_product_id(const char *id)
{
    if (!id || !*id || c_strlen(id) > 64) return 0;
    for (; *id; ++id) {
        unsigned char c = (unsigned char)*id;
        if (!c_isalnum(c) && c != '_' && c != '-') return 0;
    }
    return 1;
}

int validate_staff_or_manager_role(const char *role)
{
    return role && (!c_strcmp(role, "manager") || !c_strcmp(role, "staff"));
}

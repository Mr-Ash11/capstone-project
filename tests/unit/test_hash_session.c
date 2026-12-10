#include "backend/core/common/hash.h"
#include "backend/core/authentication/session.h"
#include "backend/core/common/core_libc.h"
#include <assert.h>
#include <stdio.h>

static void test_pbkdf2_hashing(void)
{
    char h1[HASH_SIZE], h2[HASH_SIZE];
    hash_make("SecretPass#2026", h1, sizeof h1);
    hash_make("SecretPass#2026", h2, sizeof h2);

    assert(c_strncmp(h1, "pbkdf2_sha256$10000$", 20) == 0);
    assert(c_strcmp(h1, h2) != 0); /* Unique CSPRNG salts */
    assert(hash_check("SecretPass#2026", h1) == 1);
    assert(hash_check("SecretPass#2026", h2) == 1);
    assert(hash_check("WrongPass#2026", h1) == 0);
    assert(hash_check("SecretPass#2026", "") == 0);

    char code[16];
    random_code(code, 12);
    assert(c_strlen(code) == 12);
}

static void test_hmac_sessions(void)
{
    User u;
    c_memset(&u, 0, sizeof u);
    c_strcpy(u.id, sizeof u.id, "U1");
    c_strcpy(u.role, sizeof u.role, "admin");
    c_strcpy(u.identity, sizeof u.identity, "admin@gmail.com");
    u.token_version = 2;

    const char *secret = "unit-test-hmac-secret-32-chars-minimum";
    char token[SESSION_TOKEN_CAP];
    assert(session_create_token(&u, secret, 1700000000LL, token, sizeof token) == 1);

    AuthSession out;
    assert(session_verify_token(token, secret, 1700000100LL, &out) == 1);
    assert(c_strcmp(out.user_id, "U1") == 0);
    assert(c_strcmp(out.role, "admin") == 0);
    assert(out.token_version == 2);

    /* Expired session rejected */
    assert(session_verify_token(token, secret, 1700000000LL + SESSION_TTL_SECS + 10, &out) == 0);

    /* Wrong secret rejected */
    assert(session_verify_token(token, "wrong-secret", 1700000100LL, &out) == 0);

    /* Tampered payload rejected */
    token[2] = (token[2] == 'a') ? 'b' : 'a';
    assert(session_verify_token(token, secret, 1700000100LL, &out) == 0);
}

int main(void)
{
    test_pbkdf2_hashing();
    test_hmac_sessions();
    puts("[PASS] test_hash_session");
    return 0;
}

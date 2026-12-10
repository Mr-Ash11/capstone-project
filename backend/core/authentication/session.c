/*
 * MODULE: STATELESS HMAC-SHA256 SESSION TOKENS IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Encodes user claims as pipe-delimited hex payload signed with HMAC-SHA256:
 * <payload_hex>.<hmac_sha256_hex>
 * Verified exclusively in C using constant-time signature comparison.
 */
#include "backend/core/authentication/session.h"
#include "backend/core/common/sha256.h"
#include "backend/core/common/core_libc.h"

static int split_pipe_fields(char *buf, char **parts, int max_parts)
{
    int n = 0;
    parts[n++] = buf;
    for (char *p = buf; *p; ++p) {
        if (*p == '|' && n < max_parts) {
            *p = 0;
            parts[n++] = p + 1;
        }
    }
    return n;
}

int session_create_token(const User *user, const char *secret, int64_t now_unix,
                         char *token_out, size_t token_cap)
{
    char payload[256];
    char payload_hex[512];
    uint8_t sig[SHA256_DIGEST_SIZE];
    char sig_hex[65];
    int64_t exp = now_unix + SESSION_TTL_SECS;

    if (!user || !secret || !secret[0] || !token_out || token_cap < 160) return 0;

    c_snprintf(payload, sizeof payload, "%s|%s|%s|%d|%lld|%lld",
               user->id, user->role, user->identity, user->token_version,
               (long long)now_unix, (long long)exp);
    bytes_to_hex((const uint8_t *)payload, c_strlen(payload), payload_hex, sizeof payload_hex);

    hmac_sha256((const uint8_t *)secret, c_strlen(secret),
                (const uint8_t *)payload_hex, c_strlen(payload_hex), sig);
    bytes_to_hex(sig, sizeof sig, sig_hex, sizeof sig_hex);

    c_snprintf(token_out, token_cap, "%s.%s", payload_hex, sig_hex);
    return 1;
}

int session_verify_token(const char *token, const char *secret, int64_t now_unix,
                         AuthSession *session_out)
{
    const char *dot;
    size_t payload_hex_len;
    char payload_hex[512];
    uint8_t payload_bytes[256];
    size_t payload_len = 0;
    uint8_t expected_sig[SHA256_DIGEST_SIZE];
    char expected_hex[65];
    char *parts[6];

    if (!token || !secret || !secret[0] || !session_out) return 0;
    dot = c_strchr(token, '.');
    if (!dot || dot == token) return 0;

    payload_hex_len = (size_t)(dot - token);
    if (payload_hex_len >= sizeof payload_hex || c_strlen(dot + 1) != 64) return 0;
    c_memcpy(payload_hex, token, payload_hex_len);
    payload_hex[payload_hex_len] = 0;

    hmac_sha256((const uint8_t *)secret, c_strlen(secret),
                (const uint8_t *)payload_hex, payload_hex_len, expected_sig);
    bytes_to_hex(expected_sig, sizeof expected_sig, expected_hex, sizeof expected_hex);

    unsigned char diff = 0;
    for (size_t i = 0; i < 64; ++i) {
        diff |= (unsigned char)(expected_hex[i] ^ dot[1 + i]);
    }
    if (diff != 0) return 0;

    if (!hex_to_bytes(payload_hex, payload_bytes, sizeof payload_bytes - 1, &payload_len)) return 0;
    payload_bytes[payload_len] = 0;

    if (split_pipe_fields((char *)payload_bytes, parts, 6) != 6) return 0;

    int64_t issued = c_atoll(parts[4]);
    int64_t exp = c_atoll(parts[5]);
    if (exp <= now_unix || issued > now_unix + 300) return 0;

    c_memset(session_out, 0, sizeof *session_out);
    c_strcpy(session_out->user_id, sizeof session_out->user_id, parts[0]);
    c_strcpy(session_out->role, sizeof session_out->role, parts[1]);
    c_strcpy(session_out->identity, sizeof session_out->identity, parts[2]);
    session_out->token_version = c_atoi(parts[3]);
    session_out->issued_at = issued;
    session_out->expires_at = exp;
    return 1;
}

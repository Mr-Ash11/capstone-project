/**
 * CLOUDFLARE WORKER HTTP ADAPTER
 *
 * Responsibility:
 * - Handles CORS preflight and security headers.
 * - Applies coarse transport-layer IP rate limiting on auth endpoints.
 * - Delegates ALL API requests to the C/WASM backend via `executeCBackendViaWasm`.
 * - Attaches HttpOnly session cookies directed by the C backend.
 */
import { executeCBackendViaWasm } from "../runtime-adapter/wasm-bridge";
import type { Env } from "../runtime-adapter/env";

const rateWindow = new Map<string, { count: number; resetAt: number }>();

function isRateLimited(ip: string, path: string): boolean {
  const sensitive =
    path.startsWith("/api/auth/login") ||
    path.startsWith("/api/auth/register") ||
    path.startsWith("/api/auth/recovery") ||
    path.startsWith("/api/auth/accept-invitation");
  if (!sensitive) return false;

  const now = Date.now();
  const key = `${ip}:${path}`;
  const entry = rateWindow.get(key);
  if (!entry || now > entry.resetAt) {
    rateWindow.set(key, { count: 1, resetAt: now + 60_000 });
    return false;
  }
  entry.count += 1;
  return entry.count > 30;
}

function buildCorsHeaders(request: Request, env: Env): Headers {
  const headers = new Headers();
  const origin = request.headers.get("Origin");
  const allowed = env.ALLOWED_ORIGIN || origin || "*";
  headers.set("Access-Control-Allow-Origin", allowed);
  headers.set("Access-Control-Allow-Credentials", "true");
  headers.set("Access-Control-Allow-Methods", "GET, POST, PATCH, PUT, DELETE, OPTIONS");
  headers.set("Access-Control-Allow-Headers", "Content-Type, Authorization");
  headers.set("Vary", "Origin");
  headers.set("X-Content-Type-Options", "nosniff");
  headers.set("X-Frame-Options", "DENY");
  return headers;
}

export default {
  async fetch(request: Request, env: Env): Promise<Response> {
    const url = new URL(request.url);
    if (env.ASSETS && url.pathname !== "/api" && !url.pathname.startsWith("/api/")) {
      return env.ASSETS.fetch(request);
    }
    const cors = buildCorsHeaders(request, env);

    if (request.method === "OPTIONS") {
      return new Response(null, { status: 204, headers: cors });
    }

    const clientIp = request.headers.get("CF-Connecting-IP") || "local";
    if (isRateLimited(clientIp, url.pathname)) {
      cors.set("Content-Type", "application/json");
      return new Response(
        JSON.stringify({ ok: false, message: "Too many requests. Please wait a minute." }),
        { status: 429, headers: cors }
      );
    }

    const result = await executeCBackendViaWasm(request, env);
    cors.set("Content-Type", result.contentType);

    const isHttps = url.protocol === "https:";
    const cookieFlags = isHttps
      ? "HttpOnly; Secure; SameSite=None; Path=/; Max-Age=43200"
      : "HttpOnly; SameSite=Lax; Path=/; Max-Age=43200";

    if (result.setCookieToken) {
      cors.append(
        "Set-Cookie",
        `stockroom_session=${encodeURIComponent(result.setCookieToken)}; ${cookieFlags}`
      );
    } else if (result.clearCookie) {
      cors.append(
        "Set-Cookie",
        `stockroom_session=; HttpOnly; ${isHttps ? "Secure; SameSite=None;" : "SameSite=Lax;"} Path=/; Max-Age=0`
      );
    }

    return new Response(result.body, { status: result.status, headers: cors });
  },
};

import type { ApiEnvelope, ExecutionTrace } from "../types/stockroom";

const API_BASE = (import.meta.env.VITE_API_BASE_URL || "").replace(/\/+$/, "");

type TraceListener = (trace: ExecutionTrace) => void;
const traceListeners = new Set<TraceListener>();
const traceHistory: ExecutionTrace[] = [];

export function subscribeTraces(listener: TraceListener): () => void {
  traceListeners.add(listener);
  return () => traceListeners.delete(listener);
}

export function getRecentTraces(): ExecutionTrace[] {
  return [...traceHistory];
}

export function clearTraceHistory(): void {
  traceHistory.length = 0;
}

export function isDevTraceEnabled(): boolean {
  return import.meta.env.VITE_DEV_TRACE === "1" || import.meta.env.DEV;
}

async function request<T>(method: string, path: string, body?: unknown): Promise<ApiEnvelope<T>> {
  const url = `${API_BASE}${path}`;
  const res = await fetch(url, {
    method,
    credentials: "include",
    headers: body !== undefined ? { "Content-Type": "application/json" } : undefined,
    body: body !== undefined ? JSON.stringify(body) : undefined,
  });

  const payload = (await res.json().catch(() => ({
    ok: false,
    message: `Unexpected server response (${res.status}).`,
  }))) as ApiEnvelope<T>;

  if (payload.trace) {
    traceHistory.unshift(payload.trace);
    if (traceHistory.length > 25) traceHistory.pop();
    traceListeners.forEach((fn) => fn(payload.trace!));
  }

  return payload;
}

export async function requestText(path: string): Promise<{ ok: boolean; text: string; message?: string }> {
  const res = await fetch(`${API_BASE}${path}`, {
    method: "GET",
    credentials: "include",
  });
  const text = await res.text();
  if (!res.ok) {
    try {
      const json = JSON.parse(text);
      return { ok: false, text: "", message: json.message || "Export failed." };
    } catch {
      return { ok: false, text: "", message: "Export failed." };
    }
  }
  return { ok: true, text };
}

export const apiClient = {
  get: <T>(path: string) => request<T>("GET", path),
  post: <T>(path: string, body?: unknown) => request<T>("POST", path, body ?? {}),
  patch: <T>(path: string, body?: unknown) => request<T>("PATCH", path, body ?? {}),
  del: <T>(path: string) => request<T>("DELETE", path),
};

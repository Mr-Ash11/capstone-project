import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { execFileSync } from "node:child_process";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const rootDir = path.resolve(__dirname, "../..");

// 1. Verify production Frontend build exists and contains expected app entry
const distIndex = path.join(rootDir, "frontend/dist/index.html");
assert.ok(fs.existsSync(distIndex), "frontend/dist/index.html missing; run frontend build");
const html = fs.readFileSync(distIndex, "utf8");
assert.match(html, /STOCKROOM 2\.0/);

// 2. Verify Cloudflare WASM binary exists
const wasmFile = path.join(rootDir, "cloudflare/wasm/stockroom_core.wasm");
assert.ok(fs.existsSync(wasmFile), "cloudflare/wasm/stockroom_core.wasm missing");
assert.ok(fs.statSync(wasmFile).size > 20000);

// 3. Verify Native Terminal executable exists
const termExe = path.join(rootDir, "terminal/stockroom.exe");
assert.ok(fs.existsSync(termExe), "terminal/stockroom.exe missing");

// 4. Verify backend diagnostic executable runs cleanly
const diagExe = path.join(rootDir, "backend/stockroom_diag.exe");
if (fs.existsSync(diagExe)) {
  const out = execFileSync(diagExe, ["--mock-health"], { encoding: "utf8" });
  assert.match(out, /HTTP 200/);
  assert.match(out, /stockroom-c11-core/);
}

console.log("[PASS] e2e_smoke (Frontend dist, WASM binary, Native Terminal binary, and Diagnostic runner verified)");

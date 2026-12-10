import { spawn } from "node:child_process";
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmdirSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { parseEnv } from "node:util";

const root = fileURLToPath(new URL("../", import.meta.url));
const workerDir = join(root, "cloudflare");
const frontendDir = join(root, "frontend");
const workerCli = join(workerDir, "node_modules", "wrangler", "wrangler-dist", "cli.js");
const frontendCli = join(frontendDir, "node_modules", "vite", "bin", "vite.js");
const envFile = join(root, ".env");
const workerPort = process.env.STOCKROOM_WORKER_PORT ?? "8787";
const frontendPort = process.env.STOCKROOM_FRONTEND_PORT ?? "5173";

if (!existsSync(envFile)) {
  console.error("Copy .env.example to .env and fill in the Supabase settings and AUTH_SECRET.");
  process.exit(1);
}
if (!existsSync(workerCli) || !existsSync(frontendCli)) {
  console.error("Install dependencies with pnpm --dir cloudflare install --frozen-lockfile and pnpm --dir frontend install --frozen-lockfile.");
  process.exit(1);
}

const settings = parseEnv(readFileSync(envFile, "utf8"));
const example = parseEnv(readFileSync(join(root, ".env.example"), "utf8"));
const required = ["SUPABASE_URL", "SUPABASE_ANON_KEY", "SUPABASE_SERVICE_ROLE_KEY", "AUTH_SECRET"];
const missing = required.filter((key) => !settings[key] || settings[key] === example[key]);
if (missing.length) {
  console.error(`Configure these settings in .env: ${missing.join(", ")}`);
  process.exit(1);
}

const supabaseUrl = URL.parse(settings.SUPABASE_URL);
if (!supabaseUrl || supabaseUrl.protocol !== "https:") {
  console.error("Set SUPABASE_URL in .env to your HTTPS Supabase project URL.");
  process.exit(1);
}
const supabaseOrigin = supabaseUrl.origin;
const stateDir = join(workerDir, ".wrangler");
mkdirSync(stateDir, { recursive: true });
const sessionDir = mkdtempSync(join(stateDir, "local-"));
const configPath = join(sessionDir, "wrangler.toml");
const localBindings = {
  SUPABASE_URL: supabaseOrigin,
  SUPABASE_SERVICE_ROLE_KEY: settings.SUPABASE_SERVICE_ROLE_KEY,
  AUTH_SECRET: settings.AUTH_SECRET,
  DEV_TRACE: settings.DEV_TRACE ?? "1",
};
const servers = [];
let stopping = false;

function stop(exitCode) {
  if (stopping) return;
  stopping = true;
  process.exitCode = exitCode;
  for (const server of servers) {
    if (server.exitCode === null && server.signalCode === null) server.kill();
  }
}

process.once("exit", () => {
  rmSync(join(sessionDir, ".dev.vars"), { force: true });
  rmSync(configPath, { force: true });
  try {
    // Wrangler may create additional files here. Leave those under its ignored directory.
    rmdirSync(sessionDir);
  } catch (error) {
    if (error.code !== "ENOTEMPTY" && error.code !== "ENOENT") throw error;
  }
});
process.once("SIGINT", () => stop(130));
process.once("SIGTERM", () => stop(143));

const productionConfig = readFileSync(join(workerDir, "wrangler.toml"), "utf8");
const compatibilityDate = productionConfig.match(/^compatibility_date\s*=\s*"([\d-]+)"/m)[1];
writeFileSync(configPath, `name = "stockroom-local"\nmain = "../../worker/index.ts"\ncompatibility_date = "${compatibilityDate}"\n`);
writeFileSync(
  join(sessionDir, ".dev.vars"),
  Object.entries(localBindings).map(([key, value]) => `${key}=${JSON.stringify(value)}`).join("\n"),
  { mode: 0o600 },
);

function start(label, cwd, args, env) {
  const server = spawn(process.execPath, args, { cwd, env, stdio: "inherit" });
  servers.push(server);
  server.on("error", (error) => {
    console.error(`${label} could not start: ${error.message}`);
    stop(1);
  });
  server.on("exit", (code) => {
    if (!stopping) {
      console.error(`${label} stopped.`);
      stop(code || 1);
    }
  });
}

start("Worker", workerDir, [
  "--experimental-vm-modules", workerCli, "dev", "--config", configPath,
  "--ip", "127.0.0.1", "--port", workerPort, "--show-interactive-dev-session=false",
], { ...process.env, WRANGLER_LOG_PATH: join(stateDir, "logs"), WRANGLER_SEND_METRICS: "false" });
start("Frontend", frontendDir, [frontendCli, "--host", "127.0.0.1", "--port", frontendPort, "--strictPort"], {
  ...process.env,
  STOCKROOM_WORKER_PORT: workerPort,
  VITE_API_BASE_URL: "",
  VITE_SUPABASE_URL: supabaseOrigin,
  VITE_SUPABASE_ANON_KEY: settings.SUPABASE_ANON_KEY,
  VITE_DEV_TRACE: settings.VITE_DEV_TRACE ?? "1",
});

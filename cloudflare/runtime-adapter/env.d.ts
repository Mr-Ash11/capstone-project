export interface Env {
  ASSETS?: Fetcher;
  SUPABASE_URL: string;
  SUPABASE_SERVICE_ROLE_KEY: string;
  AUTH_SECRET: string;
  DEV_TRACE?: string;
  ALLOWED_ORIGIN?: string;
}

declare module "*.wasm" {
  const value: WebAssembly.Module;
  export default value;
}

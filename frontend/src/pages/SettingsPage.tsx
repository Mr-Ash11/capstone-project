import { useEffect, useState } from "react";
import { Cpu, Database, RefreshCw, Shield } from "lucide-react";
import { apiClient, isDevTraceEnabled } from "../services/apiClient";
import { useAuth } from "../hooks/useAuth";
import { useToast } from "../hooks/useToast";
import { getSupabaseRealtimeClient } from "../services/supabaseRealtime";
import { Badge } from "../components/Badge";

export function SettingsPage() {
  const { user } = useAuth();
  const { pushToast } = useToast();
  const [health, setHealth] = useState<{ engine: string; low_stock_limit: number } | null>(null);
  const [checking, setChecking] = useState(false);

  const checkHealth = async () => {
    setChecking(true);
    const res = await apiClient.get<{ engine: string; low_stock_limit: number }>("/api/health");
    setChecking(false);
    if (res.ok && res.data) {
      setHealth(res.data);
      pushToast("success", "C/WASM backend diagnostic passed.");
    } else {
      pushToast("error", res.message);
    }
  };

  useEffect(() => {
    void apiClient
      .get<{ engine: string; low_stock_limit: number }>("/api/health")
      .then((res) => {
        if (res.ok && res.data) setHealth(res.data);
      });
  }, []);

  const realtimeReady = Boolean(getSupabaseRealtimeClient());

  return (
    <div className="mx-auto max-w-4xl space-y-6">
      <div className="flex flex-wrap items-center justify-between gap-4">
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-[#F1F5F9]">System Settings</h1>
          <p className="mt-1 text-sm text-[#94A3B8]">
            Runtime diagnostics for the C11/WASM backend, shared PostgreSQL sync, and RBAC matrix.
          </p>
        </div>
        <button
          type="button"
          onClick={checkHealth}
          disabled={checking}
          className="inline-flex items-center gap-2 rounded-xl border border-[#263342] bg-[#151E29] px-4 py-2 text-xs font-medium text-[#F1F5F9] hover:border-[#36C99A]/50"
        >
          <RefreshCw className={`h-3.5 w-3.5 ${checking ? "animate-spin" : ""}`} />
          Test C/WASM Health
        </button>
      </div>

      <div className="grid gap-4 sm:grid-cols-2">
        <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5 space-y-3">
          <div className="flex items-center gap-2 text-sm font-semibold text-[#F1F5F9]">
            <Cpu className="h-4 w-4 text-[#36C99A]" />
            C11 WebAssembly Backend
          </div>
          <div className="space-y-1.5 text-xs text-[#94A3B8]">
            <div className="flex justify-between">
              <span>Engine:</span>
              <span className="font-mono text-[#F1F5F9]">{health?.engine ?? "Checking..."}</span>
            </div>
            <div className="flex justify-between">
              <span>Low-Stock Threshold:</span>
              <span className="font-mono text-[#F1F5F9]">&lt; {health?.low_stock_limit ?? 5}</span>
            </div>
            <div className="flex justify-between">
              <span>Dev Trace Mode:</span>
              <Badge tone={isDevTraceEnabled() ? "emerald" : "slate"}>
                {isDevTraceEnabled() ? "Enabled" : "Disabled"}
              </Badge>
            </div>
          </div>
        </div>

        <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5 space-y-3">
          <div className="flex items-center gap-2 text-sm font-semibold text-[#F1F5F9]">
            <Database className="h-4 w-4 text-[#4B91FF]" />
            Shared Supabase PostgreSQL
          </div>
          <div className="space-y-1.5 text-xs text-[#94A3B8]">
            <div className="flex justify-between">
              <span>Persistence Source:</span>
              <span className="text-[#F1F5F9]">Single PostgreSQL DB</span>
            </div>
            <div className="flex justify-between">
              <span>Realtime Channel:</span>
              <Badge tone={realtimeReady ? "emerald" : "blue"}>
                {realtimeReady ? "WebSocket Live" : "15s Sync Poll"}
              </Badge>
            </div>
            <div className="flex justify-between">
              <span>Terminal Parity:</span>
              <span className="text-[#36C99A]">Shared C Core</span>
            </div>
          </div>
        </div>
      </div>

      <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-6">
        <div className="mb-4 flex items-center gap-2">
          <Shield className="h-4 w-4 text-[#36C99A]" />
          <h2 className="text-sm font-semibold text-[#F1F5F9]">
            Active Role Permissions ({user?.role.toUpperCase()})
          </h2>
        </div>
        <div className="overflow-x-auto">
          <table className="w-full text-left text-xs">
            <thead className="border-b border-[#263342] text-[#94A3B8]">
              <tr>
                <th className="py-2.5 font-medium">Capability</th>
                <th className="py-2.5 font-medium">Admin</th>
                <th className="py-2.5 font-medium">Manager</th>
                <th className="py-2.5 font-medium">Staff</th>
              </tr>
            </thead>
            <tbody className="divide-y divide-[#263342] text-[#F1F5F9]">
              {[
                ["Add / Edit / View Products & Receive Stock", "Yes", "Yes", "Yes"],
                ["Adjust Stock & Delete Zero-Stock Products", "Yes", "Yes", "No"],
                ["Record Sales (Create / Complete / Cancel)", "Yes", "No", "Yes"],
                ["View All Orders & Movements / Edit Notes / Reports", "Yes", "Yes", "Own only (no notes/reports)"],
                ["Manage Accounts (Approve, Invite, Unlock, Disable)", "Yes", "No", "No"],
              ].map(([cap, a, m, s]) => (
                <tr key={cap}>
                  <td className="py-2.5 pr-4">{cap}</td>
                  <td className="py-2.5 pr-4 text-[#36C99A]">{a}</td>
                  <td className="py-2.5 pr-4 text-[#4B91FF]">{m}</td>
                  <td className="py-2.5 text-amber-300">{s}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      </div>
    </div>
  );
}

import { useCallback, useEffect, useState } from "react";
import { Download, Filter, RefreshCw } from "lucide-react";
import {
  ResponsiveContainer,
  BarChart,
  Bar,
  XAxis,
  YAxis,
  Tooltip,
  CartesianGrid,
} from "recharts";
import { apiClient, requestText } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { canViewReports } from "../../utils/permissions";
import { formatBdtFromCents } from "../../utils/format";
import type { ReportSummary } from "../../types/stockroom";
import { Badge } from "../../components/Badge";
import { ErrorState } from "../../components/ErrorState";
import { SkeletonTable } from "../../components/SkeletonTable";

export function ReportsPage() {
  const { user } = useAuth();
  const { pushToast } = useToast();
  const allowed = canViewReports(user?.role);

  const [report, setReport] = useState<ReportSummary | null>(null);
  const [fromDate, setFromDate] = useState("");
  const [toDate, setToDate] = useState("");
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);

  const loadReport = useCallback(async () => {
    if (!allowed) {
      setLoading(false);
      return;
    }
    setError(null);
    const params = new URLSearchParams();
    if (fromDate) params.set("from", String(Math.floor(new Date(`${fromDate}T00:00:00`).getTime() / 1000)));
    if (toDate) params.set("to", String(Math.floor(new Date(`${toDate}T23:59:59`).getTime() / 1000)));
    const qs = params.toString();

    const res = await apiClient.get<ReportSummary>(`/api/reports${qs ? `?${qs}` : ""}`);
    if (res.ok && res.data) {
      setReport(res.data);
    } else {
      setError(res.message);
    }
    setLoading(false);
  }, [allowed, fromDate, toDate]);

  useEffect(() => {
    void loadReport();
  }, [loadReport]);

  const handleExportTxt = async () => {
    const res = await requestText("/api/reports/export");
    if (!res.ok) {
      pushToast("error", res.message ?? "Could not export report.");
      return;
    }
    const blob = new Blob([res.text], { type: "text/plain;charset=utf-8" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = `stockroom-report-${new Date().toISOString().slice(0, 10)}.txt`;
    a.click();
    URL.revokeObjectURL(url);
    pushToast("success", "Downloaded C-generated TXT inventory report.");
  };

  if (!allowed) {
    return (
      <div className="rounded-2xl border border-amber-500/30 bg-amber-500/5 p-8 text-center">
        <h1 className="text-lg font-semibold text-[#F1F5F9]">Reports Restricted</h1>
        <p className="mt-1 text-sm text-[#94A3B8]">
          Reports require Admin or Manager permission.
        </p>
      </div>
    );
  }

  return (
    <div className="space-y-6">
      <div className="flex flex-wrap items-center justify-between gap-4">
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-[#F1F5F9]">
            Inventory & Sales Reports
          </h1>
          <p className="mt-1 text-sm text-[#94A3B8]">
            Calculated in C (<code className="text-[#36C99A]">reports/reports.c</code>) with exact
            integer-cent totals.
          </p>
        </div>
        <div className="flex flex-wrap items-center gap-2.5">
          <button
            type="button"
            onClick={loadReport}
            className="inline-flex items-center gap-2 rounded-xl border border-[#263342] bg-[#151E29] px-3.5 py-2 text-xs font-medium text-[#F1F5F9]"
          >
            <RefreshCw className="h-3.5 w-3.5" />
            Refresh
          </button>
          <button
            type="button"
            onClick={handleExportTxt}
            className="inline-flex items-center gap-2 rounded-xl bg-[#36C99A] px-4 py-2 text-xs font-semibold text-[#0B0F14] transition hover:brightness-110"
          >
            <Download className="h-3.5 w-3.5" />
            Export TXT Report
          </button>
        </div>
      </div>

      {/* Date Filter */}
      <div className="flex flex-wrap items-end gap-3 rounded-2xl border border-[#263342] bg-[#151E29] p-4">
        <div>
          <label className="mb-1 block text-[11px] font-medium text-[#94A3B8]">From Date</label>
          <input
            type="date"
            value={fromDate}
            onChange={(e) => setFromDate(e.target.value)}
            className="rounded-xl border border-[#263342] bg-[#0B0F14] px-3 py-2 text-xs text-[#F1F5F9]"
          />
        </div>
        <div>
          <label className="mb-1 block text-[11px] font-medium text-[#94A3B8]">To Date</label>
          <input
            type="date"
            value={toDate}
            onChange={(e) => setToDate(e.target.value)}
            className="rounded-xl border border-[#263342] bg-[#0B0F14] px-3 py-2 text-xs text-[#F1F5F9]"
          />
        </div>
        <button
          type="button"
          onClick={loadReport}
          className="inline-flex items-center gap-1.5 rounded-xl bg-[#4B91FF] px-4 py-2 text-xs font-semibold text-white"
        >
          <Filter className="h-3.5 w-3.5" />
          Apply Filter
        </button>
        {(fromDate || toDate) && (
          <button
            type="button"
            onClick={() => {
              setFromDate("");
              setToDate("");
            }}
            className="rounded-xl border border-[#263342] px-3 py-2 text-xs text-[#94A3B8]"
          >
            Clear
          </button>
        )}
      </div>

      {loading ? (
        <SkeletonTable rows={5} cols={4} />
      ) : error || !report ? (
        <ErrorState message={error ?? "No report data."} onRetry={loadReport} />
      ) : (
        <>
          <div className="grid gap-4 sm:grid-cols-2 lg:grid-cols-4">
            <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
              <div className="text-xs text-[#94A3B8]">Stock Valuation</div>
              <div className="mt-2 text-xl font-bold text-[#F1F5F9]">
                {formatBdtFromCents(report.stock_value_cents)}
              </div>
              <div className="mt-1 text-xs text-[#94A3B8]">
                {report.active_products} SKUs • {report.total_units.toLocaleString()} units
              </div>
            </div>
            <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
              <div className="text-xs text-[#94A3B8]">Filtered Sales Revenue</div>
              <div className="mt-2 text-xl font-bold text-[#36C99A]">
                {formatBdtFromCents(report.filtered_sales_cents)}
              </div>
              <div className="mt-1 text-xs text-[#94A3B8]">
                {report.filtered_orders} order(s) in range
              </div>
            </div>
            <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
              <div className="text-xs text-[#94A3B8]">Order Status Breakdown</div>
              <div className="mt-2 text-xl font-bold text-[#F1F5F9]">
                {report.completed_orders} Completed
              </div>
              <div className="mt-1 text-xs text-[#94A3B8]">
                {report.draft_orders} draft • {report.cancelled_orders} cancelled
              </div>
            </div>
            <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
              <div className="text-xs text-[#94A3B8]">Movement Units (Filtered)</div>
              <div className="mt-2 text-xl font-bold text-[#4B91FF]">
                {report.filtered_movements} Events
              </div>
              <div className="mt-1 text-xs text-[#94A3B8]">
                +{report.receipt_units} in • -{report.sale_units} sold • {report.adjustment_net_units >= 0 ? "+" : ""}
                {report.adjustment_net_units} adj
              </div>
            </div>
          </div>

          <div className="grid gap-6 lg:grid-cols-2">
            <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
              <h2 className="mb-4 text-sm font-semibold text-[#F1F5F9]">Category Breakdown</h2>
              {report.categories.length === 0 ? (
                <p className="text-xs text-[#94A3B8]">No categories found.</p>
              ) : (
                <div className="h-64 w-full">
                  <ResponsiveContainer width="100%" height="100%">
                    <BarChart
                      data={report.categories.map((c) => ({
                        category: c.category,
                        units: c.units,
                        valueBdt: Math.round(c.value_cents / 100),
                      }))}
                    >
                      <CartesianGrid stroke="#263342" strokeDasharray="3 3" vertical={false} />
                      <XAxis dataKey="category" stroke="#94A3B8" fontSize={12} />
                      <YAxis stroke="#94A3B8" fontSize={12} />
                      <Tooltip
                        contentStyle={{
                          backgroundColor: "#101720",
                          borderColor: "#263342",
                          borderRadius: "12px",
                          color: "#F1F5F9",
                          fontSize: "12px",
                        }}
                      />
                      <Bar dataKey="units" name="Units" fill="#4B91FF" radius={[6, 6, 0, 0]} />
                    </BarChart>
                  </ResponsiveContainer>
                </div>
              )}
            </div>

            <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
              <h2 className="mb-4 text-sm font-semibold text-[#F1F5F9]">
                Low Stock Products (&lt; 5 Units)
              </h2>
              {report.low_stock.length === 0 ? (
                <p className="text-xs text-[#94A3B8]">No low-stock products detected.</p>
              ) : (
                <div className="space-y-2.5">
                  {report.low_stock.map((p) => (
                    <div
                      key={p.id}
                      className="flex items-center justify-between rounded-xl border border-[#263342] bg-[#0B0F14] px-4 py-2.5 text-xs"
                    >
                      <div>
                        <span className="font-mono text-[#4B91FF]">{p.id}</span>{" "}
                        <span className="font-medium text-[#F1F5F9]">{p.name}</span>
                      </div>
                      <Badge tone="amber">{p.quantity} units</Badge>
                    </div>
                  ))}
                </div>
              )}
            </div>
          </div>
        </>
      )}
    </div>
  );
}

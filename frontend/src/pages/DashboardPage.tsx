import { useCallback, useEffect, useState } from "react";
import { Link } from "react-router-dom";
import {
  Package,
  AlertTriangle,
  TrendingUp,
  Boxes,
  PlusSquare,
  ShoppingCart,
  RefreshCw,
} from "lucide-react";
import {
  ResponsiveContainer,
  BarChart,
  Bar,
  XAxis,
  YAxis,
  Tooltip,
  CartesianGrid,
} from "recharts";
import { apiClient } from "../services/apiClient";
import { useAuth } from "../hooks/useAuth";
import { useRealtimeSync } from "../hooks/useRealtimeSync";
import { canRecordSales, canViewReports } from "../utils/permissions";
import { formatBdtFromCents, formatTimestamp } from "../utils/format";
import type { Order, Product, ReportSummary, StockMovement } from "../types/stockroom";
import { Badge } from "../components/Badge";
import { SkeletonTable } from "../components/SkeletonTable";
import { ErrorState } from "../components/ErrorState";

export function DashboardPage() {
  const { user } = useAuth();
  const [products, setProducts] = useState<Product[]>([]);
  const [orders, setOrders] = useState<Order[]>([]);
  const [movements, setMovements] = useState<StockMovement[]>([]);
  const [report, setReport] = useState<ReportSummary | null>(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);

  const loadData = useCallback(async () => {
    setError(null);
    const reqs: Promise<unknown>[] = [
      apiClient.get<Product[]>("/api/products"),
      apiClient.get<Order[]>("/api/orders"),
      apiClient.get<StockMovement[]>("/api/stock-history"),
    ];
    const showRep = canViewReports(user?.role);
    if (showRep) reqs.push(apiClient.get<ReportSummary>("/api/reports"));

    try {
      const results = await Promise.all(reqs);
      const pRes = results[0] as Awaited<ReturnType<typeof apiClient.get<Product[]>>>;
      const oRes = results[1] as Awaited<ReturnType<typeof apiClient.get<Order[]>>>;
      const mRes = results[2] as Awaited<ReturnType<typeof apiClient.get<StockMovement[]>>>;

      if (!pRes.ok) {
        setError(pRes.message);
        setLoading(false);
        return;
      }
      setProducts(pRes.data ?? []);
      if (oRes.ok) setOrders(oRes.data ?? []);
      if (mRes.ok) setMovements(mRes.data ?? []);
      if (showRep && results[3]) {
        const rRes = results[3] as Awaited<ReturnType<typeof apiClient.get<ReportSummary>>>;
        if (rRes.ok && rRes.data) setReport(rRes.data);
      }
    } catch {
      setError("Could not reach the C/WASM backend.");
    } finally {
      setLoading(false);
    }
  }, [user?.role]);

  useEffect(() => {
    void loadData();
  }, [loadData]);

  useRealtimeSync(loadData, true);

  const totalUnits = report
    ? report.total_units
    : products.reduce((sum, p) => sum + p.quantity, 0);
  const lowStockList = products.filter((p) => p.low_stock);
  const stockValueCents = report
    ? report.stock_value_cents
    : products.reduce((sum, p) => sum + p.quantity * p.price_cents, 0);
  const completedSalesCents = report
    ? report.completed_sales_cents
    : orders.filter((o) => o.status === "completed").reduce((s, o) => s + o.total_cents, 0);

  const categoryChartData = (() => {
    if (report?.categories?.length) {
      return report.categories.map((c) => ({
        category: c.category,
        units: c.units,
        valueBdt: Math.round(c.value_cents / 100),
      }));
    }
    const map = new Map<string, { units: number; valueCents: number }>();
    for (const p of products) {
      const cur = map.get(p.category) ?? { units: 0, valueCents: 0 };
      cur.units += p.quantity;
      cur.valueCents += p.quantity * p.price_cents;
      map.set(p.category, cur);
    }
    return Array.from(map.entries()).map(([category, v]) => ({
      category,
      units: v.units,
      valueBdt: Math.round(v.valueCents / 100),
    }));
  })();

  if (loading) {
    return (
      <div className="space-y-6">
        <div className="grid gap-4 sm:grid-cols-2 xl:grid-cols-4">
          {Array.from({ length: 4 }).map((_, i) => (
            <div key={i} className="h-28 animate-pulse rounded-2xl border border-[#263342] bg-[#151E29]" />
          ))}
        </div>
        <SkeletonTable rows={5} cols={4} />
      </div>
    );
  }

  if (error) return <ErrorState message={error} onRetry={loadData} />;

  return (
    <div className="space-y-6">
      {/* Header */}
      <div className="flex flex-wrap items-center justify-between gap-4">
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-[#F1F5F9]">Operations Dashboard</h1>
          <p className="mt-1 text-sm text-[#94A3B8]">
            Live inventory, sales, and movement telemetry powered by C11/WASM & Supabase PostgreSQL.
          </p>
        </div>
        <div className="flex flex-wrap items-center gap-2.5">
          <button
            type="button"
            onClick={loadData}
            className="inline-flex items-center gap-2 rounded-xl border border-[#263342] bg-[#151E29] px-3.5 py-2 text-xs font-medium text-[#F1F5F9] transition hover:border-[#4B91FF]/50"
          >
            <RefreshCw className="h-3.5 w-3.5" />
            Refresh
          </button>
          <Link
            to="/products/add"
            className="inline-flex items-center gap-2 rounded-xl bg-[#36C99A] px-4 py-2 text-xs font-semibold text-[#0B0F14] transition hover:brightness-110"
          >
            <PlusSquare className="h-3.5 w-3.5" />
            Add Product
          </Link>
          {canRecordSales(user?.role) && (
            <Link
              to="/sales"
              className="inline-flex items-center gap-2 rounded-xl bg-[#4B91FF] px-4 py-2 text-xs font-semibold text-white transition hover:brightness-110"
            >
              <ShoppingCart className="h-3.5 w-3.5" />
              New Sale
            </Link>
          )}
        </div>
      </div>

      {/* KPI Cards */}
      <div className="grid gap-4 sm:grid-cols-2 xl:grid-cols-4">
        <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
          <div className="flex items-center justify-between text-xs font-medium text-[#94A3B8]">
            <span>Active Products</span>
            <Package className="h-4 w-4 text-[#36C99A]" />
          </div>
          <div className="mt-3 text-2xl font-bold text-[#F1F5F9]">{products.length}</div>
          <div className="mt-1 text-xs text-[#94A3B8]">{totalUnits.toLocaleString()} total units</div>
        </div>

        <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
          <div className="flex items-center justify-between text-xs font-medium text-[#94A3B8]">
            <span>Inventory Valuation</span>
            <Boxes className="h-4 w-4 text-[#4B91FF]" />
          </div>
          <div className="mt-3 text-2xl font-bold text-[#F1F5F9]">
            {formatBdtFromCents(stockValueCents)}
          </div>
          <div className="mt-1 text-xs text-[#94A3B8]">Calculated in integer cents</div>
        </div>

        <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
          <div className="flex items-center justify-between text-xs font-medium text-[#94A3B8]">
            <span>{canViewReports(user?.role) ? "Total Completed Sales" : "My Completed Sales"}</span>
            <TrendingUp className="h-4 w-4 text-[#36C99A]" />
          </div>
          <div className="mt-3 text-2xl font-bold text-[#F1F5F9]">
            {formatBdtFromCents(completedSalesCents)}
          </div>
          <div className="mt-1 text-xs text-[#94A3B8]">
            {orders.filter((o) => o.status === "completed").length} completed order(s)
          </div>
        </div>

        <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
          <div className="flex items-center justify-between text-xs font-medium text-[#94A3B8]">
            <span>Low Stock Alerts (&lt;5)</span>
            <AlertTriangle className="h-4 w-4 text-amber-400" />
          </div>
          <div className="mt-3 text-2xl font-bold text-amber-300">{lowStockList.length}</div>
          <div className="mt-1 text-xs text-[#94A3B8]">Items needing replenishment</div>
        </div>
      </div>

      {/* Charts + Low Stock */}
      <div className="grid gap-6 lg:grid-cols-3">
        <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5 lg:col-span-2">
          <div className="mb-4 flex items-center justify-between">
            <div>
              <h2 className="text-sm font-semibold text-[#F1F5F9]">Stock Value by Category (BDT)</h2>
              <p className="text-xs text-[#94A3B8]">Live distribution across active inventory</p>
            </div>
          </div>
          {categoryChartData.length === 0 ? (
            <div className="flex h-64 items-center justify-center text-xs text-[#94A3B8]">
              Add products to visualize category stock valuation.
            </div>
          ) : (
            <div className="h-64 w-full">
              <ResponsiveContainer width="100%" height="100%">
                <BarChart data={categoryChartData}>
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
                  <Bar dataKey="valueBdt" name="Value (BDT)" fill="#36C99A" radius={[6, 6, 0, 0]} />
                </BarChart>
              </ResponsiveContainer>
            </div>
          )}
        </div>

        <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-5">
          <div className="mb-4 flex items-center justify-between">
            <h2 className="text-sm font-semibold text-[#F1F5F9]">Low Stock Queue</h2>
            <Link to="/inventory" className="text-xs text-[#4B91FF] hover:underline">
              Replenish
            </Link>
          </div>
          {lowStockList.length === 0 ? (
            <div className="rounded-xl border border-dashed border-[#263342] p-6 text-center text-xs text-[#94A3B8]">
              All active products are healthy (&ge; 5 units).
            </div>
          ) : (
            <div className="space-y-2.5">
              {lowStockList.slice(0, 6).map((p) => (
                <div
                  key={p.id}
                  className="flex items-center justify-between rounded-xl border border-[#263342] bg-[#0B0F14]/70 px-3.5 py-2.5"
                >
                  <div className="min-w-0">
                    <div className="truncate text-xs font-medium text-[#F1F5F9]">{p.name}</div>
                    <div className="font-mono text-[11px] text-[#94A3B8]">{p.id}</div>
                  </div>
                  <Badge tone="amber">{p.quantity} left</Badge>
                </div>
              ))}
            </div>
          )}
        </div>
      </div>

      {/* Recent Stock Movements */}
      <div className="rounded-2xl border border-[#263342] bg-[#151E29]">
        <div className="flex items-center justify-between border-b border-[#263342] px-5 py-4">
          <h2 className="text-sm font-semibold text-[#F1F5F9]">Recent Stock Movements</h2>
          <Link to="/stock-history" className="text-xs text-[#4B91FF] hover:underline">
            View Full History
          </Link>
        </div>
        {movements.length === 0 ? (
          <div className="p-8 text-center text-xs text-[#94A3B8]">No stock movements yet.</div>
        ) : (
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-[#263342] text-[#94A3B8]">
                <tr>
                  <th className="px-5 py-3 font-medium">ID</th>
                  <th className="px-5 py-3 font-medium">Product</th>
                  <th className="px-5 py-3 font-medium">Type</th>
                  <th className="px-5 py-3 font-medium">Delta</th>
                  <th className="px-5 py-3 font-medium">After</th>
                  <th className="px-5 py-3 font-medium">Note</th>
                  <th className="px-5 py-3 font-medium">Time</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-[#263342]">
                {movements.slice(0, 6).map((m) => (
                  <tr key={m.id} className="hover:bg-[#0B0F14]/40">
                    <td className="px-5 py-3 font-mono text-[#94A3B8]">{m.id}</td>
                    <td className="px-5 py-3 font-mono text-[#F1F5F9]">{m.product_id}</td>
                    <td className="px-5 py-3">
                      <Badge
                        tone={
                          m.type === "receipt" ? "emerald" : m.type === "sale" ? "blue" : "amber"
                        }
                      >
                        {m.type}
                      </Badge>
                    </td>
                    <td
                      className={`px-5 py-3 font-mono font-semibold ${
                        m.delta >= 0 ? "text-[#36C99A]" : "text-rose-400"
                      }`}
                    >
                      {m.delta >= 0 ? `+${m.delta}` : m.delta}
                    </td>
                    <td className="px-5 py-3 font-mono text-[#F1F5F9]">{m.after_quantity}</td>
                    <td className="px-5 py-3 text-[#94A3B8]">{m.note}</td>
                    <td className="px-5 py-3 text-[#94A3B8]">{formatTimestamp(m.created_at)}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}
      </div>
    </div>
  );
}

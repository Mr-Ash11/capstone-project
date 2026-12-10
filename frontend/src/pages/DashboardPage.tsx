import { useCallback, useEffect, useState } from "react";
import { Link } from "react-router-dom";
import { apiClient } from "../services/apiClient";
import { useAuth } from "../hooks/useAuth";
import { useRealtimeSync } from "../hooks/useRealtimeSync";
import { canRecordSales, canViewReports } from "../utils/permissions";
import { formatBdtFromCents, formatTimestamp } from "../utils/format";
import type { Order, Product, ReportSummary, StockMovement } from "../types/stockroom";
import { Badge } from "../components/Badge";
import { DashboardSkeleton } from "../components/DashboardSkeleton";
import { ErrorState } from "../components/ErrorState";
import { InventoryCategoryChart } from "../components/InventoryCategoryChart";
import { RefreshButton } from "../components/RefreshButton";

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
    const showRep = canViewReports(user);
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
  const outOfStockCount = products.filter((p) => p.quantity === 0).length;
  const stockValueCents = report
    ? report.stock_value_cents
    : products.reduce((sum, p) => sum + p.quantity * p.price_cents, 0);
  const completedSalesCents = report
    ? report.completed_sales_cents
    : orders.filter((o) => o.status === "completed").reduce((s, o) => s + o.total_cents, 0);

  const categoryTotals = (() => {
    const entries = report?.categories?.length
      ? report.categories.map((row) => ({ category: row.category, units: row.units, valueCents: row.value_cents }))
      : products.map((product) => ({ category: product.category, units: product.quantity, valueCents: product.quantity * product.price_cents }));

    const totals = new Map<string, (typeof entries)[number]>();
    for (const entry of entries) {
      const name = entry.category.trim().replace(/\s+/g, " ") || "Uncategorized";
      const key = name.toLowerCase();
      const total = totals.get(key);
      if (total) {
        total.units += entry.units;
        total.valueCents += entry.valueCents;
      } else {
        totals.set(key, { ...entry, category: name });
      }
    }
    return Array.from(totals.values());
  })();

  if (loading) return <DashboardSkeleton />;

  if (error) return <ErrorState message={error} onRetry={loadData} />;


  const dateLabel = new Intl.DateTimeFormat("en-GB", {
    weekday: "long", day: "numeric", month: "long",
  }).format(new Date());
  const completedOrders = report?.completed_orders ?? orders.filter((order) => order.status === "completed").length;
  const metrics = [
    { label: "Active products", value: products.length.toLocaleString(), detail: `${totalUnits.toLocaleString()} units on hand` },
    { label: "Inventory value", value: formatBdtFromCents(stockValueCents) },
    { label: canViewReports(user) ? "Completed sales" : "My completed sales", value: formatBdtFromCents(completedSalesCents), detail: `${completedOrders.toLocaleString()} completed ${completedOrders === 1 ? "order" : "orders"}` },
    { label: "Below stock threshold", value: lowStockList.length.toLocaleString(), detail: `${outOfStockCount.toLocaleString()} out of stock` },
  ];
  const productNames = new Map(products.map((product) => [product.id, product.name]));

  return (
    <div className="space-y-4">
      <header className="overview-header">
        <div>
          <h1 id="dashboard-title">Operations overview</h1>
          <p className="mt-1 text-sm text-muted">{dateLabel}</p>
        </div>
        <div className="overview-actions">
          <RefreshButton onRefresh={loadData} />
          {canRecordSales(user) && <Link to="/sales" className="action-button action-primary">New sale</Link>}
        </div>
      </header>

      <dl className="stock-summary" aria-label="Stock and sales totals">
        {metrics.map(({ label, value, detail }) => (
          <div key={label}>
            <dt>{label}</dt>
            <dd className="summary-number">{value}</dd>
            {detail && <dd className="summary-detail">{detail}</dd>}
          </div>
        ))}
      </dl>

      <InventoryCategoryChart categories={categoryTotals} />

      <section className="data-register" aria-labelledby="replenishment-heading">
        <div className="register-header flex-wrap items-center">
          <div className="flex flex-wrap items-baseline gap-x-3">
            <h2 id="replenishment-heading">Replenishment</h2>
            <p className="text-sm text-muted">
              {products.length === 0 ? "No products to track." : lowStockList.length === 0 ? "All products meet the minimum quantity." : `${lowStockList.length} below the stock threshold`}
            </p>
          </div>
          <Link to="/inventory" className="text-accent hover:underline">Manage stock</Link>
        </div>
        {lowStockList.length > 0 && (
          <ul className="grid gap-x-5 px-4 py-1 sm:grid-cols-2 xl:grid-cols-3">
            {lowStockList.slice().sort((a, b) => a.quantity - b.quantity).slice(0, 6).map((product) => (
              <li key={product.id} className="flex min-w-0 items-center justify-between gap-3 border-b border-line py-2 last:border-b-0">
                <span className="min-w-0 truncate text-sm font-semibold" title={product.name}>{product.name}</span>
                <span className="stock-warning">{product.quantity === 0 ? "Out of stock" : `${product.quantity} left`}</span>
              </li>
            ))}
          </ul>
        )}
      </section>

      {/* Recent Stock Movements */}
      <div className="data-register">
        <div className="register-header items-center">
          <h2>Recent stock movements</h2>
          <Link to="/stock-history" className="text-xs text-accent hover:underline">
            View history
          </Link>
        </div>
        {movements.length === 0 ? (
          <div className="p-8 text-center text-xs text-muted">No stock movements yet.</div>
        ) : (
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-line text-muted">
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
              <tbody className="divide-y divide-line">
                {movements.slice(0, 6).map((m) => (
                  <tr key={m.id} className="hover:bg-canvas/40">
                    <td className="px-5 py-3 font-mono text-muted">{m.id}</td>
                    <td className="px-5 py-3 font-medium text-ink">{productNames.get(m.product_id) ?? m.product_id}</td>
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
                        m.delta >= 0 ? "text-emerald-700" : "text-rose-700"
                      }`}
                    >
                      {m.delta >= 0 ? `+${m.delta}` : m.delta}
                    </td>
                    <td className="px-5 py-3 font-mono text-ink">{m.after_quantity}</td>
                    <td className="px-5 py-3 text-muted">{m.note}</td>
                    <td className="px-5 py-3 text-muted">{formatTimestamp(m.created_at)}</td>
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

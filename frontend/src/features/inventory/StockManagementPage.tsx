import React, { useCallback, useEffect, useState } from "react";
import { PackagePlus, SlidersHorizontal } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { useRealtimeSync } from "../../hooks/useRealtimeSync";
import { canAdjustStock, canReceiveStock } from "../../utils/permissions";
import type { Product } from "../../types/stockroom";
import { Badge } from "../../components/Badge";
import { StockAdjustmentRequests } from "./StockAdjustmentRequests";

export function StockManagementPage() {
  const { user } = useAuth();
  const { pushToast } = useToast();
  const allowAdjust = canAdjustStock(user);
  const allowReceive = canReceiveStock(user);
  const canChangeStock = allowReceive || allowAdjust;

  const [products, setProducts] = useState<Product[]>([]);
  const [selectedId, setSelectedId] = useState("");
  const [mode, setMode] = useState<"receive" | "adjust">("receive");
  const [quantity, setQuantity] = useState("");
  const [note, setNote] = useState("");
  const [busy, setBusy] = useState(false);

  const loadProducts = useCallback(async () => {
    const res = await apiClient.get<Product[]>("/api/products");
    if (res.ok && res.data) {
      setProducts(res.data);
      if (!selectedId && res.data.length > 0) setSelectedId(res.data[0].id);
    }
  }, [selectedId]);

  useEffect(() => {
    void loadProducts();
  }, [loadProducts]);

  useRealtimeSync(loadProducts, true);

  const selectedProduct = products.find((p) => p.id === selectedId);

  const handleSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!selectedId || (mode === "receive" ? !allowReceive : !allowAdjust)) return;
    setBusy(true);
    const endpoint = mode === "receive" ? "/api/inventory/receive" : "/api/inventory/adjust";
    const res = await apiClient.post(endpoint, {
      product_id: selectedId,
      quantity: quantity.trim(),
      note: note.trim(),
    });
    setBusy(false);

    if (res.ok) {
      pushToast("success", res.message);
      setQuantity("");
      setNote("");
      void loadProducts();
    } else {
      pushToast("error", res.message);
    }
  };

  return (
    <div className="space-y-6">
      <div>
        <h1 className="text-2xl font-bold tracking-tight text-ink">Stock Management</h1>
        <p className="mt-1 text-sm text-muted">
          View stock levels and record authorized receipts or count adjustments.
        </p>
      </div>

      <div className={canChangeStock ? "grid gap-6 lg:grid-cols-5" : ""}>
        {canChangeStock && (
        <div className="rounded-2xl border border-line bg-surface p-6 lg:col-span-2">
          <div className="mb-5 flex gap-2 rounded-xl border border-line bg-canvas p-1">
            <button
              type="button"
              onClick={() => setMode("receive")}
              className={`flex flex-1 items-center justify-center gap-1.5 rounded-lg py-2 text-xs font-semibold transition ${
                mode === "receive"
                  ? "bg-brand text-white"
                  : "text-muted hover:text-ink"
              }`}
            >
              <PackagePlus className="h-3.5 w-3.5" />
              Receive Stock
            </button>
            {allowAdjust && (
              <button
                type="button"
                onClick={() => setMode("adjust")}
                className={`flex flex-1 items-center justify-center gap-1.5 rounded-lg py-2 text-xs font-semibold transition ${
                  mode === "adjust"
                    ? "bg-accent text-white"
                    : "text-muted hover:text-ink"
                }`}
              >
                <SlidersHorizontal className="h-3.5 w-3.5" />
                Adjust Count
              </button>
            )}
          </div>

          <form onSubmit={handleSubmit} className="space-y-4">
            <div>
              <label className="mb-1.5 block text-xs font-medium text-muted">Product</label>
              <select
                value={selectedId}
                onChange={(e) => setSelectedId(e.target.value)}
                className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
              >
                {products.map((p) => (
                  <option key={p.id} value={p.id}>
                    {p.id} — {p.name} (Qty: {p.quantity})
                  </option>
                ))}
              </select>
            </div>

            {selectedProduct && (
              <div className="rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-xs">
                <div className="flex justify-between text-muted">
                  <span>Current On-Hand Stock:</span>
                  <span className="font-mono font-semibold text-ink">
                    {selectedProduct.quantity}
                  </span>
                </div>
              </div>
            )}

            <div>
              <label className="mb-1.5 block text-xs font-medium text-muted">
                {mode === "receive" ? "Quantity Received (+)" : "New Counted Total (=)"}
              </label>
              <input
                required
                value={quantity}
                onChange={(e) => setQuantity(e.target.value)}
                placeholder={mode === "receive" ? "e.g. 25" : "e.g. 42"}
                className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 font-mono text-sm text-ink outline-none focus:border-brand"
              />
            </div>

            <div>
              <label className="mb-1.5 block text-xs font-medium text-muted">
                Movement Note (Optional)
              </label>
              <input
                value={note}
                onChange={(e) => setNote(e.target.value)}
                placeholder={
                  mode === "receive" ? "Supplier invoice #..." : "Physical inventory audit"
                }
                className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
              />
            </div>

            <button
              type="submit"
              disabled={busy || products.length === 0}
              className={`w-full rounded-xl px-4 py-2.5 text-xs font-semibold transition hover:brightness-110 disabled:opacity-50 ${
                mode === "receive"
                  ? "bg-brand text-white"
                  : "bg-accent text-white"
              }`}
            >
              {busy
                ? "Processing..."
                : mode === "receive"
                ? "Record Stock Receipt"
                : "Apply Stock Adjustment"}
            </button>
          </form>
        </div>
        )}

        {/* Live Stock Table */}
        <div className="rounded-2xl border border-line bg-surface lg:col-span-3">
          <div className="border-b border-line px-5 py-4">
            <h2 className="text-sm font-semibold text-ink">Live Inventory Levels</h2>
          </div>
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-line text-muted">
                <tr>
                  <th className="px-5 py-3 font-medium">ID</th>
                  <th className="px-5 py-3 font-medium">Product</th>
                  <th className="px-5 py-3 font-medium">Quantity</th>
                  <th className="px-5 py-3 font-medium">Health</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-line">
                {products.map((p) => (
                  <tr
                    key={p.id}
                    onClick={() => setSelectedId(p.id)}
                    className={`cursor-pointer transition hover:bg-canvas/50 ${
                      p.id === selectedId ? "bg-brand/5" : ""
                    }`}
                  >
                    <td className="px-5 py-3 font-mono text-accent">{p.id}</td>
                    <td className="px-5 py-3 font-medium text-ink">{p.name}</td>
                    <td className="px-5 py-3 font-mono font-semibold text-ink">
                      {p.quantity}
                    </td>
                    <td className="px-5 py-3">
                      <Badge tone={p.low_stock ? "amber" : "emerald"}>
                        {p.low_stock ? "Low Stock" : "Healthy"}
                      </Badge>
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </div>
      </div>
      <StockAdjustmentRequests products={products} onStockChanged={loadProducts} />
    </div>
  );
}

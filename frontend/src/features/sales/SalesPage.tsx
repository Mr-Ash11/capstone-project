import { useCallback, useEffect, useState } from "react";
import { ShoppingCart, Plus, Trash2, CheckCircle2, XCircle, Receipt, Search } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { useRealtimeSync } from "../../hooks/useRealtimeSync";
import { canRecordSales } from "../../utils/permissions";
import { formatBdtFromCents } from "../../utils/format";
import type { Product } from "../../types/stockroom";
import { Badge } from "../../components/Badge";

interface CartLine {
  product: Product;
  quantity: number;
}

export function SalesPage() {
  const { user } = useAuth();
  const { pushToast } = useToast();
  const allowed = canRecordSales(user);

  const [products, setProducts] = useState<Product[]>([]);
  const [search, setSearch] = useState("");
  const [cart, setCart] = useState<CartLine[]>([]);
  const [draftOrder, setDraftOrder] = useState<{ order_id: string; total_cents: number } | null>(
    null
  );
  const [busy, setBusy] = useState(false);

  const loadProducts = useCallback(async () => {
    const res = await apiClient.get<Product[]>("/api/products");
    if (res.ok && res.data) {
      setProducts(res.data.filter((p) => p.active && p.quantity > 0));
    }
  }, []);

  useEffect(() => {
    void loadProducts();
  }, [loadProducts]);

  useRealtimeSync(loadProducts, true);

  if (!allowed) {
    return (
      <div className="rounded-2xl border border-amber-500/30 bg-amber-500/5 p-8 text-center">
        <h1 className="text-lg font-semibold text-ink">Sales Restricted</h1>
        <p className="mt-1 text-sm text-muted">
          Your account does not have permission to record sales.
        </p>
      </div>
    );
  }

  const addToCart = (product: Product) => {
    setCart((prev) => {
      const existing = prev.find((l) => l.product.id === product.id);
      if (existing) {
        if (existing.quantity >= product.quantity) {
          pushToast("error", `Cannot exceed available stock (${product.quantity}) for ${product.id}.`);
          return prev;
        }
        return prev.map((l) =>
          l.product.id === product.id ? { ...l, quantity: l.quantity + 1 } : l
        );
      }
      if (prev.length >= 20) {
        pushToast("error", "Maximum 20 distinct products per order.");
        return prev;
      }
      return [...prev, { product, quantity: 1 }];
    });
  };

  const updateQty = (productId: string, qty: number) => {
    setCart((prev) =>
      prev.map((l) => {
        if (l.product.id !== productId) return l;
        const clamped = Math.max(1, Math.min(qty, l.product.quantity));
        return { ...l, quantity: clamped };
      })
    );
  };

  const removeFromCart = (productId: string) => {
    setCart((prev) => prev.filter((l) => l.product.id !== productId));
  };

  const cartTotalCents = cart.reduce((s, l) => s + l.quantity * l.product.price_cents, 0);

  const handleCreateDraft = async () => {
    if (cart.length === 0) return;
    setBusy(true);
    const itemsSpec = cart.map((l) => `${l.product.id}:${l.quantity}`).join(",");
    const res = await apiClient.post<{ order_id: string; total_cents: number }>(
      "/api/sales/draft",
      { items_spec: itemsSpec }
    );
    setBusy(false);

    if (res.ok && res.data) {
      setDraftOrder(res.data);
      pushToast("info", `${res.message} (${res.data.order_id})`);
    } else {
      pushToast("error", res.message);
    }
  };

  const handleCompleteDraft = async () => {
    if (!draftOrder) return;
    setBusy(true);
    const res = await apiClient.post(`/api/sales/${encodeURIComponent(draftOrder.order_id)}/complete`);
    setBusy(false);

    if (res.ok) {
      pushToast("success", res.message);
      setDraftOrder(null);
      setCart([]);
      void loadProducts();
    } else {
      pushToast("error", res.message);
    }
  };

  const handleCancelDraft = async () => {
    if (!draftOrder) return;
    setBusy(true);
    const res = await apiClient.post(`/api/sales/${encodeURIComponent(draftOrder.order_id)}/cancel`);
    setBusy(false);

    if (res.ok) {
      pushToast("info", res.message);
      setDraftOrder(null);
    } else {
      pushToast("error", res.message);
    }
  };

  const query = search.trim().toLowerCase();
  const visibleProducts = products.filter((product) =>
    [product.name, product.id, product.category].some((value) => value.toLowerCase().includes(query)),
  );

  return (
    <div className="space-y-6">
      <div>
        <h1 className="text-2xl font-bold tracking-tight text-ink">Point of sale</h1>
        <p className="mt-1 text-sm text-muted">
          Add up to 20 products, review the draft, and complete the sale.
        </p>
      </div>

      <div className="grid gap-6 lg:grid-cols-5">
        {/* Product Selector */}
        <div className="rounded-2xl border border-line bg-surface lg:col-span-3">
          <div className="space-y-3 border-b border-line px-5 py-4">
            <h2 className="text-base font-extrabold text-ink">Available products</h2>
            <label className="relative block">
              <span className="sr-only">Search available products</span>
              <Search size={16} className="pointer-events-none absolute left-3 top-3.5 text-muted" />
              <input value={search} onChange={(event) => setSearch(event.target.value)} placeholder="Search products or SKUs" className="w-full rounded-lg border border-line bg-canvas py-2 pl-9 pr-3 text-sm" />
            </label>
          </div>
          {visibleProducts.length === 0 ? (
            <div className="p-8 text-center text-xs text-muted">
              {products.length ? "No products match your search." : "Receive stock to make products available for sale."}
            </div>
          ) : (
            <div className="divide-y divide-line">
              {visibleProducts.map((p) => (
                <div
                  key={p.id}
                  className="flex items-center justify-between gap-4 px-5 py-3.5 hover:bg-canvas/40"
                >
                  <div className="min-w-0">
                    <div className="flex items-center gap-2">
                      <span className="font-mono text-xs font-semibold text-accent">{p.id}</span>
                      <span className="truncate text-sm font-medium text-ink">{p.name}</span>
                    </div>
                    <div className="mt-0.5 text-xs text-muted">
                      {p.category} • {formatBdtFromCents(p.price_cents)} •{" "}
                      <span className="text-brand">{p.quantity} in stock</span>
                    </div>
                  </div>
                  <button
                    type="button"
                    disabled={Boolean(draftOrder)}
                    onClick={() => addToCart(p)}
                    className="inline-flex shrink-0 items-center gap-1.5 rounded-xl border border-line bg-canvas px-3 py-1.5 text-xs font-medium text-ink transition hover:border-brand/50 hover:text-brand disabled:opacity-40"
                  >
                    <Plus className="h-3.5 w-3.5" />
                    Add
                  </button>
                </div>
              ))}
            </div>
          )}
        </div>

        {/* Cart & Draft Panel */}
        <div className="flex flex-col justify-between space-y-5 rounded-2xl border border-line bg-surface p-5 lg:sticky lg:top-22 lg:col-span-2 lg:self-start">
          <div className="space-y-4">
            <div className="flex items-center justify-between">
              <div className="flex items-center gap-2">
                <ShoppingCart className="h-4 w-4 text-brand" />
                <h2 className="text-base font-extrabold text-ink">Current order</h2>
              </div>
              <Badge tone={draftOrder ? "amber" : "blue"}>
                {draftOrder ? `Draft ${draftOrder.order_id}` : `${cart.length} line(s)`}
              </Badge>
            </div>

            {cart.length === 0 ? (
              <div className="rounded-xl border border-dashed border-line p-8 text-center text-xs text-muted">
                Select products from the catalog to build a draft sale.
              </div>
            ) : (
              <div className="space-y-2.5">
                {cart.map((line) => (
                  <div
                    key={line.product.id}
                    className="flex items-center justify-between gap-2 rounded-xl border border-line bg-canvas p-3"
                  >
                    <div className="min-w-0 flex-1">
                      <div className="truncate text-xs font-medium text-ink">
                        {line.product.name}
                      </div>
                      <div className="font-mono text-[11px] text-muted">
                        {formatBdtFromCents(line.product.price_cents)} × {line.quantity}
                      </div>
                    </div>
                    <input
                      type="number"
                      aria-label={`Quantity for ${line.product.name}`}
                      min={1}
                      max={line.product.quantity}
                      disabled={Boolean(draftOrder)}
                      value={line.quantity}
                      onChange={(e) => updateQty(line.product.id, Number(e.target.value) || 1)}
                      className="w-16 rounded-lg border border-line bg-surface px-2 py-1 text-center font-mono text-xs text-ink outline-none"
                    />
                    <button
                      type="button"
                      aria-label={`Remove ${line.product.name} from order`}
                      disabled={Boolean(draftOrder)}
                      onClick={() => removeFromCart(line.product.id)}
                      className="rounded-lg p-1.5 text-muted hover:text-rose-700 disabled:opacity-40"
                    >
                      <Trash2 className="h-3.5 w-3.5" />
                    </button>
                  </div>
                ))}
              </div>
            )}
          </div>

          <div className="space-y-3 border-t border-line pt-4">
            <div className="flex items-center justify-between text-sm">
              <span className="text-muted">Order Total</span>
              <span className="font-mono text-lg font-bold text-brand">
                {formatBdtFromCents(draftOrder ? draftOrder.total_cents : cartTotalCents)}
              </span>
            </div>

            {!draftOrder ? (
              <button
                type="button"
                disabled={busy || cart.length === 0}
                onClick={handleCreateDraft}
                className="flex w-full items-center justify-center gap-2 rounded-xl bg-accent px-4 py-2.5 text-xs font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
              >
                <Receipt className="h-4 w-4" />
                {busy ? "Creating Draft..." : "Create Draft Order"}
              </button>
            ) : (
              <div className="grid grid-cols-2 gap-2.5">
                <button
                  type="button"
                  disabled={busy}
                  onClick={handleCancelDraft}
                  className="flex items-center justify-center gap-1.5 rounded-xl border border-rose-500/40 bg-rose-500/10 px-3 py-2.5 text-xs font-semibold text-rose-700 transition hover:bg-rose-500/20 disabled:opacity-50"
                >
                  <XCircle className="h-4 w-4" />
                  Cancel Draft
                </button>
                <button
                  type="button"
                  disabled={busy}
                  onClick={handleCompleteDraft}
                  className="flex items-center justify-center gap-1.5 rounded-xl bg-brand px-3 py-2.5 text-xs font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
                >
                  <CheckCircle2 className="h-4 w-4" />
                  Complete Sale
                </button>
              </div>
            )}
          </div>
        </div>
      </div>
    </div>
  );
}

import { RefreshButton } from "../../components/RefreshButton";
import { useCallback, useEffect, useMemo, useState } from "react";
import { Link } from "react-router-dom";
import { Search, PlusSquare, Edit3, Trash2, ArrowDownUp } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { useRealtimeSync } from "../../hooks/useRealtimeSync";
import { canDeleteProduct, canWriteProducts } from "../../utils/permissions";
import { formatBdtFromCents } from "../../utils/format";
import type { Product } from "../../types/stockroom";
import { Badge } from "../../components/Badge";
import { Modal } from "../../components/Modal";
import { SkeletonTable } from "../../components/SkeletonTable";
import { EmptyState } from "../../components/EmptyState";
import { ErrorState } from "../../components/ErrorState";

export function ProductsPage() {
  const { user } = useAuth();
  const canEdit = canWriteProducts(user);
  const canDelete = canDeleteProduct(user);
  const { pushToast } = useToast();
  const [products, setProducts] = useState<Product[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);

  const [search, setSearch] = useState("");
  const [category, setCategory] = useState("");
  const [lowOnly, setLowOnly] = useState(false);
  const [sortBy, setSortBy] = useState("id");
  const [deleteTarget, setDeleteTarget] = useState<Product | null>(null);
  const [deleting, setDeleting] = useState(false);

  const loadProducts = useCallback(async () => {
    setError(null);
    const params = new URLSearchParams();
    if (search.trim()) params.set("search", search.trim());
    if (category) params.set("category", category);
    if (lowOnly) params.set("low_stock", "true");
    if (sortBy) params.set("sort", sortBy);

    const qs = params.toString();
    const res = await apiClient.get<Product[]>(`/api/products${qs ? `?${qs}` : ""}`);
    if (res.ok) {
      setProducts(res.data ?? []);
    } else {
      setError(res.message);
    }
    setLoading(false);
  }, [search, category, lowOnly, sortBy]);

  useEffect(() => {
    void loadProducts();
  }, [loadProducts]);

  useRealtimeSync(loadProducts, true);

  const categories = useMemo(
    () => Array.from(new Set([...products.map((product) => product.category), category].filter(Boolean))).sort(),
    [products, category]
  );
  const hasFilters = Boolean(search || category || lowOnly || sortBy !== "id");

  function clearFilters() {
    setSearch("");
    setCategory("");
    setLowOnly(false);
    setSortBy("id");
  }

  const handleDelete = async () => {
    if (!deleteTarget) return;
    setDeleting(true);
    const res = await apiClient.del(`/api/products/${encodeURIComponent(deleteTarget.id)}`);
    setDeleting(false);
    if (res.ok) {
      pushToast("success", `Deleted ${deleteTarget.id} (${deleteTarget.name}).`);
      setDeleteTarget(null);
      void loadProducts();
    } else {
      pushToast("error", res.message);
    }
  };

  return (
    <div className="space-y-6">
      <div className="flex flex-wrap items-center justify-between gap-4">
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-ink">Product catalog</h1>
          <p className="mt-1 text-sm text-muted">
            Find products, update details, and spot items that need replenishing.
          </p>
        </div>
        <div className="flex items-center gap-2.5">
          <RefreshButton onRefresh={loadProducts} />
          {canEdit && (<Link
            to="/products/add"
            className="inline-flex items-center gap-2 rounded-xl bg-brand px-4 py-2 text-xs font-semibold text-white transition hover:brightness-110"
          >
            <PlusSquare className="h-3.5 w-3.5" />
            Add Product
          </Link>)}
        </div>
      </div>

      {/* Filters Bar */}
      <div className="grid gap-3 rounded-2xl border border-line bg-surface p-4 sm:grid-cols-2 lg:grid-cols-4">
        <div className="relative">
          <Search className="pointer-events-none absolute left-3 top-3 h-4 w-4 text-muted" />
          <input
            aria-label="Search the catalog"
            value={search}
            onChange={(e) => setSearch(e.target.value)}
            placeholder="Search ID, name, category..."
            className="w-full rounded-xl border border-line bg-canvas py-2 pl-9 pr-3 text-sm text-ink outline-none focus:border-brand"
          />
        </div>

        <select
          aria-label="Filter by category"
          value={category}
          onChange={(e) => setCategory(e.target.value)}
          className="rounded-xl border border-line bg-canvas px-3 py-2 text-sm text-ink outline-none focus:border-brand"
        >
          <option value="">All Categories</option>
          {categories.map((c) => (
            <option key={c} value={c}>
              {c}
            </option>
          ))}
        </select>

        <div className="flex items-center gap-2">
          <ArrowDownUp className="h-4 w-4 shrink-0 text-muted" />
          <select
            aria-label="Sort products"
            value={sortBy}
            onChange={(e) => setSortBy(e.target.value)}
            className="w-full rounded-xl border border-line bg-canvas px-3 py-2 text-sm text-ink outline-none focus:border-brand"
          >
            <option value="id">Sort: Product ID</option>
            <option value="name">Sort: Name (A-Z)</option>
            <option value="category">Sort: Category</option>
            <option value="qty_asc">Sort: Qty (Low → High)</option>
            <option value="qty_desc">Sort: Qty (High → Low)</option>
            <option value="price_asc">Sort: Price (Low → High)</option>
            <option value="price_desc">Sort: Price (High → Low)</option>
          </select>
        </div>

        <label className="flex cursor-pointer items-center justify-between rounded-xl border border-line bg-canvas px-3.5 py-2 text-xs font-medium text-ink">
          <span>Low stock only (&lt; 5)</span>
          <input
            type="checkbox"
            checked={lowOnly}
            onChange={(e) => setLowOnly(e.target.checked)}
            className="h-4 w-4 accent-brand"
          />
        </label>
      </div>

      <div className="flex min-h-7 items-center justify-between gap-3 text-sm text-muted">
        <p role="status">{loading || error ? "" : `${products.length} ${products.length === 1 ? "product" : "products"}`}</p>
        {hasFilters && <button type="button" onClick={clearFilters} className="rounded-lg px-2 py-1 text-xs font-semibold text-brand hover:bg-brand/10">Clear filters</button>}
      </div>

      {loading ? (
        <SkeletonTable rows={6} cols={6} />
      ) : error ? (
        <ErrorState message={error} onRetry={loadProducts} />
      ) : products.length === 0 ? (
        <EmptyState
          title={hasFilters ? "No matching products" : "Your catalog is empty"}
          description={hasFilters ? "Clear the filters to see more products." : "Add your first product to start tracking inventory."}
          action={canEdit && (
            <Link
              to="/products/add"
              className="inline-flex items-center gap-2 rounded-xl bg-brand px-4 py-2 text-xs font-semibold text-white"
            >
              Add Product
            </Link>
          )}
        />
      ) : (
        <div className="overflow-hidden rounded-2xl border border-line bg-surface">
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-line bg-surface text-muted">
                <tr>
                  <th className="px-5 py-3.5 font-medium">Product ID</th>
                  <th className="px-5 py-3.5 font-medium">Name</th>
                  <th className="px-5 py-3.5 font-medium">Category</th>
                  <th className="px-5 py-3.5 font-medium">Unit Price</th>
                  <th className="px-5 py-3.5 font-medium">Stock</th>
                  <th className="px-5 py-3.5 font-medium">Status</th>
                  {(canEdit || canDelete) && <th className="px-5 py-3.5 text-right font-medium">Actions</th>}
                </tr>
              </thead>
              <tbody className="divide-y divide-line">
                {products.map((p) => (
                  <tr key={p.id} className="transition hover:bg-canvas/40">
                    <td className="px-5 py-3.5 font-mono font-medium text-accent">{p.id}</td>
                    <td className="px-5 py-3.5 font-medium text-ink">{p.name}</td>
                    <td className="px-5 py-3.5 text-muted">{p.category}</td>
                    <td className="px-5 py-3.5 font-mono text-ink">
                      {formatBdtFromCents(p.price_cents)}
                    </td>
                    <td className="px-5 py-3.5 font-mono font-semibold text-ink">
                      {p.quantity.toLocaleString()}
                    </td>
                    <td className="px-5 py-3.5">
                      <Badge tone={p.low_stock ? "amber" : "emerald"}>
                        {p.quantity === 0 ? "Out of stock" : p.low_stock ? "Low stock" : "In stock"}
                      </Badge>
                    </td>
                    {(canEdit || canDelete) && (<td className="px-5 py-3.5">
                      <div className="flex items-center justify-end gap-2">
                        {canEdit && (<Link
                          to={`/products/${encodeURIComponent(p.id)}/edit`}
                          className="inline-flex items-center gap-1 rounded-lg border border-line bg-canvas px-2.5 py-1.5 text-[11px] font-medium text-ink hover:border-accent/50"
                        >
                          <Edit3 className="h-3 w-3" />
                          Edit
                        </Link>)}
                        {canDelete && (
                          <button
                            type="button"
                            onClick={() => setDeleteTarget(p)}
                            className="inline-flex items-center gap-1 rounded-lg border border-line bg-canvas px-2.5 py-1.5 text-[11px] font-medium text-rose-700 hover:border-rose-500/50"
                          >
                            <Trash2 className="h-3 w-3" />
                            Delete
                          </button>
                        )}
                      </div>
                    </td>)}
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </div>
      )}

      <Modal
        open={Boolean(deleteTarget)}
        title="Delete Product"
        subtitle="Only zero-stock products outside draft orders can be deleted."
        onClose={() => setDeleteTarget(null)}
      >
        {deleteTarget && (
          <div className="space-y-4">
            <p className="text-sm text-muted">
              Confirm soft deletion of{" "}
              <span className="font-semibold text-ink">
                {deleteTarget.id} — {deleteTarget.name}
              </span>
              . Current stock:{" "}
              <span className="font-mono text-ink">{deleteTarget.quantity}</span>.
            </p>
            <div className="flex justify-end gap-2.5">
              <button
                type="button"
                onClick={() => setDeleteTarget(null)}
                className="rounded-xl border border-line px-4 py-2 text-xs font-medium text-muted hover:text-ink"
              >
                Cancel
              </button>
              <button
                type="button"
                disabled={deleting}
                onClick={handleDelete}
                className="rounded-xl bg-rose-500 px-4 py-2 text-xs font-semibold text-white hover:brightness-110 disabled:opacity-50"
              >
                {deleting ? "Deleting..." : "Confirm Delete"}
              </button>
            </div>
          </div>
        )}
      </Modal>
    </div>
  );
}

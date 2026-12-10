import { useCallback, useEffect, useMemo, useState } from "react";
import { Link } from "react-router-dom";
import { Search, PlusSquare, Edit3, Trash2, ArrowDownUp, RefreshCw } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { useRealtimeSync } from "../../hooks/useRealtimeSync";
import { canDeleteProduct } from "../../utils/permissions";
import { formatBdtFromCents } from "../../utils/format";
import type { Product } from "../../types/stockroom";
import { Badge } from "../../components/Badge";
import { Modal } from "../../components/Modal";
import { SkeletonTable } from "../../components/SkeletonTable";
import { EmptyState } from "../../components/EmptyState";
import { ErrorState } from "../../components/ErrorState";

export function ProductsPage() {
  const { user } = useAuth();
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
    () => Array.from(new Set(products.map((p) => p.category))).sort(),
    [products]
  );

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
          <h1 className="text-2xl font-bold tracking-tight text-[#F1F5F9]">Products Catalog</h1>
          <p className="mt-1 text-sm text-[#94A3B8]">
            Manage active SKUs. Filtered and sorted inside the C11/WASM backend.
          </p>
        </div>
        <div className="flex items-center gap-2.5">
          <button
            type="button"
            onClick={loadProducts}
            className="inline-flex items-center gap-2 rounded-xl border border-[#263342] bg-[#151E29] px-3.5 py-2 text-xs font-medium text-[#F1F5F9] hover:border-[#4B91FF]/50"
          >
            <RefreshCw className="h-3.5 w-3.5" />
            Sync
          </button>
          <Link
            to="/products/add"
            className="inline-flex items-center gap-2 rounded-xl bg-[#36C99A] px-4 py-2 text-xs font-semibold text-[#0B0F14] transition hover:brightness-110"
          >
            <PlusSquare className="h-3.5 w-3.5" />
            Add Product
          </Link>
        </div>
      </div>

      {/* Filters Bar */}
      <div className="grid gap-3 rounded-2xl border border-[#263342] bg-[#151E29] p-4 sm:grid-cols-2 lg:grid-cols-4">
        <div className="relative">
          <Search className="pointer-events-none absolute left-3 top-3 h-4 w-4 text-[#94A3B8]" />
          <input
            value={search}
            onChange={(e) => setSearch(e.target.value)}
            placeholder="Search ID, name, category..."
            className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] py-2 pl-9 pr-3 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
          />
        </div>

        <select
          value={category}
          onChange={(e) => setCategory(e.target.value)}
          className="rounded-xl border border-[#263342] bg-[#0B0F14] px-3 py-2 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
        >
          <option value="">All Categories</option>
          {categories.map((c) => (
            <option key={c} value={c}>
              {c}
            </option>
          ))}
        </select>

        <div className="flex items-center gap-2">
          <ArrowDownUp className="h-4 w-4 shrink-0 text-[#94A3B8]" />
          <select
            value={sortBy}
            onChange={(e) => setSortBy(e.target.value)}
            className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3 py-2 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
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

        <label className="flex cursor-pointer items-center justify-between rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2 text-xs font-medium text-[#F1F5F9]">
          <span>Low stock only (&lt; 5)</span>
          <input
            type="checkbox"
            checked={lowOnly}
            onChange={(e) => setLowOnly(e.target.checked)}
            className="h-4 w-4 accent-[#36C99A]"
          />
        </label>
      </div>

      {loading ? (
        <SkeletonTable rows={6} cols={6} />
      ) : error ? (
        <ErrorState message={error} onRetry={loadProducts} />
      ) : products.length === 0 ? (
        <EmptyState
          title="No matching products"
          description="Try clearing your search filters or add a new SKU to the inventory."
          action={
            <Link
              to="/products/add"
              className="inline-flex items-center gap-2 rounded-xl bg-[#36C99A] px-4 py-2 text-xs font-semibold text-[#0B0F14]"
            >
              Add Product
            </Link>
          }
        />
      ) : (
        <div className="overflow-hidden rounded-2xl border border-[#263342] bg-[#151E29]">
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-[#263342] bg-[#101720] text-[#94A3B8]">
                <tr>
                  <th className="px-5 py-3.5 font-medium">Product ID</th>
                  <th className="px-5 py-3.5 font-medium">Name</th>
                  <th className="px-5 py-3.5 font-medium">Category</th>
                  <th className="px-5 py-3.5 font-medium">Unit Price</th>
                  <th className="px-5 py-3.5 font-medium">Stock</th>
                  <th className="px-5 py-3.5 font-medium">Status</th>
                  <th className="px-5 py-3.5 text-right font-medium">Actions</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-[#263342]">
                {products.map((p) => (
                  <tr key={p.id} className="transition hover:bg-[#0B0F14]/40">
                    <td className="px-5 py-3.5 font-mono font-medium text-[#4B91FF]">{p.id}</td>
                    <td className="px-5 py-3.5 font-medium text-[#F1F5F9]">{p.name}</td>
                    <td className="px-5 py-3.5 text-[#94A3B8]">{p.category}</td>
                    <td className="px-5 py-3.5 font-mono text-[#F1F5F9]">
                      {formatBdtFromCents(p.price_cents)}
                    </td>
                    <td className="px-5 py-3.5 font-mono font-semibold text-[#F1F5F9]">
                      {p.quantity.toLocaleString()}
                    </td>
                    <td className="px-5 py-3.5">
                      <Badge tone={p.low_stock ? "amber" : "emerald"}>
                        {p.low_stock ? "Low Stock" : "In Stock"}
                      </Badge>
                    </td>
                    <td className="px-5 py-3.5">
                      <div className="flex items-center justify-end gap-2">
                        <Link
                          to={`/products/${encodeURIComponent(p.id)}/edit`}
                          className="inline-flex items-center gap-1 rounded-lg border border-[#263342] bg-[#0B0F14] px-2.5 py-1.5 text-[11px] font-medium text-[#F1F5F9] hover:border-[#4B91FF]/50"
                        >
                          <Edit3 className="h-3 w-3" />
                          Edit
                        </Link>
                        {canDeleteProduct(user?.role) && (
                          <button
                            type="button"
                            onClick={() => setDeleteTarget(p)}
                            className="inline-flex items-center gap-1 rounded-lg border border-[#263342] bg-[#0B0F14] px-2.5 py-1.5 text-[11px] font-medium text-rose-300 hover:border-rose-500/50"
                          >
                            <Trash2 className="h-3 w-3" />
                            Delete
                          </button>
                        )}
                      </div>
                    </td>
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
            <p className="text-sm text-[#94A3B8]">
              Confirm soft deletion of{" "}
              <span className="font-semibold text-[#F1F5F9]">
                {deleteTarget.id} — {deleteTarget.name}
              </span>
              . Current stock:{" "}
              <span className="font-mono text-[#F1F5F9]">{deleteTarget.quantity}</span>.
            </p>
            <div className="flex justify-end gap-2.5">
              <button
                type="button"
                onClick={() => setDeleteTarget(null)}
                className="rounded-xl border border-[#263342] px-4 py-2 text-xs font-medium text-[#94A3B8] hover:text-[#F1F5F9]"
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

import { RefreshButton } from "../../components/RefreshButton";
import React, { useCallback, useEffect, useState } from "react";
import { Edit3 } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { useRealtimeSync } from "../../hooks/useRealtimeSync";
import { canEditMovementNote } from "../../utils/permissions";
import { formatTimestamp } from "../../utils/format";
import type { StockMovement } from "../../types/stockroom";
import { Badge } from "../../components/Badge";
import { Modal } from "../../components/Modal";
import { SkeletonTable } from "../../components/SkeletonTable";
import { EmptyState } from "../../components/EmptyState";
import { ErrorState } from "../../components/ErrorState";

export function StockHistoryPage() {
  const { user } = useAuth();
  const { pushToast } = useToast();
  const allowNoteEdit = canEditMovementNote(user);

  const [movements, setMovements] = useState<StockMovement[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [typeFilter, setTypeFilter] = useState("");
  const [productFilter, setProductFilter] = useState("");

  const [editTarget, setEditTarget] = useState<StockMovement | null>(null);
  const [noteInput, setNoteInput] = useState("");
  const [saving, setSaving] = useState(false);

  const loadHistory = useCallback(async () => {
    setError(null);
    const params = new URLSearchParams();
    if (typeFilter) params.set("type", typeFilter);
    if (productFilter.trim()) params.set("product_id", productFilter.trim());
    const qs = params.toString();

    const res = await apiClient.get<StockMovement[]>(`/api/stock-history${qs ? `?${qs}` : ""}`);
    if (res.ok) {
      setMovements(res.data ?? []);
    } else {
      setError(res.message);
    }
    setLoading(false);
  }, [typeFilter, productFilter]);

  useEffect(() => {
    void loadHistory();
  }, [loadHistory]);

  useRealtimeSync(loadHistory, true);

  const openEditModal = (m: StockMovement) => {
    setEditTarget(m);
    setNoteInput(m.note);
  };

  const handleSaveNote = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!editTarget) return;
    setSaving(true);
    const res = await apiClient.patch(
      `/api/stock-history/${encodeURIComponent(editTarget.id)}/note`,
      { note: noteInput.trim() }
    );
    setSaving(false);
    if (res.ok) {
      pushToast("success", res.message);
      setEditTarget(null);
      void loadHistory();
    } else {
      pushToast("error", res.message);
    }
  };

  return (
    <div className="space-y-6">
      <div className="flex flex-wrap items-center justify-between gap-4">
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-ink">Stock Movement History</h1>
          <p className="mt-1 text-sm text-muted">
            {user?.role === "staff"
              ? "Showing stock movements recorded by your account."
              : "Complete stock ledger across receipts, adjustments, and sales."}
          </p>
        </div>
        <RefreshButton onRefresh={loadHistory} />
      </div>

      <div className="grid gap-3 rounded-2xl border border-line bg-surface p-4 sm:grid-cols-2">
        <select
          value={typeFilter}
          onChange={(e) => setTypeFilter(e.target.value)}
          className="rounded-xl border border-line bg-canvas px-3.5 py-2 text-sm text-ink outline-none"
        >
          <option value="">All Movement Types</option>
          <option value="receipt">Receipt</option>
          <option value="adjustment">Adjustment</option>
          <option value="sale">Sale</option>
        </select>
        <input
          value={productFilter}
          onChange={(e) => setProductFilter(e.target.value)}
          placeholder="Filter by exact Product ID..."
          className="rounded-xl border border-line bg-canvas px-3.5 py-2 font-mono text-sm text-ink outline-none focus:border-brand"
        />
      </div>

      {loading ? (
        <SkeletonTable rows={6} cols={7} />
      ) : error ? (
        <ErrorState message={error} onRetry={loadHistory} />
      ) : movements.length === 0 ? (
        <EmptyState
          title="No stock movements match"
          description="Stock receipts, adjustments, and completed sales create audit entries here."
        />
      ) : (
        <div className="overflow-hidden rounded-2xl border border-line bg-surface">
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-line bg-surface text-muted">
                <tr>
                  <th className="px-5 py-3.5 font-medium">ID</th>
                  <th className="px-5 py-3.5 font-medium">Product</th>
                  <th className="px-5 py-3.5 font-medium">Type</th>
                  <th className="px-5 py-3.5 font-medium">Delta</th>
                  <th className="px-5 py-3.5 font-medium">After</th>
                  <th className="px-5 py-3.5 font-medium">User / Order</th>
                  <th className="px-5 py-3.5 font-medium">Note</th>
                  <th className="px-5 py-3.5 font-medium">Time</th>
                  {allowNoteEdit && <th className="px-5 py-3.5 text-right font-medium">Edit</th>}
                </tr>
              </thead>
              <tbody className="divide-y divide-line">
                {movements.map((m) => (
                  <tr key={m.id} className="hover:bg-canvas/40">
                    <td className="px-5 py-3.5 font-mono text-muted">{m.id}</td>
                    <td className="px-5 py-3.5 font-mono text-accent">{m.product_id}</td>
                    <td className="px-5 py-3.5">
                      <Badge
                        tone={
                          m.type === "receipt" ? "emerald" : m.type === "sale" ? "blue" : "amber"
                        }
                      >
                        {m.type}
                      </Badge>
                    </td>
                    <td
                      className={`px-5 py-3.5 font-mono font-semibold ${
                        m.delta >= 0 ? "text-brand" : "text-rose-700"
                      }`}
                    >
                      {m.delta >= 0 ? `+${m.delta}` : m.delta}
                    </td>
                    <td className="px-5 py-3.5 font-mono text-ink">{m.after_quantity}</td>
                    <td className="px-5 py-3.5 font-mono text-muted">
                      {m.user_id}
                      {m.order_id ? ` • ${m.order_id}` : ""}
                    </td>
                    <td className="px-5 py-3.5 text-ink">{m.note}</td>
                    <td className="px-5 py-3.5 text-muted">{formatTimestamp(m.created_at)}</td>
                    {allowNoteEdit && (
                      <td className="px-5 py-3.5 text-right">
                        <button
                          type="button"
                          onClick={() => openEditModal(m)}
                          className="inline-flex items-center gap-1 rounded-lg border border-line bg-canvas px-2.5 py-1.5 text-[11px] text-ink hover:border-accent/50"
                        >
                          <Edit3 className="h-3 w-3" />
                          Note
                        </button>
                      </td>
                    )}
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </div>
      )}

      <Modal
        open={Boolean(editTarget)}
        title={editTarget ? `Edit Note (${editTarget.id})` : ""}
        subtitle="Update movement note (1-200 characters)."
        onClose={() => setEditTarget(null)}
      >
        <form onSubmit={handleSaveNote} className="space-y-4">
          <input
            required
            maxLength={200}
            value={noteInput}
            onChange={(e) => setNoteInput(e.target.value)}
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
          />
          <div className="flex justify-end gap-2.5">
            <button
              type="button"
              onClick={() => setEditTarget(null)}
              className="rounded-xl border border-line px-4 py-2 text-xs font-medium text-muted"
            >
              Cancel
            </button>
            <button
              type="submit"
              disabled={saving}
              className="rounded-xl bg-brand px-4 py-2 text-xs font-semibold text-white disabled:opacity-50"
            >
              {saving ? "Saving..." : "Update Note"}
            </button>
          </div>
        </form>
      </Modal>
    </div>
  );
}

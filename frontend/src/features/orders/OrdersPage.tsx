import { RefreshButton } from "../../components/RefreshButton";
import { useCallback, useEffect, useState } from "react";
import { CheckCircle2, Eye, XCircle } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { useRealtimeSync } from "../../hooks/useRealtimeSync";
import { canRecordSales } from "../../utils/permissions";
import { formatBdtFromCents, formatTimestamp } from "../../utils/format";
import type { Order } from "../../types/stockroom";
import { Badge } from "../../components/Badge";
import { Modal } from "../../components/Modal";
import { SkeletonTable } from "../../components/SkeletonTable";
import { EmptyState } from "../../components/EmptyState";
import { ErrorState } from "../../components/ErrorState";

export function OrdersPage() {
  const { user } = useAuth();
  const { pushToast } = useToast();
  const canProcessDrafts = canRecordSales(user);

  const [orders, setOrders] = useState<Order[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [statusFilter, setStatusFilter] = useState("");
  const [selectedOrder, setSelectedOrder] = useState<Order | null>(null);
  const [busyId, setBusyId] = useState<string | null>(null);

  const loadOrders = useCallback(async () => {
    setError(null);
    const res = await apiClient.get<Order[]>("/api/orders");
    if (res.ok) {
      setOrders(res.data ?? []);
    } else {
      setError(res.message);
    }
    setLoading(false);
  }, []);

  useEffect(() => {
    void loadOrders();
  }, [loadOrders]);

  useRealtimeSync(loadOrders, true);

  const handleAction = async (orderId: string, action: "complete" | "cancel") => {
    setBusyId(orderId);
    const res = await apiClient.post(`/api/sales/${encodeURIComponent(orderId)}/${action}`);
    setBusyId(null);
    if (res.ok) {
      pushToast("success", res.message);
      setSelectedOrder(null);
      void loadOrders();
    } else {
      pushToast("error", res.message);
    }
  };

  const visibleOrders = statusFilter
    ? orders.filter((o) => o.status === statusFilter)
    : orders;

  return (
    <div className="space-y-6">
      <div className="flex flex-wrap items-center justify-between gap-4">
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-ink">Orders</h1>
          <p className="mt-1 text-sm text-muted">
            {user?.role === "staff"
              ? "Showing orders created by your account."
              : "Full organization order ledger with line-item details."}
          </p>
        </div>
        <div className="flex items-center gap-2.5">
          <select
            value={statusFilter}
            onChange={(e) => setStatusFilter(e.target.value)}
            className="rounded-xl border border-line bg-surface px-3 py-2 text-xs text-ink outline-none"
          >
            <option value="">All Statuses</option>
            <option value="draft">Draft</option>
            <option value="completed">Completed</option>
            <option value="cancelled">Cancelled</option>
          </select>
          <RefreshButton onRefresh={loadOrders} />
        </div>
      </div>

      {loading ? (
        <SkeletonTable rows={5} cols={6} />
      ) : error ? (
        <ErrorState message={error} onRetry={loadOrders} />
      ) : visibleOrders.length === 0 ? (
        <EmptyState
          title="No orders found"
          description="Sales orders created from the POS or terminal will appear here."
        />
      ) : (
        <div className="overflow-hidden rounded-2xl border border-line bg-surface">
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-line bg-surface text-muted">
                <tr>
                  <th className="px-5 py-3.5 font-medium">Order ID</th>
                  <th className="px-5 py-3.5 font-medium">Status</th>
                  <th className="px-5 py-3.5 font-medium">User</th>
                  <th className="px-5 py-3.5 font-medium">Items</th>
                  <th className="px-5 py-3.5 font-medium">Total</th>
                  <th className="px-5 py-3.5 font-medium">Created</th>
                  <th className="px-5 py-3.5 text-right font-medium">Actions</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-line">
                {visibleOrders.map((o) => (
                  <tr key={o.id} className="hover:bg-canvas/40">
                    <td className="px-5 py-3.5 font-mono font-semibold text-accent">{o.id}</td>
                    <td className="px-5 py-3.5">
                      <Badge
                        tone={
                          o.status === "completed"
                            ? "emerald"
                            : o.status === "draft"
                            ? "amber"
                            : "rose"
                        }
                      >
                        {o.status}
                      </Badge>
                    </td>
                    <td className="px-5 py-3.5 font-mono text-muted">{o.user_id}</td>
                    <td className="px-5 py-3.5 text-ink">{o.items.length} line(s)</td>
                    <td className="px-5 py-3.5 font-mono font-semibold text-ink">
                      {formatBdtFromCents(o.total_cents)}
                    </td>
                    <td className="px-5 py-3.5 text-muted">{formatTimestamp(o.created_at)}</td>
                    <td className="px-5 py-3.5">
                      <div className="flex items-center justify-end gap-2">
                        <button
                          type="button"
                          onClick={() => setSelectedOrder(o)}
                          className="inline-flex items-center gap-1 rounded-lg border border-line bg-canvas px-2.5 py-1.5 text-[11px] font-medium text-ink hover:border-accent/50"
                        >
                          <Eye className="h-3 w-3" />
                          Details
                        </button>
                        {canProcessDrafts && o.status === "draft" && (
                          <>
                            <button
                              type="button"
                              disabled={busyId === o.id}
                              onClick={() => handleAction(o.id, "complete")}
                              className="inline-flex items-center gap-1 rounded-lg bg-brand/15 px-2.5 py-1.5 text-[11px] font-medium text-brand hover:bg-brand/25"
                            >
                              <CheckCircle2 className="h-3 w-3" />
                              Complete
                            </button>
                            <button
                              type="button"
                              disabled={busyId === o.id}
                              onClick={() => handleAction(o.id, "cancel")}
                              className="inline-flex items-center gap-1 rounded-lg bg-rose-500/15 px-2.5 py-1.5 text-[11px] font-medium text-rose-700 hover:bg-rose-500/25"
                            >
                              <XCircle className="h-3 w-3" />
                              Cancel
                            </button>
                          </>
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
        open={Boolean(selectedOrder)}
        title={selectedOrder ? `Order ${selectedOrder.id}` : ""}
        subtitle={
          selectedOrder
            ? `Status: ${selectedOrder.status.toUpperCase()} • Created ${formatTimestamp(
                selectedOrder.created_at
              )}`
            : ""
        }
        onClose={() => setSelectedOrder(null)}
      >
        {selectedOrder && (
          <div className="space-y-4">
            <div className="divide-y divide-line rounded-xl border border-line bg-canvas">
              {selectedOrder.items.map((it) => (
                <div key={it.product_id} className="flex items-center justify-between px-4 py-3 text-xs">
                  <div>
                    <div className="font-medium text-ink">{it.product_name}</div>
                    <div className="font-mono text-[11px] text-muted">
                      {it.product_id} • {formatBdtFromCents(it.price_cents)} × {it.quantity}
                    </div>
                  </div>
                  <div className="font-mono font-semibold text-ink">
                    {formatBdtFromCents(it.price_cents * it.quantity)}
                  </div>
                </div>
              ))}
            </div>
            <div className="flex items-center justify-between border-t border-line pt-3 text-sm">
              <span className="text-muted">Order Total</span>
              <span className="font-mono font-bold text-brand">
                {formatBdtFromCents(selectedOrder.total_cents)}
              </span>
            </div>
          </div>
        )}
      </Modal>
    </div>
  );
}

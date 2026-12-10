import { useCallback, useEffect, useState } from "react";
import { CheckCircle2, Eye, RefreshCw, XCircle } from "lucide-react";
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
  const canProcessDrafts = canRecordSales(user?.role);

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
          <h1 className="text-2xl font-bold tracking-tight text-[#F1F5F9]">Orders</h1>
          <p className="mt-1 text-sm text-[#94A3B8]">
            {user?.role === "staff"
              ? "Showing orders created by your account."
              : "Full organization order ledger with line-item details."}
          </p>
        </div>
        <div className="flex items-center gap-2.5">
          <select
            value={statusFilter}
            onChange={(e) => setStatusFilter(e.target.value)}
            className="rounded-xl border border-[#263342] bg-[#151E29] px-3 py-2 text-xs text-[#F1F5F9] outline-none"
          >
            <option value="">All Statuses</option>
            <option value="draft">Draft</option>
            <option value="completed">Completed</option>
            <option value="cancelled">Cancelled</option>
          </select>
          <button
            type="button"
            onClick={loadOrders}
            className="inline-flex items-center gap-2 rounded-xl border border-[#263342] bg-[#151E29] px-3.5 py-2 text-xs font-medium text-[#F1F5F9]"
          >
            <RefreshCw className="h-3.5 w-3.5" />
            Refresh
          </button>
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
        <div className="overflow-hidden rounded-2xl border border-[#263342] bg-[#151E29]">
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-[#263342] bg-[#101720] text-[#94A3B8]">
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
              <tbody className="divide-y divide-[#263342]">
                {visibleOrders.map((o) => (
                  <tr key={o.id} className="hover:bg-[#0B0F14]/40">
                    <td className="px-5 py-3.5 font-mono font-semibold text-[#4B91FF]">{o.id}</td>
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
                    <td className="px-5 py-3.5 font-mono text-[#94A3B8]">{o.user_id}</td>
                    <td className="px-5 py-3.5 text-[#F1F5F9]">{o.items.length} line(s)</td>
                    <td className="px-5 py-3.5 font-mono font-semibold text-[#F1F5F9]">
                      {formatBdtFromCents(o.total_cents)}
                    </td>
                    <td className="px-5 py-3.5 text-[#94A3B8]">{formatTimestamp(o.created_at)}</td>
                    <td className="px-5 py-3.5">
                      <div className="flex items-center justify-end gap-2">
                        <button
                          type="button"
                          onClick={() => setSelectedOrder(o)}
                          className="inline-flex items-center gap-1 rounded-lg border border-[#263342] bg-[#0B0F14] px-2.5 py-1.5 text-[11px] font-medium text-[#F1F5F9] hover:border-[#4B91FF]/50"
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
                              className="inline-flex items-center gap-1 rounded-lg bg-[#36C99A]/15 px-2.5 py-1.5 text-[11px] font-medium text-[#36C99A] hover:bg-[#36C99A]/25"
                            >
                              <CheckCircle2 className="h-3 w-3" />
                              Complete
                            </button>
                            <button
                              type="button"
                              disabled={busyId === o.id}
                              onClick={() => handleAction(o.id, "cancel")}
                              className="inline-flex items-center gap-1 rounded-lg bg-rose-500/15 px-2.5 py-1.5 text-[11px] font-medium text-rose-300 hover:bg-rose-500/25"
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
            <div className="divide-y divide-[#263342] rounded-xl border border-[#263342] bg-[#0B0F14]">
              {selectedOrder.items.map((it) => (
                <div key={it.product_id} className="flex items-center justify-between px-4 py-3 text-xs">
                  <div>
                    <div className="font-medium text-[#F1F5F9]">{it.product_name}</div>
                    <div className="font-mono text-[11px] text-[#94A3B8]">
                      {it.product_id} • {formatBdtFromCents(it.price_cents)} × {it.quantity}
                    </div>
                  </div>
                  <div className="font-mono font-semibold text-[#F1F5F9]">
                    {formatBdtFromCents(it.price_cents * it.quantity)}
                  </div>
                </div>
              ))}
            </div>
            <div className="flex items-center justify-between border-t border-[#263342] pt-3 text-sm">
              <span className="text-[#94A3B8]">Order Total</span>
              <span className="font-mono font-bold text-[#36C99A]">
                {formatBdtFromCents(selectedOrder.total_cents)}
              </span>
            </div>
          </div>
        )}
      </Modal>
    </div>
  );
}

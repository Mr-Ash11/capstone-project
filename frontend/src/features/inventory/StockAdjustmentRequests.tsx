import { useCallback, useEffect, useState, type FormEvent } from "react";
import { Badge } from "../../components/Badge";
import { ErrorState } from "../../components/ErrorState";
import { Modal } from "../../components/Modal";
import { RefreshButton } from "../../components/RefreshButton";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { apiClient } from "../../services/apiClient";
import type { Product } from "../../types/stockroom";
import { formatTimestamp } from "../../utils/format";
import { canAdjustStock } from "../../utils/permissions";

type RequestStatus = "pending" | "approved" | "rejected";
type Decision = "approve" | "reject";

interface AdjustmentRequest {
  id: number;
  product_id: string;
  requested_by: string;
  reviewed_by: string;
  expected_quantity: number;
  counted_quantity: number;
  note: string;
  status: RequestStatus;
  created_at: number;
}

const requestPath = "/api/inventory/adjustment-requests";

export function StockAdjustmentRequests({ products, onStockChanged }: {
  products: Product[];
  onStockChanged: () => Promise<void>;
}) {
  const { user } = useAuth();
  const { pushToast } = useToast();
  const canReview = canAdjustStock(user);
  const [requests, setRequests] = useState<AdjustmentRequest[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState("");
  const [requestOpen, setRequestOpen] = useState(false);
  const [review, setReview] = useState<{ request: AdjustmentRequest; decision: Decision } | null>(null);
  const [busy, setBusy] = useState(false);

  const load = useCallback(async () => {
    try {
      const response = await apiClient.get<AdjustmentRequest[]>(requestPath);
      if (response.ok) setRequests(response.data ?? []);
      setError(response.ok ? "" : response.message);
    } catch {
      setError("Could not load adjustment requests.");
    } finally {
      setLoading(false);
    }
  }, []);

  useEffect(() => { void load(); }, [load]);

  async function submitRequest(event: FormEvent<HTMLFormElement>) {
    event.preventDefault();
    const fields = new FormData(event.currentTarget);
    setBusy(true);
    try {
      const response = await apiClient.post(requestPath, {
        product_id: String(fields.get("product_id") ?? ""),
        quantity: String(fields.get("quantity") ?? ""),
        note: String(fields.get("note") ?? "").trim(),
      });
      pushToast(response.ok ? "success" : "error", response.message);
      if (response.ok) {
        setRequestOpen(false);
        await load();
      }
    } catch {
      pushToast("error", "Could not submit the adjustment request.");
    } finally {
      setBusy(false);
    }
  }

  async function submitReview() {
    if (!review || busy) return;
    setBusy(true);
    try {
      const response = await apiClient.post(requestPath + "/review", {
        request_id: String(review.request.id),
        decision: review.decision,
      });
      pushToast(response.ok ? "success" : "error", response.message);
      if (response.ok) {
        setReview(null);
        await load();
        if (review.decision === "approve") await onStockChanged();
      }
    } catch {
      pushToast("error", "Could not review the adjustment request.");
    } finally {
      setBusy(false);
    }
  }

  return (
    <section className="data-register" aria-labelledby="adjustment-requests-heading">
      <div className="register-header flex-wrap items-center">
        <h2 id="adjustment-requests-heading">{canReview ? "Stock adjustment requests" : "My stock adjustment requests"}</h2>
        <div className="flex flex-wrap gap-2">
          <RefreshButton onRefresh={load} />
          <button type="button" className="action-button action-primary text-sm" disabled={!products.length} onClick={() => setRequestOpen(true)}>Request adjustment</button>
        </div>
      </div>
      {loading ? <p className="register-empty" role="status">Loading requests…</p> : error ? (
        <div className="p-4"><ErrorState message={error} onRetry={load} /></div>
      ) : requests.length === 0 ? <p className="register-empty">No adjustment requests yet.</p> : (
        <div className="overflow-x-auto">
          <table className="w-full text-left">
            <thead>
              <tr>
                {["Product", "System count", "Counted", "Requested by", "Reason", "Status", ...(canReview ? ["Review"] : [])].map((label) => (
                  <th key={label} scope="col" className="px-4 py-2">{label}</th>
                ))}
              </tr>
            </thead>
            <tbody className="divide-y divide-line">
              {requests.map((request) => (
                <tr key={request.id}>
                  <td className="px-4 py-3 font-medium">{request.product_id}<p className="text-xs text-muted">{formatTimestamp(request.created_at)}</p></td>
                  <td className="px-4 py-3">{request.expected_quantity.toLocaleString()}</td>
                  <td className="px-4 py-3">{request.counted_quantity.toLocaleString()}</td>
                  <td className="px-4 py-3">{request.requested_by}</td>
                  <td className="px-4 py-3">{request.note}</td>
                  <td className="px-4 py-3"><Badge tone={request.status === "pending" ? "amber" : request.status === "approved" ? "emerald" : "slate"}>{request.status}</Badge></td>
                  {canReview && <td className="px-4 py-3">
                    {request.status === "pending" && request.requested_by !== user?.id && (
                      <div className="flex gap-2">
                        <button type="button" className="action-button text-xs" onClick={() => setReview({ request, decision: "approve" })}>Approve</button>
                        <button type="button" className="action-button text-xs" onClick={() => setReview({ request, decision: "reject" })}>Reject</button>
                      </div>
                    )}
                  </td>}
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}

      <Modal open={requestOpen} title="Request a stock adjustment" onClose={() => { if (!busy) setRequestOpen(false); }}>
        <form onSubmit={submitRequest} className="space-y-4">
          <label className="block text-sm">Product
            <select name="product_id" required className="mt-1 w-full rounded-lg border border-line bg-canvas px-3">
              {products.map((product) => <option value={product.id} key={product.id}>{product.name} ({product.quantity} on hand)</option>)}
            </select>
          </label>
          <label className="block text-sm">Counted quantity
            <input required name="quantity" type="number" min="0" max="1000000000" className="mt-1 w-full rounded-lg border border-line bg-canvas px-3" />
          </label>
          <label className="block text-sm">Reason
            <textarea required name="note" maxLength={200} className="mt-1 w-full rounded-lg border border-line bg-canvas p-3" />
          </label>
          <button disabled={busy} type="submit" className="action-button action-primary text-sm">Submit request</button>
        </form>
      </Modal>

      <Modal open={review !== null} title={review?.decision === "approve" ? "Approve adjustment" : "Reject adjustment"} onClose={() => { if (!busy) setReview(null); }}>
        {review && (
          <div className="space-y-4">
            <p className="text-sm">
              {review.decision === "approve"
                ? `Set ${review.request.product_id} to ${review.request.counted_quantity.toLocaleString()} units if its stock has not changed since the request.`
                : `Reject the adjustment request for ${review.request.product_id} and keep the current stock count.`}
            </p>
            <button disabled={busy} type="button" className="action-button action-primary text-sm" onClick={submitReview}>Confirm {review.decision === "approve" ? "approval" : "rejection"}</button>
          </div>
        )}
      </Modal>
    </section>
  );
}

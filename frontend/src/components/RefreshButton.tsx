import { useState } from "react";
import { RefreshCw } from "lucide-react";

export function RefreshButton({ onRefresh }: { onRefresh: () => Promise<void> }) {
  const [refreshing, setRefreshing] = useState(false);

  async function refresh() {
    if (refreshing) return;
    setRefreshing(true);
    try {
      await onRefresh();
    } finally {
      setRefreshing(false);
    }
  }

  return (
    <button
      type="button"
      className="action-button refresh-button"
      onClick={refresh}
      aria-disabled={refreshing}
      aria-busy={refreshing}
    >
      <RefreshCw className="refresh-icon" size={14} aria-hidden="true" />
      <span className="refresh-label">
        <span aria-hidden="true" className="invisible">Refreshing…</span>
        <span>{refreshing ? "Refreshing…" : "Refresh"}</span>
      </span>
    </button>
  );
}

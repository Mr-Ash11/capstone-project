import { useEffect, useState } from "react";
import { Terminal, Trash2, X, CheckCircle2, XCircle } from "lucide-react";
import { clearTraceHistory, getRecentTraces, subscribeTraces } from "../services/apiClient";
import type { ExecutionTrace } from "../types/stockroom";
import { formatTimestamp } from "../utils/format";

export function DevTraceDrawer({
  open,
  onClose,
}: {
  open: boolean;
  onClose: () => void;
}) {
  const [traces, setTraces] = useState<ExecutionTrace[]>(() => getRecentTraces());

  useEffect(() => {
    setTraces(getRecentTraces());
    return subscribeTraces((latest) => {
      setTraces((prev) => [latest, ...prev].slice(0, 25));
    });
  }, []);

  if (!open) return null;

  return (
    <div className="fixed inset-y-0 right-0 z-50 flex w-full max-w-lg flex-col border-l border-line bg-surface shadow-2xl">
      <div className="flex items-center justify-between border-b border-line px-5 py-4">
        <div className="flex items-center gap-2.5">
          <div className="rounded-lg bg-brand/15 p-2 text-brand">
            <Terminal className="h-4 w-4" />
          </div>
          <div>
            <h3 className="text-sm font-semibold text-ink">C/WASM Execution Trace Inspector</h3>
            <p className="text-[11px] text-muted">
              Development-only real trace emitted by backend/core C modules
            </p>
          </div>
        </div>
        <div className="flex items-center gap-1.5">
          <button
            type="button"
            onClick={() => {
              clearTraceHistory();
              setTraces([]);
            }}
            className="rounded-lg p-1.5 text-muted hover:bg-line hover:text-ink"
            title="Clear traces"
          >
            <Trash2 className="h-4 w-4" />
          </button>
          <button
            type="button"
            onClick={onClose}
            className="rounded-lg p-1.5 text-muted hover:bg-line hover:text-ink"
            title="Close inspector"
          >
            <X className="h-4 w-4" />
          </button>
        </div>
      </div>

      <div className="flex-1 space-y-3 overflow-y-auto p-4 font-mono text-xs">
        {traces.length === 0 ? (
          <div className="rounded-xl border border-dashed border-line p-6 text-center font-sans text-xs text-muted">
            Perform any operation (e.g. Add Product, Receive Stock, Record Sale) to inspect the live
            C module, function, validations, repository call, and SQL tables affected.
          </div>
        ) : (
          traces.map((t) => (
            <div
              key={t.request_id}
              className="rounded-xl border border-line bg-surface p-3.5 space-y-2"
            >
              <div className="flex items-center justify-between">
                <span className="font-semibold text-accent">{t.endpoint}</span>
                <span
                  className={`rounded px-1.5 py-0.5 text-[10px] font-semibold ${
                    t.result === "SUCCESS"
                      ? "bg-brand/15 text-brand"
                      : "bg-rose-500/15 text-rose-700"
                  }`}
                >
                  {t.result}
                </span>
              </div>
              <div className="text-[11px] text-muted">
                ID: {t.request_id} • {formatTimestamp(t.timestamp)}
              </div>
              <div className="space-y-1 border-t border-line pt-2 text-[11px]">
                <div>
                  <span className="text-muted">Module:</span>{" "}
                  <span className="text-ink">backend/core/{t.module}</span>
                </div>
                <div>
                  <span className="text-muted">Function:</span>{" "}
                  <span className="text-brand">{t.function}</span>
                </div>
                <div>
                  <span className="text-muted">Repository:</span>{" "}
                  <span className="text-ink">{t.repository}</span>
                </div>
                <div>
                  <span className="text-muted">SQL Tables:</span>{" "}
                  <span className="text-ink">{t.tables}</span>
                </div>
                <div>
                  <span className="text-muted">DB Effect:</span>{" "}
                  <span className="text-ink">{t.db_effect}</span>
                </div>
              </div>
              {t.validations.length > 0 && (
                <div className="flex flex-wrap gap-1.5 border-t border-line pt-2">
                  {t.validations.map((v, idx) => (
                    <span
                      key={idx}
                      className={`inline-flex items-center gap-1 rounded px-1.5 py-0.5 text-[10px] ${
                        v.status === "PASSED"
                          ? "bg-brand/10 text-brand"
                          : "bg-rose-500/10 text-rose-700"
                      }`}
                    >
                      {v.status === "PASSED" ? (
                        <CheckCircle2 className="h-3 w-3" />
                      ) : (
                        <XCircle className="h-3 w-3" />
                      )}
                      {v.field}: {v.status}
                    </span>
                  ))}
                </div>
              )}
            </div>
          ))
        )}
      </div>
    </div>
  );
}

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
    <div className="fixed inset-y-0 right-0 z-50 flex w-full max-w-lg flex-col border-l border-[#263342] bg-[#101720] shadow-2xl">
      <div className="flex items-center justify-between border-b border-[#263342] px-5 py-4">
        <div className="flex items-center gap-2.5">
          <div className="rounded-lg bg-[#36C99A]/15 p-2 text-[#36C99A]">
            <Terminal className="h-4 w-4" />
          </div>
          <div>
            <h3 className="text-sm font-semibold text-[#F1F5F9]">C/WASM Execution Trace Inspector</h3>
            <p className="text-[11px] text-[#94A3B8]">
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
            className="rounded-lg p-1.5 text-[#94A3B8] hover:bg-[#263342] hover:text-[#F1F5F9]"
            title="Clear traces"
          >
            <Trash2 className="h-4 w-4" />
          </button>
          <button
            type="button"
            onClick={onClose}
            className="rounded-lg p-1.5 text-[#94A3B8] hover:bg-[#263342] hover:text-[#F1F5F9]"
            title="Close inspector"
          >
            <X className="h-4 w-4" />
          </button>
        </div>
      </div>

      <div className="flex-1 space-y-3 overflow-y-auto p-4 font-mono text-xs">
        {traces.length === 0 ? (
          <div className="rounded-xl border border-dashed border-[#263342] p-6 text-center font-sans text-xs text-[#94A3B8]">
            Perform any operation (e.g. Add Product, Receive Stock, Record Sale) to inspect the live
            C module, function, validations, repository call, and SQL tables affected.
          </div>
        ) : (
          traces.map((t) => (
            <div
              key={t.request_id}
              className="rounded-xl border border-[#263342] bg-[#151E29] p-3.5 space-y-2"
            >
              <div className="flex items-center justify-between">
                <span className="font-semibold text-[#4B91FF]">{t.endpoint}</span>
                <span
                  className={`rounded px-1.5 py-0.5 text-[10px] font-semibold ${
                    t.result === "SUCCESS"
                      ? "bg-[#36C99A]/15 text-[#36C99A]"
                      : "bg-rose-500/15 text-rose-400"
                  }`}
                >
                  {t.result}
                </span>
              </div>
              <div className="text-[11px] text-[#94A3B8]">
                ID: {t.request_id} • {formatTimestamp(t.timestamp)}
              </div>
              <div className="space-y-1 border-t border-[#263342] pt-2 text-[11px]">
                <div>
                  <span className="text-[#94A3B8]">Module:</span>{" "}
                  <span className="text-[#F1F5F9]">backend/core/{t.module}</span>
                </div>
                <div>
                  <span className="text-[#94A3B8]">Function:</span>{" "}
                  <span className="text-[#36C99A]">{t.function}</span>
                </div>
                <div>
                  <span className="text-[#94A3B8]">Repository:</span>{" "}
                  <span className="text-[#F1F5F9]">{t.repository}</span>
                </div>
                <div>
                  <span className="text-[#94A3B8]">SQL Tables:</span>{" "}
                  <span className="text-[#F1F5F9]">{t.tables}</span>
                </div>
                <div>
                  <span className="text-[#94A3B8]">DB Effect:</span>{" "}
                  <span className="text-[#F1F5F9]">{t.db_effect}</span>
                </div>
              </div>
              {t.validations.length > 0 && (
                <div className="flex flex-wrap gap-1.5 border-t border-[#263342] pt-2">
                  {t.validations.map((v, idx) => (
                    <span
                      key={idx}
                      className={`inline-flex items-center gap-1 rounded px-1.5 py-0.5 text-[10px] ${
                        v.status === "PASSED"
                          ? "bg-[#36C99A]/10 text-[#36C99A]"
                          : "bg-rose-500/10 text-rose-400"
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

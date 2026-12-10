import { CheckCircle2, AlertCircle, Info, X } from "lucide-react";
import { useToast } from "../hooks/useToast";

export function ToastContainer() {
  const { toasts, dismissToast } = useToast();
  if (toasts.length === 0) return null;

  return (
    <div className="fixed inset-x-4 bottom-5 z-50 flex max-w-sm flex-col gap-2.5 sm:left-auto sm:right-5 sm:w-full">
      {toasts.map((t) => {
        const isOk = t.kind === "success";
        const isErr = t.kind === "error";
        const Icon = isOk ? CheckCircle2 : isErr ? AlertCircle : Info;
        const border = isOk
          ? "border-brand/40 bg-surface"
          : isErr
          ? "border-rose-500/40 bg-surface"
          : "border-accent/40 bg-surface";
        const iconColor = isOk ? "text-brand" : isErr ? "text-rose-700" : "text-accent";

        return (
          <div
            key={t.id}
            className={`toast-enter flex items-start gap-3 rounded-xl border px-4 py-3 shadow-xl ${border}`}
          >
            <Icon className={`mt-0.5 h-4 w-4 shrink-0 ${iconColor}`} />
            <p className="flex-1 text-sm text-ink">{t.message}</p>
            <button
              type="button"
              onClick={() => dismissToast(t.id)}
              className="text-muted hover:text-ink"
              aria-label="Dismiss"
            >
              <X className="h-4 w-4" />
            </button>
          </div>
        );
      })}
    </div>
  );
}

import { CheckCircle2, AlertCircle, Info, X } from "lucide-react";
import { useToast } from "../hooks/useToast";

export function ToastContainer() {
  const { toasts, dismissToast } = useToast();
  if (toasts.length === 0) return null;

  return (
    <div className="fixed right-5 bottom-5 z-50 flex w-full max-w-sm flex-col gap-2.5">
      {toasts.map((t) => {
        const isOk = t.kind === "success";
        const isErr = t.kind === "error";
        const Icon = isOk ? CheckCircle2 : isErr ? AlertCircle : Info;
        const border = isOk
          ? "border-[#36C99A]/40 bg-[#151E29]"
          : isErr
          ? "border-rose-500/40 bg-[#151E29]"
          : "border-[#4B91FF]/40 bg-[#151E29]";
        const iconColor = isOk ? "text-[#36C99A]" : isErr ? "text-rose-400" : "text-[#4B91FF]";

        return (
          <div
            key={t.id}
            className={`flex items-start gap-3 rounded-xl border px-4 py-3 shadow-xl transition-all ${border}`}
          >
            <Icon className={`mt-0.5 h-4 w-4 shrink-0 ${iconColor}`} />
            <p className="flex-1 text-sm text-[#F1F5F9]">{t.message}</p>
            <button
              type="button"
              onClick={() => dismissToast(t.id)}
              className="text-[#94A3B8] hover:text-[#F1F5F9]"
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

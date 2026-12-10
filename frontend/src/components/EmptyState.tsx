import React from "react";
import { Inbox } from "lucide-react";

export function EmptyState({
  title,
  description,
  action,
}: {
  title: string;
  description: string;
  action?: React.ReactNode;
}) {
  return (
    <div className="flex flex-col items-center justify-center rounded-2xl border border-dashed border-[#263342] bg-[#151E29]/60 px-6 py-12 text-center">
      <div className="mb-3 rounded-xl bg-[#263342]/60 p-3 text-[#94A3B8]">
        <Inbox className="h-6 w-6" />
      </div>
      <h3 className="text-sm font-semibold text-[#F1F5F9]">{title}</h3>
      <p className="mt-1 max-w-sm text-xs text-[#94A3B8]">{description}</p>
      {action && <div className="mt-4">{action}</div>}
    </div>
  );
}

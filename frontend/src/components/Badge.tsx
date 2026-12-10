import React from "react";

type BadgeTone = "emerald" | "blue" | "amber" | "rose" | "slate";

const TONE_MAP: Record<BadgeTone, string> = {
  emerald: "bg-[#36C99A]/15 text-[#36C99A] border-[#36C99A]/30",
  blue: "bg-[#4B91FF]/15 text-[#4B91FF] border-[#4B91FF]/30",
  amber: "bg-amber-500/15 text-amber-300 border-amber-500/30",
  rose: "bg-rose-500/15 text-rose-300 border-rose-500/30",
  slate: "bg-[#263342]/60 text-[#94A3B8] border-[#263342]",
};

export function Badge({
  tone = "slate",
  children,
}: {
  tone?: BadgeTone;
  children: React.ReactNode;
}) {
  return (
    <span
      className={`inline-flex items-center gap-1 rounded-full border px-2.5 py-0.5 text-xs font-medium tracking-wide ${TONE_MAP[tone]}`}
    >
      {children}
    </span>
  );
}

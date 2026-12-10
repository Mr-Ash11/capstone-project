export function formatBdtFromCents(cents: number): string {
  const neg = cents < 0;
  const abs = Math.abs(Math.trunc(cents));
  const major = Math.floor(abs / 100);
  const minor = abs % 100;
  return `${neg ? "-" : ""}BDT ${major.toLocaleString("en-US")}.${String(minor).padStart(2, "0")}`;
}

export function formatMoneyInputFromCents(cents: number): string {
  const abs = Math.abs(Math.trunc(cents));
  const major = Math.floor(abs / 100);
  const minor = abs % 100;
  return `${major}.${String(minor).padStart(2, "0")}`;
}

export function formatTimestamp(unixSeconds: number): string {
  if (!unixSeconds || unixSeconds <= 0) return "—";
  return new Date(unixSeconds * 1000).toLocaleString(undefined, {
    year: "numeric",
    month: "short",
    day: "2-digit",
    hour: "2-digit",
    minute: "2-digit",
  });
}

export function formatDateInputValue(date: Date): string {
  return date.toISOString().slice(0, 10);
}

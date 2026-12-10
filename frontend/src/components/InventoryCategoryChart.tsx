import { useState } from "react";
import { Link } from "react-router-dom";
import { Bar, BarChart, CartesianGrid, ResponsiveContainer, Tooltip, XAxis, YAxis } from "recharts";
import { formatBdtFromCents } from "../utils/format";

interface CategoryTotal {
  category: string;
  units: number;
  valueCents: number;
}

const compactNumber = new Intl.NumberFormat("en", { notation: "compact", maximumFractionDigits: 1 });

export function InventoryCategoryChart({ categories }: { categories: CategoryTotal[] }) {
  const [metric, setMetric] = useState<"value" | "units">("value");
  const byValue = metric === "value";
  const rows = categories.map((row) => ({
    ...row,
    amount: byValue ? row.valueCents / 100 : row.units,
  })).sort((a, b) => b.amount - a.amount);

  return (
    <section className="data-register" aria-labelledby="category-heading">
      <div className="register-header flex-wrap items-center">
        <div>
          <h2 id="category-heading">Inventory by category</h2>
          <p className="text-xs text-muted">{byValue ? "Stock value in BDT" : "Units on hand"}</p>
        </div>
        <div className="flex flex-wrap items-center gap-3">
          {rows.length > 0 && (
            <div className="chart-switch" role="group" aria-label="Chart measure">
              <button type="button" aria-pressed={byValue} onClick={() => setMetric("value")}>Stock value</button>
              <button type="button" aria-pressed={!byValue} onClick={() => setMetric("units")}>Units</button>
            </div>
          )}
          <Link to="/products" className="text-accent hover:underline">Product catalog</Link>
        </div>
      </div>
      {rows.length === 0 ? <p className="register-empty">Add a product to see inventory by category.</p> : (
        <>
          <div className="overflow-x-auto px-2 py-3">
            <div className="inventory-chart-plot" style={{ minWidth: rows.length * 86 + 60 }}>
              <ResponsiveContainer width="100%" height="100%">
                <BarChart data={rows} margin={{ top: 8, right: 12, bottom: 5, left: 2 }} accessibilityLayer>
                  <CartesianGrid vertical={false} stroke="var(--color-line)" />
                  <XAxis
                    dataKey="category"
                    tickLine={false}
                    tickMargin={11}
                    axisLine={{ stroke: "var(--color-line)" }}
                    tick={{ fill: "var(--color-ink)", fontSize: 13 }}
                    interval={0}
                    tickFormatter={(label: string) => label.length > 12 ? label.slice(0, 11).trimEnd() + "…" : label}
                  />
                  <YAxis
                    width={48}
                    domain={[0, "auto"]}
                    allowDecimals={byValue}
                    tickLine={false}
                    axisLine={false}
                    tick={{ fill: "var(--color-muted)", fontSize: 12 }}
                    tickFormatter={(value: number) => compactNumber.format(value)}
                  />
                  <Tooltip
                    cursor={{ fill: "#eaf0ef" }}
                    formatter={(value) => [
                      byValue ? formatBdtFromCents(Math.round(Number(value) * 100)) : Number(value).toLocaleString(),
                      byValue ? "Stock value" : "Units",
                    ]}
                    contentStyle={{ borderColor: "var(--color-line)", backgroundColor: "var(--color-surface)", borderRadius: 4, fontSize: 14 }}
                  />
                  <Bar dataKey="amount" fill="var(--color-brand)" maxBarSize={56} radius={[3, 3, 0, 0]} isAnimationActive={false} />
                </BarChart>
              </ResponsiveContainer>
            </div>
          </div>
          <details className="border-t border-line px-4 text-sm">
            <summary className="py-2 font-semibold text-accent">View exact values</summary>
            <table className="mb-3 w-full text-left">
              <thead><tr><th className="px-2 py-1.5">Category</th><th className="px-2 py-1.5 text-right">Units</th><th className="px-2 py-1.5 text-right">Stock value</th></tr></thead>
              <tbody className="divide-y divide-line">
                {rows.map((row) => (
                  <tr key={row.category}>
                    <td className="break-words px-2 py-1.5">{row.category}</td>
                    <td className="px-2 py-1.5 text-right">{row.units.toLocaleString()}</td>
                    <td className="whitespace-nowrap px-2 py-1.5 text-right">{formatBdtFromCents(row.valueCents)}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </details>
        </>
      )}
    </section>
  );
}

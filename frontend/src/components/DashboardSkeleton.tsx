export function DashboardSkeleton() {
  return (
    <div className="space-y-4" role="status" aria-label="Loading dashboard">
      <div className="space-y-4" aria-hidden="true">
        <div className="overview-header">
          <div>
            <h1>Operations overview</h1>
            <div className="mt-1 flex h-5 items-center"><span className="dashboard-placeholder h-3 w-28" /></div>
          </div>
          <div className="overview-actions">
            <span className="dashboard-placeholder h-9 w-20" />
            <span className="dashboard-placeholder h-9 w-[72px]" />
          </div>
        </div>

        <div className="stock-summary">
          {["Active products", "Inventory value", "Completed sales", "Below stock threshold"].map((label, index) => (
            <div key={label}>
              <div className="text-[13px] font-semibold text-muted">{label}</div>
              <div className="summary-number flex h-[1.12em] items-center"><span className={`dashboard-placeholder h-[.8em] ${index === 1 || index === 2 ? "w-32" : "w-12"}`} /></div>
              {index !== 1 && <div className="summary-detail flex h-[1.5em] items-center"><span className="dashboard-placeholder h-2.5 w-20" /></div>}
            </div>
          ))}
        </div>

        <div className="data-register">
          <div className="register-header flex-wrap items-center">
            <div>
              <h2>Inventory by category</h2>
              <p className="text-xs text-muted">Stock value in BDT</p>
            </div>
            <div className="flex items-center gap-3">
              <span className="dashboard-placeholder h-9 w-32" />
              <span className="dashboard-placeholder h-3 w-[85px]" />
            </div>
          </div>
          <div className="px-2 py-3">
            <div className="inventory-chart-plot flex flex-col pb-2 pt-2">
              <div className="flex min-h-0 flex-1 gap-2.5">
                <div className="flex w-10 shrink-0 flex-col items-end justify-between py-1">
                  {[0, 1, 2, 3, 4].map((tick) => <span className="dashboard-placeholder h-2 w-5" key={tick} />)}
                </div>
                <div className="relative flex flex-1 items-end justify-around gap-2 border-b border-line pr-3">
                  <div className="absolute inset-0 flex flex-col justify-between">
                    {[0, 1, 2, 3].map((line) => <span className="w-full border-t border-line" key={line} />)}
                    <span />
                  </div>
                  {[68, 46, 81, 56, 31].map((height) => (
                    <span key={height} className="dashboard-placeholder relative w-[12%] max-w-14 rounded-b-none" style={{ height: `${height}%` }} />
                  ))}
                </div>
              </div>
              <div className="ml-[50px] mt-3 flex justify-around pr-3">
                {[0, 1, 2, 3, 4].map((tick) => <span className="dashboard-placeholder h-2 w-[9%]" key={tick} />)}
              </div>
            </div>
          </div>
          <div className="flex h-[38px] items-center border-t border-line px-4"><span className="dashboard-placeholder h-3 w-24" /></div>
        </div>

        <div className="data-register">
          <div className="register-header items-center">
            <div className="flex flex-wrap items-center gap-x-3"><h2>Replenishment</h2><span className="dashboard-placeholder h-3 w-28" /></div>
            <span className="dashboard-placeholder h-3 w-[72px] shrink-0" />
          </div>
        </div>

        <div className="data-register">
          <div className="register-header items-center">
            <h2>Recent stock movements</h2>
            <span className="dashboard-placeholder h-3 w-16" />
          </div>
          <div className="overflow-hidden">
            <div className="min-w-xl">
              {[0, 1, 2, 3].map((row) => (
                <div className={`grid grid-cols-7 gap-4 border-t border-line px-4 py-3 ${row === 0 ? "bg-canvas" : ""}`} key={row}>
                  {[0, 1, 2, 3, 4, 5, 6].map((column) => <span className="dashboard-placeholder h-3 w-full max-w-24" key={column} />)}
                </div>
              ))}
            </div>
          </div>
        </div>
      </div>
    </div>
  );
}

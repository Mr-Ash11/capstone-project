import React, { useState } from "react";
import { NavLink, Outlet, useNavigate } from "react-router-dom";
import {
  LayoutDashboard,
  Package,
  PlusSquare,
  Boxes,
  ShoppingCart,
  ClipboardList,
  History,
  BarChart3,
  Users,
  Settings,
  UserCircle,
  LogOut,
  Terminal,
  Menu,
  X,
  Radio,
} from "lucide-react";
import { useAuth } from "../hooks/useAuth";
import {
  canManageAccounts,
  canRecordSales,
  canViewReports,
} from "../utils/permissions";
import { Badge } from "../components/Badge";
import { DevTraceDrawer } from "../components/DevTraceDrawer";
import { isDevTraceEnabled } from "../services/apiClient";

export function AppLayout({ realtimeActive = false }: { realtimeActive?: boolean }) {
  const { user, logout } = useAuth();
  const navigate = useNavigate();
  const [sidebarOpen, setSidebarOpen] = useState(false);
  const [traceOpen, setTraceOpen] = useState(false);
  const devTrace = isDevTraceEnabled();

  const handleLogout = async () => {
    await logout();
    navigate("/login");
  };

  const navItems: Array<{ to: string; label: string; icon: React.ComponentType<{ className?: string }>; show: boolean }> = [
    { to: "/dashboard", label: "Dashboard", icon: LayoutDashboard, show: true },
    { to: "/products", label: "Products", icon: Package, show: true },
    { to: "/products/add", label: "Add Product", icon: PlusSquare, show: true },
    { to: "/inventory", label: "Stock Management", icon: Boxes, show: true },
    { to: "/sales", label: "Sales POS", icon: ShoppingCart, show: canRecordSales(user?.role) },
    { to: "/orders", label: "Orders", icon: ClipboardList, show: true },
    { to: "/stock-history", label: "Stock History", icon: History, show: true },
    { to: "/reports", label: "Reports", icon: BarChart3, show: canViewReports(user?.role) },
    { to: "/accounts", label: "Accounts", icon: Users, show: canManageAccounts(user?.role) },
    { to: "/profile", label: "Profile", icon: UserCircle, show: true },
    { to: "/settings", label: "Settings", icon: Settings, show: true },
  ];

  const roleTone =
    user?.role === "admin" ? "emerald" : user?.role === "manager" ? "blue" : "amber";

  return (
    <div className="flex min-h-screen bg-[#0B0F14] text-[#F1F5F9]">
      {/* Mobile backdrop */}
      {sidebarOpen && (
        <div
          className="fixed inset-0 z-30 bg-black/60 lg:hidden"
          onClick={() => setSidebarOpen(false)}
        />
      )}

      {/* Sidebar */}
      <aside
        className={`fixed inset-y-0 left-0 z-40 flex w-64 flex-col border-r border-[#263342] bg-[#101720] transition-transform duration-200 lg:static lg:translate-x-0 ${
          sidebarOpen ? "translate-x-0" : "-translate-x-full"
        }`}
      >
        <div className="flex h-16 items-center justify-between border-b border-[#263342] px-5">
          <div className="flex items-center gap-2.5">
            <div className="flex h-8 w-8 items-center justify-center rounded-lg bg-[#36C99A]/15 font-mono text-sm font-bold text-[#36C99A] ring-1 ring-[#36C99A]/30">
              SR
            </div>
            <div>
              <div className="text-sm font-semibold tracking-tight text-[#F1F5F9]">STOCKROOM</div>
              <div className="text-[10px] font-medium uppercase tracking-widest text-[#94A3B8]">
                C11 / WASM Core
              </div>
            </div>
          </div>
          <button
            type="button"
            onClick={() => setSidebarOpen(false)}
            className="rounded-lg p-1 text-[#94A3B8] lg:hidden"
          >
            <X className="h-5 w-5" />
          </button>
        </div>

        <nav className="flex-1 space-y-1 overflow-y-auto px-3 py-4">
          {navItems
            .filter((item) => item.show)
            .map((item) => {
              const Icon = item.icon;
              return (
                <NavLink
                  key={item.to}
                  to={item.to}
                  end={item.to === "/products"}
                  onClick={() => setSidebarOpen(false)}
                  className={({ isActive }) =>
                    `flex items-center gap-3 rounded-xl px-3 py-2.5 text-sm font-medium transition ${
                      isActive
                        ? "bg-[#36C99A]/12 text-[#36C99A] ring-1 ring-[#36C99A]/25"
                        : "text-[#94A3B8] hover:bg-[#151E29] hover:text-[#F1F5F9]"
                    }`
                  }
                >
                  <Icon className="h-4 w-4 shrink-0" />
                  <span>{item.label}</span>
                </NavLink>
              );
            })}
        </nav>

        <div className="border-t border-[#263342] p-4 space-y-3">
          <div className="rounded-xl border border-[#263342] bg-[#151E29] p-3">
            <div className="flex items-center justify-between gap-2">
              <span className="truncate text-xs font-semibold text-[#F1F5F9]">{user?.name}</span>
              <Badge tone={roleTone}>{user?.role}</Badge>
            </div>
            <div className="mt-1 truncate font-mono text-[11px] text-[#94A3B8]">
              {user?.id} • {user?.identity}
            </div>
          </div>
          <button
            type="button"
            onClick={handleLogout}
            className="flex w-full items-center justify-center gap-2 rounded-xl border border-[#263342] bg-[#151E29] px-3 py-2 text-xs font-medium text-[#94A3B8] transition hover:border-rose-500/40 hover:text-rose-300"
          >
            <LogOut className="h-3.5 w-3.5" />
            Sign Out
          </button>
        </div>
      </aside>

      {/* Main Content */}
      <div className="flex min-w-0 flex-1 flex-col">
        <header className="sticky top-0 z-20 flex h-16 items-center justify-between border-b border-[#263342] bg-[#0B0F14]/90 px-4 backdrop-blur-md sm:px-6">
          <div className="flex items-center gap-3">
            <button
              type="button"
              onClick={() => setSidebarOpen(true)}
              className="rounded-lg border border-[#263342] bg-[#151E29] p-2 text-[#94A3B8] lg:hidden"
              aria-label="Open navigation"
            >
              <Menu className="h-4 w-4" />
            </button>
            <div className="flex items-center gap-2 text-xs text-[#94A3B8]">
              <Radio className={`h-3.5 w-3.5 ${realtimeActive ? "text-[#36C99A]" : "text-[#4B91FF]"}`} />
              <span>
                Shared PostgreSQL {realtimeActive ? "• Realtime Live" : "• Sync Active"}
              </span>
            </div>
          </div>

          <div className="flex items-center gap-2.5">
            {devTrace && (
              <button
                type="button"
                onClick={() => setTraceOpen(true)}
                className="inline-flex items-center gap-2 rounded-xl border border-[#263342] bg-[#151E29] px-3 py-1.5 text-xs font-medium text-[#36C99A] transition hover:border-[#36C99A]/40"
              >
                <Terminal className="h-3.5 w-3.5" />
                <span className="hidden sm:inline">C Trace Inspector</span>
              </button>
            )}
          </div>
        </header>

        <main className="flex-1 p-4 sm:p-6 lg:p-8">
          <div className="mx-auto max-w-7xl">
            <Outlet />
          </div>
        </main>
      </div>

      {devTrace && <DevTraceDrawer open={traceOpen} onClose={() => setTraceOpen(false)} />}
    </div>
  );
}

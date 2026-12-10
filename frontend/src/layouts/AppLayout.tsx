import { useEffect, useState, type ReactNode } from "react";
import { Link, NavLink, Outlet, useLocation, useNavigate } from "react-router-dom";
import {
  BarChart3, Boxes, ClipboardList, History,
  LayoutDashboard, LogOut, Menu, Package, Plus, Settings, ShoppingCart,
  Terminal, UserCircle, Users, X,
} from "lucide-react";
import { Brand } from "../components/Brand";
import { DevTraceDrawer } from "../components/DevTraceDrawer";
import { useAuth } from "../hooks/useAuth";
import { isDevTraceEnabled } from "../services/apiClient";
import { canManageAccounts, canRecordSales, canViewReports, canWriteProducts } from "../utils/permissions";

export function AppLayout({ realtimeActive = false, pendingContent }: { realtimeActive?: boolean; pendingContent?: ReactNode }) {
  const { user, logout } = useAuth();
  const navigate = useNavigate();
  const { pathname } = useLocation();
  const [sidebarOpen, setSidebarOpen] = useState(false);
  const [traceOpen, setTraceOpen] = useState(false);
  const devTrace = isDevTraceEnabled();

  useEffect(() => {
    if (!sidebarOpen) return;
    function closeOnEscape(event: KeyboardEvent) {
      if (event.key === "Escape") setSidebarOpen(false);
    }
    window.addEventListener("keydown", closeOnEscape);
    return () => window.removeEventListener("keydown", closeOnEscape);
  }, [sidebarOpen]);

  const groups = [
    { label: "Workspace", items: [
      { to: "/dashboard", label: "Overview", icon: LayoutDashboard },
      { to: "/products", label: "Products", icon: Package },
      { to: "/inventory", label: "Stock management", icon: Boxes },
      { to: "/stock-history", label: "Stock history", icon: History },
    ] },
    { label: "Sales & insights", items: [
      { to: "/sales", label: "Point of sale", icon: ShoppingCart, hidden: !canRecordSales(user) },
      { to: "/orders", label: "Orders", icon: ClipboardList },
      { to: "/reports", label: "Reports", icon: BarChart3, hidden: !canViewReports(user) },
    ] },
    { label: "Administration", items: [
      { to: "/accounts", label: "Accounts", icon: Users, hidden: !canManageAccounts(user) },
      { to: "/profile", label: "Profile", icon: UserCircle },
      { to: "/settings", label: "Settings", icon: Settings, hidden: !canManageAccounts(user) },
    ] },
  ];
  const pageTitle = groups.flatMap((group) => group.items).find((item) =>
    pathname === item.to || pathname.startsWith(item.to + "/"),
  )?.label ?? "Overview";
  const initials = (user?.name ?? "").trim().split(/\s+/).slice(0, 2).map((name) => name[0]).join("");

  async function handleLogout() {
    await logout();
    navigate("/login");
  }

  return (
    <div className="workspace" inert={pendingContent !== undefined}>
      <a className="skip-link" href="#workspace-content">Skip to content</a>
      {sidebarOpen && <button type="button" className="sidebar-backdrop" aria-label="Close navigation" onClick={() => setSidebarOpen(false)} />}
      <aside className={`workspace-sidebar ${sidebarOpen ? "sidebar-open" : ""}`} id="workspace-navigation">
        <div className="sidebar-brand">
          <Link to="/dashboard" onClick={() => setSidebarOpen(false)}><Brand /></Link>
          <button type="button" className="sidebar-close" aria-label="Close navigation" onClick={() => setSidebarOpen(false)}><X size={20} /></button>
        </div>
        <nav className="sidebar-nav" aria-label="Main navigation">
          {groups.map((group) => (
            <div className="sidebar-group" key={group.label}>
              <span className="sidebar-label">{group.label}</span>
              {group.items.filter((item) => !item.hidden).map(({ icon: Icon, to, label }) => (
                <NavLink key={to} to={to} onClick={() => setSidebarOpen(false)} className="sidebar-link">
                  <Icon size={17} strokeWidth={1.8} aria-hidden="true" />
                  <span>{label}</span>
                </NavLink>
              ))}
            </div>
          ))}
        </nav>
        <div className="sidebar-account">
          <Link to="/profile" className="account-link" onClick={() => setSidebarOpen(false)}>
            <span className="account-avatar" aria-hidden="true">{initials || "S"}</span>
            <span className="min-w-0">
              <span className="block truncate text-sm font-semibold">{user?.name}</span>
              <span className="block text-xs capitalize text-muted">{user?.role}</span>
            </span>
          </Link>
          <button type="button" className="account-signout" onClick={handleLogout} aria-label="Sign out" title="Sign out"><LogOut size={17} /></button>
        </div>
      </aside>

      <div className="min-w-0">
        <header className="workspace-topbar">
          <div className="flex min-w-0 items-center gap-2.5">
            <button type="button" className="icon-button lg:hidden" aria-expanded={sidebarOpen} aria-controls="workspace-navigation" aria-label="Open navigation" onClick={() => setSidebarOpen(true)}><Menu size={19} /></button>
              <span className="truncate font-semibold text-ink">{pageTitle}</span>
          </div>
          <div className="flex items-center gap-2.5">
            {realtimeActive && <span className="sync-status"><span aria-hidden="true" /> Live sync enabled</span>}
            {devTrace && <button type="button" className="icon-button" onClick={() => setTraceOpen(true)} aria-label="Open C Trace Inspector" title="C Trace Inspector"><Terminal size={17} /></button>}
            {canWriteProducts(user) && pathname !== "/products" && pathname !== "/products/add" && (
              <Link to="/products/add" className="topbar-add" aria-label="Add product">
                <Plus size={16} aria-hidden="true" /><span className="hidden sm:inline">Add product</span>
              </Link>
            )}
          </div>
        </header>
        <main id="workspace-content" className="workspace-content" tabIndex={-1}>
          {pendingContent === undefined ? <Outlet /> : pendingContent}
        </main>
      </div>
      {devTrace && <DevTraceDrawer open={traceOpen} onClose={() => setTraceOpen(false)} />}
    </div>
  );
}

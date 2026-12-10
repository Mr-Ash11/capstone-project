import React, { lazy, Suspense, useEffect } from "react";
import { BrowserRouter, Navigate, Route, Routes, useMatch } from "react-router-dom";
import { AuthProvider, useAuth } from "./hooks/useAuth";
import { ToastProvider } from "./hooks/useToast";
import { ToastContainer } from "./components/ToastContainer";
import { AppLayout } from "./layouts/AppLayout";
import { FirstAdminSetupPage } from "./features/authentication/FirstAdminSetupPage";
import { LoginPage } from "./features/authentication/LoginPage";
import { RegisterPage } from "./features/authentication/RegisterPage";
import { ForgotPasswordPage } from "./features/authentication/ForgotPasswordPage";
import { AcceptInvitationPage } from "./features/authentication/AcceptInvitationPage";
import { ProductsPage } from "./features/products/ProductsPage";
import { AddProductPage } from "./features/products/AddProductPage";
import { EditProductPage } from "./features/products/EditProductPage";
import { StockManagementPage } from "./features/inventory/StockManagementPage";
import { SalesPage } from "./features/sales/SalesPage";
import { OrdersPage } from "./features/orders/OrdersPage";
import { StockHistoryPage } from "./features/stock-history/StockHistoryPage";
import { AccountsPage } from "./features/accounts/AccountsPage";
import { ProfilePage } from "./pages/ProfilePage";
import { HomePage } from "./pages/HomePage";
import { DashboardSkeleton } from "./components/DashboardSkeleton";
import { SettingsPage } from "./pages/SettingsPage";
import { getSupabaseRealtimeClient } from "./services/supabaseRealtime";
import { canManageAccounts, canWriteProducts } from "./utils/permissions";
import type { UserAccount } from "./types/stockroom";

const loadDashboard = () => import("./pages/DashboardPage");
const DashboardPage = lazy(async () => ({ default: (await loadDashboard()).DashboardPage }));
const ReportsPage = lazy(async () => ({ default: (await import("./features/reports/ReportsPage")).ReportsPage }));

function ProtectedShell({ realtimeActive }: { realtimeActive: boolean }) {
  const { user, loading, hasAdmin } = useAuth();
  const isDashboard = Boolean(useMatch("/dashboard"));

  useEffect(() => {
    if (isDashboard && loading) {
      void loadDashboard().catch(() => {
        // The lazy route handles an import failure when it renders.
      });
    }
  }, [isDashboard, loading]);

  if (loading) {
    return (
      <>
        <span role="status" className="sr-only">Checking your session</span>
        <AppLayout
          realtimeActive={realtimeActive}
          pendingContent={isDashboard ? <DashboardSkeleton /> : null}
        />
      </>
    );
  }
  if (hasAdmin === false) return <Navigate to="/setup" replace />;
  if (!user) return <Navigate to="/login" replace />;
  return <AppLayout realtimeActive={realtimeActive} />;
}

function PublicOnly({ children }: { children: React.ReactNode }) {
  const { user, loading, hasAdmin } = useAuth();
  if (loading) {
    return (
      <div className="flex min-h-screen items-center justify-center bg-canvas text-sm text-muted">
        Loading Stockroom…
      </div>
    );
  }
  if (hasAdmin === false) return <Navigate to="/setup" replace />;
  if (user) return <Navigate to="/dashboard" replace />;
  return <>{children}</>;
}

function SetupGate() {
  const { loading, hasAdmin } = useAuth();
  if (loading) return null;
  if (hasAdmin === true) return <Navigate to="/login" replace />;
  return <FirstAdminSetupPage />;
}

function CapabilityRoute({ permits, children }: { permits: (user: UserAccount | null) => boolean; children: React.ReactNode }) {
  const { user } = useAuth();
  return permits(user) ? <>{children}</> : <Navigate to="/dashboard" replace />;
}

export function App() {
  const realtimeActive = Boolean(getSupabaseRealtimeClient());

  return (
    <ToastProvider>
      <AuthProvider>
        <BrowserRouter>
          <Routes>
            <Route path="/" element={<HomePage />} />
            <Route path="/setup" element={<SetupGate />} />
            <Route
              path="/login"
              element={
                <PublicOnly>
                  <LoginPage />
                </PublicOnly>
              }
            />
            <Route
              path="/register"
              element={
                <PublicOnly>
                  <RegisterPage />
                </PublicOnly>
              }
            />
            <Route
              path="/forgot-password"
              element={
                <PublicOnly>
                  <ForgotPasswordPage />
                </PublicOnly>
              }
            />
            <Route
              path="/accept-invitation"
              element={
                <PublicOnly>
                  <AcceptInvitationPage />
                </PublicOnly>
              }
            />

            <Route
              element={<ProtectedShell realtimeActive={realtimeActive} />}
            >
              <Route path="dashboard" element={<Suspense fallback={<DashboardSkeleton />}><DashboardPage /></Suspense>} />
              <Route path="products" element={<ProductsPage />} />
              <Route path="products/add" element={<CapabilityRoute permits={canWriteProducts}><AddProductPage /></CapabilityRoute>} />
              <Route path="products/:id/edit" element={<CapabilityRoute permits={canWriteProducts}><EditProductPage /></CapabilityRoute>} />
              <Route path="inventory" element={<StockManagementPage />} />
              <Route path="sales" element={<SalesPage />} />
              <Route path="orders" element={<OrdersPage />} />
              <Route path="stock-history" element={<StockHistoryPage />} />
              <Route path="reports" element={<Suspense fallback={<p role="status" className="text-sm text-muted">Loading reports…</p>}><ReportsPage /></Suspense>} />
              <Route path="accounts" element={<AccountsPage />} />
              <Route path="profile" element={<ProfilePage />} />
              <Route path="settings" element={<CapabilityRoute permits={canManageAccounts}><SettingsPage /></CapabilityRoute>} />
            </Route>

            <Route path="*" element={<Navigate to="/dashboard" replace />} />
          </Routes>
        </BrowserRouter>
        <ToastContainer />
      </AuthProvider>
    </ToastProvider>
  );
}

export default App;

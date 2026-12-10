import React from "react";
import { BrowserRouter, Navigate, Route, Routes } from "react-router-dom";
import { AuthProvider, useAuth } from "./hooks/useAuth";
import { ToastProvider } from "./hooks/useToast";
import { ToastContainer } from "./components/ToastContainer";
import { AppLayout } from "./layouts/AppLayout";
import { FirstAdminSetupPage } from "./features/authentication/FirstAdminSetupPage";
import { LoginPage } from "./features/authentication/LoginPage";
import { RegisterPage } from "./features/authentication/RegisterPage";
import { ForgotPasswordPage } from "./features/authentication/ForgotPasswordPage";
import { AcceptInvitationPage } from "./features/authentication/AcceptInvitationPage";
import { DashboardPage } from "./pages/DashboardPage";
import { ProductsPage } from "./features/products/ProductsPage";
import { AddProductPage } from "./features/products/AddProductPage";
import { EditProductPage } from "./features/products/EditProductPage";
import { StockManagementPage } from "./features/inventory/StockManagementPage";
import { SalesPage } from "./features/sales/SalesPage";
import { OrdersPage } from "./features/orders/OrdersPage";
import { StockHistoryPage } from "./features/stock-history/StockHistoryPage";
import { ReportsPage } from "./features/reports/ReportsPage";
import { AccountsPage } from "./features/accounts/AccountsPage";
import { ProfilePage } from "./pages/ProfilePage";
import { SettingsPage } from "./pages/SettingsPage";
import { getSupabaseRealtimeClient } from "./services/supabaseRealtime";

function ProtectedShell({ children }: { children: React.ReactNode }) {
  const { user, loading, hasAdmin } = useAuth();
  if (loading) {
    return (
      <div className="flex min-h-screen items-center justify-center bg-[#0B0F14] text-sm text-[#94A3B8]">
        Connecting to C11/WASM backend...
      </div>
    );
  }
  if (hasAdmin === false) return <Navigate to="/setup" replace />;
  if (!user) return <Navigate to="/login" replace />;
  return <>{children}</>;
}

function PublicOnly({ children }: { children: React.ReactNode }) {
  const { user, loading, hasAdmin } = useAuth();
  if (loading) {
    return (
      <div className="flex min-h-screen items-center justify-center bg-[#0B0F14] text-sm text-[#94A3B8]">
        Loading STOCKROOM...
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

export function App() {
  const realtimeActive = Boolean(getSupabaseRealtimeClient());

  return (
    <ToastProvider>
      <AuthProvider>
        <BrowserRouter>
          <Routes>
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
              path="/"
              element={
                <ProtectedShell>
                  <AppLayout realtimeActive={realtimeActive} />
                </ProtectedShell>
              }
            >
              <Route index element={<Navigate to="/dashboard" replace />} />
              <Route path="dashboard" element={<DashboardPage />} />
              <Route path="products" element={<ProductsPage />} />
              <Route path="products/add" element={<AddProductPage />} />
              <Route path="products/:id/edit" element={<EditProductPage />} />
              <Route path="inventory" element={<StockManagementPage />} />
              <Route path="sales" element={<SalesPage />} />
              <Route path="orders" element={<OrdersPage />} />
              <Route path="stock-history" element={<StockHistoryPage />} />
              <Route path="reports" element={<ReportsPage />} />
              <Route path="accounts" element={<AccountsPage />} />
              <Route path="profile" element={<ProfilePage />} />
              <Route path="settings" element={<SettingsPage />} />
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

import React, { createContext, useCallback, useContext, useEffect, useState } from "react";
import { apiClient } from "../services/apiClient";
import type { UserAccount } from "../types/stockroom";

interface AuthContextValue {
  user: UserAccount | null;
  loading: boolean;
  hasAdmin: boolean | null;
  refreshAuth: () => Promise<void>;
  setUser: (u: UserAccount | null) => void;
  logout: () => Promise<void>;
}

const AuthContext = createContext<AuthContextValue | null>(null);

export function AuthProvider({ children }: { children: React.ReactNode }) {
  const [user, setUser] = useState<UserAccount | null>(null);
  const [hasAdmin, setHasAdmin] = useState<boolean | null>(null);
  const [loading, setLoading] = useState(true);

  const refreshAuth = useCallback(async () => {
    setLoading(true);
    try {
      const [setupRes, meRes] = await Promise.all([
        apiClient.get<{ has_admin: boolean }>("/api/auth/setup-status"),
        apiClient.get<{ user: UserAccount }>("/api/auth/me"),
      ]);
      if (setupRes.ok && setupRes.data) {
        setHasAdmin(setupRes.data.has_admin);
      }
      if (meRes.ok && meRes.data?.user) {
        setUser(meRes.data.user);
      } else {
        setUser(null);
      }
    } catch {
      setUser(null);
    } finally {
      setLoading(false);
    }
  }, []);

  useEffect(() => {
    void refreshAuth();
  }, [refreshAuth]);

  const logout = useCallback(async () => {
    await apiClient.post("/api/auth/logout");
    setUser(null);
  }, []);

  return (
    <AuthContext.Provider value={{ user, loading, hasAdmin, refreshAuth, setUser, logout }}>
      {children}
    </AuthContext.Provider>
  );
}

export function useAuth(): AuthContextValue {
  const ctx = useContext(AuthContext);
  if (!ctx) throw new Error("useAuth must be used within AuthProvider");
  return ctx;
}

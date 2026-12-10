import React, { useState } from "react";
import { Link, useNavigate } from "react-router-dom";
import { Lock, LogIn } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import type { UserAccount } from "../../types/stockroom";

export function LoginPage() {
  const { setUser } = useAuth();
  const { pushToast } = useToast();
  const navigate = useNavigate();
  const [identity, setIdentity] = useState("");
  const [password, setPassword] = useState("");
  const [submitting, setSubmitting] = useState(false);

  const handleSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    setSubmitting(true);
    const res = await apiClient.post<{ user: UserAccount }>("/api/auth/login", {
      identity,
      password,
    });
    setSubmitting(false);

    if (res.ok && res.data?.user) {
      setUser(res.data.user);
      pushToast("success", `Welcome back, ${res.data.user.name}!`);
      navigate("/dashboard");
    } else {
      pushToast("error", res.message);
    }
  };

  return (
    <div className="flex min-h-screen items-center justify-center bg-[#0B0F14] p-4">
      <div className="w-full max-w-md rounded-2xl border border-[#263342] bg-[#151E29] p-8 shadow-2xl">
        <div className="mb-7 flex items-center gap-3">
          <div className="flex h-10 w-10 items-center justify-center rounded-xl bg-[#36C99A]/15 font-mono text-base font-bold text-[#36C99A] ring-1 ring-[#36C99A]/30">
            SR
          </div>
          <div>
            <h1 className="text-lg font-bold text-[#F1F5F9]">Sign in to STOCKROOM</h1>
            <p className="text-xs text-[#94A3B8]">
              C11/WASM Backend • Shared Supabase PostgreSQL
            </p>
          </div>
        </div>

        <form onSubmit={handleSubmit} className="space-y-4">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
              Gmail or Bangladeshi Mobile
            </label>
            <input
              required
              autoComplete="username"
              value={identity}
              onChange={(e) => setIdentity(e.target.value)}
              placeholder="user@gmail.com or 017XXXXXXXX"
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none transition focus:border-[#36C99A]"
            />
          </div>

          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Password</label>
            <div className="relative">
              <input
                type="password"
                required
                autoComplete="current-password"
                value={password}
                onChange={(e) => setPassword(e.target.value)}
                placeholder="Enter your password"
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 pr-10 text-sm text-[#F1F5F9] outline-none transition focus:border-[#36C99A]"
              />
              <Lock className="pointer-events-none absolute right-3.5 top-3 h-4 w-4 text-[#94A3B8]" />
            </div>
          </div>

          <button
            type="submit"
            disabled={submitting}
            className="flex w-full items-center justify-center gap-2 rounded-xl bg-[#36C99A] px-4 py-2.5 text-sm font-semibold text-[#0B0F14] transition hover:brightness-110 disabled:opacity-50"
          >
            <LogIn className="h-4 w-4" />
            {submitting ? "Signing in..." : "Sign In"}
          </button>
        </form>

        <div className="mt-6 flex flex-col gap-2 border-t border-[#263342] pt-5 text-xs text-[#94A3B8]">
          <div className="flex items-center justify-between">
            <Link to="/register" className="text-[#4B91FF] hover:underline">
              Register Manager / Staff
            </Link>
            <Link to="/forgot-password" className="text-[#4B91FF] hover:underline">
              Forgot password?
            </Link>
          </div>
          <Link to="/accept-invitation" className="text-center text-[#36C99A] hover:underline">
            Have an Admin invitation code? Accept Invitation
          </Link>
        </div>
      </div>
    </div>
  );
}

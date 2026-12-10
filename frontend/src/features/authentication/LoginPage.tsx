import { AuthLayout } from "../../layouts/AuthLayout";
import React, { useState } from "react";
import { Link, useNavigate } from "react-router-dom";
import { ArrowRight, Eye, EyeOff } from "lucide-react";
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
  const [showPassword, setShowPassword] = useState(false);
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
    <AuthLayout>
      <header className="mb-7">
        <h1>Sign in</h1>
        <p className="mt-2 text-sm leading-relaxed text-muted">Enter your account details to open your workspace.</p>
      </header>

      <form onSubmit={handleSubmit} className="space-y-4">
        <div>
          <label htmlFor="login-identity" className="mb-1.5 block text-sm font-semibold text-ink">
            Gmail or Bangladeshi mobile number
          </label>
          <input
            required
            id="login-identity"
            autoComplete="username"
            value={identity}
            onChange={(e) => setIdentity(e.target.value)}
            placeholder="user@gmail.com or 017XXXXXXXX"
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none transition focus:border-brand"
          />
        </div>

        <div>
          <label htmlFor="login-password" className="mb-1.5 block text-sm font-semibold text-ink">Password</label>
          <div className="relative">
            <input
              id="login-password"
              type={showPassword ? "text" : "password"}
              required
              autoComplete="current-password"
              value={password}
              onChange={(e) => setPassword(e.target.value)}
              placeholder="Enter your password"
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 pr-10 text-sm text-ink outline-none transition focus:border-brand"
            />
            <button type="button" className="absolute right-1 top-1 grid h-9 w-10 place-items-center rounded-lg text-muted hover:bg-line" onClick={() => setShowPassword(!showPassword)} aria-label={showPassword ? "Hide password" : "Show password"}>
              {showPassword ? <EyeOff size={17} /> : <Eye size={17} />}
            </button>
          </div>
        </div>

        <button
          type="submit"
          disabled={submitting}
          className="flex w-full items-center justify-center gap-2 rounded-xl bg-brand px-4 py-2.5 text-sm font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
        >
          {submitting ? "Signing in…" : "Sign in"}
          <ArrowRight size={17} aria-hidden="true" />
        </button>
      </form>

      <div className="mt-6 flex flex-col gap-2 border-t border-line pt-5 text-xs text-muted">
        <div className="flex items-center justify-between">
          <Link to="/register" className="text-accent hover:underline">
            Request an account
          </Link>
          <Link to="/forgot-password" className="text-accent hover:underline">
            Forgot password?
          </Link>
        </div>
        <Link to="/accept-invitation" className="text-center text-brand hover:underline">
          Accept an admin invitation
        </Link>
      </div>
    </AuthLayout>
  );
}

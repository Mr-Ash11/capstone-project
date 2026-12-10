import { AuthLayout } from "../../layouts/AuthLayout";
import React, { useState } from "react";
import { Link, useNavigate } from "react-router-dom";
import { apiClient } from "../../services/apiClient";
import { useToast } from "../../hooks/useToast";

export function ForgotPasswordPage() {
  const { pushToast } = useToast();
  const navigate = useNavigate();
  const [step, setStep] = useState<1 | 2 | 3>(1);
  const [identity, setIdentity] = useState("");
  const [question, setQuestion] = useState("");
  const [answer, setAnswer] = useState("");
  const [recoveryToken, setRecoveryToken] = useState("");
  const [password, setPassword] = useState("");
  const [confirm, setConfirm] = useState("");
  const [busy, setBusy] = useState(false);

  const handleStart = async (e: React.FormEvent) => {
    e.preventDefault();
    setBusy(true);
    const res = await apiClient.post<{ question: string }>("/api/auth/recovery/start", { identity });
    setBusy(false);
    if (res.ok && res.data) {
      setQuestion(res.data.question);
      setStep(2);
    } else {
      pushToast("error", res.message);
    }
  };

  const handleVerify = async (e: React.FormEvent) => {
    e.preventDefault();
    setBusy(true);
    const res = await apiClient.post<{ recovery_token: string }>("/api/auth/recovery/verify", {
      identity,
      answer,
    });
    setBusy(false);
    if (res.ok && res.data?.recovery_token) {
      setRecoveryToken(res.data.recovery_token);
      setStep(3);
    } else {
      pushToast("error", res.message);
    }
  };

  const handleReset = async (e: React.FormEvent) => {
    e.preventDefault();
    setBusy(true);
    const res = await apiClient.post("/api/auth/recovery/reset", {
      identity,
      recovery_token: recoveryToken,
      password,
      confirm,
    });
    setBusy(false);
    if (res.ok) {
      pushToast("success", res.message);
      navigate("/login");
    } else {
      pushToast("error", res.message);
    }
  };

  return (
    <AuthLayout>
      <header className="mb-7">
        <h1>Recover your account</h1>
        <p className="mt-2 text-sm leading-relaxed text-muted">{`Step ${step} of 3 · Available after three failed sign-in attempts.`}</p>
      </header>

      {step === 1 && (
        <form onSubmit={handleStart} className="space-y-4">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">
              Gmail or Bangladeshi Mobile
            </label>
            <input
              required
              value={identity}
              onChange={(e) => setIdentity(e.target.value)}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
            />
          </div>
          <button
            type="submit"
            disabled={busy}
            className="w-full rounded-xl bg-brand px-4 py-2.5 text-sm font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
          >
            {busy ? "Checking..." : "Continue"}
          </button>
        </form>
      )}

      {step === 2 && (
        <form onSubmit={handleVerify} className="space-y-4">
          <div className="rounded-xl border border-line bg-canvas p-3 text-xs text-ink">
            <span className="block text-[11px] text-muted">Security Question:</span>
            {question}
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">Your Answer</label>
            <input
              type="password"
              required
              value={answer}
              onChange={(e) => setAnswer(e.target.value)}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
            />
          </div>
          <button
            type="submit"
            disabled={busy}
            className="w-full rounded-xl bg-brand px-4 py-2.5 text-sm font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
          >
            {busy ? "Verifying..." : "Verify Answer"}
          </button>
        </form>
      )}

      {step === 3 && (
        <form onSubmit={handleReset} className="space-y-4">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">
              New Strong Password
            </label>
            <input
              type="password"
              required
              value={password}
              onChange={(e) => setPassword(e.target.value)}
              placeholder="8+ chars, Aa1!"
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
            />
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">
              Confirm New Password
            </label>
            <input
              type="password"
              required
              value={confirm}
              onChange={(e) => setConfirm(e.target.value)}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
            />
          </div>
          <button
            type="submit"
            disabled={busy}
            className="w-full rounded-xl bg-brand px-4 py-2.5 text-sm font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
          >
            {busy ? "Resetting..." : "Reset Password"}
          </button>
        </form>
      )}

      <div className="mt-5 border-t border-line pt-4 text-center text-xs text-muted">
        <Link to="/login" className="text-accent hover:underline">
          Return to Sign In
        </Link>
      </div>
    </AuthLayout>
  );
}

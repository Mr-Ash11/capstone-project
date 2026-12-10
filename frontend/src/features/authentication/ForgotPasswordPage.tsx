import React, { useState } from "react";
import { Link, useNavigate } from "react-router-dom";
import { KeyRound } from "lucide-react";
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
    <div className="flex min-h-screen items-center justify-center bg-[#0B0F14] p-4">
      <div className="w-full max-w-md rounded-2xl border border-[#263342] bg-[#151E29] p-8 shadow-2xl">
        <div className="mb-6 flex items-center gap-3">
          <div className="rounded-xl bg-amber-500/15 p-3 text-amber-300">
            <KeyRound className="h-5 w-5" />
          </div>
          <div>
            <h1 className="text-lg font-bold text-[#F1F5F9]">Account Recovery</h1>
            <p className="text-xs text-[#94A3B8]">
              Available after 3 failed login password attempts (Step {step} of 3).
            </p>
          </div>
        </div>

        {step === 1 && (
          <form onSubmit={handleStart} className="space-y-4">
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
                Gmail or Bangladeshi Mobile
              </label>
              <input
                required
                value={identity}
                onChange={(e) => setIdentity(e.target.value)}
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
              />
            </div>
            <button
              type="submit"
              disabled={busy}
              className="w-full rounded-xl bg-[#36C99A] px-4 py-2.5 text-sm font-semibold text-[#0B0F14] transition hover:brightness-110 disabled:opacity-50"
            >
              {busy ? "Checking..." : "Continue"}
            </button>
          </form>
        )}

        {step === 2 && (
          <form onSubmit={handleVerify} className="space-y-4">
            <div className="rounded-xl border border-[#263342] bg-[#0B0F14] p-3 text-xs text-[#F1F5F9]">
              <span className="block text-[11px] text-[#94A3B8]">Security Question:</span>
              {question}
            </div>
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Your Answer</label>
              <input
                type="password"
                required
                value={answer}
                onChange={(e) => setAnswer(e.target.value)}
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
              />
            </div>
            <button
              type="submit"
              disabled={busy}
              className="w-full rounded-xl bg-[#36C99A] px-4 py-2.5 text-sm font-semibold text-[#0B0F14] transition hover:brightness-110 disabled:opacity-50"
            >
              {busy ? "Verifying..." : "Verify Answer"}
            </button>
          </form>
        )}

        {step === 3 && (
          <form onSubmit={handleReset} className="space-y-4">
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
                New Strong Password
              </label>
              <input
                type="password"
                required
                value={password}
                onChange={(e) => setPassword(e.target.value)}
                placeholder="8+ chars, Aa1!"
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
              />
            </div>
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
                Confirm New Password
              </label>
              <input
                type="password"
                required
                value={confirm}
                onChange={(e) => setConfirm(e.target.value)}
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
              />
            </div>
            <button
              type="submit"
              disabled={busy}
              className="w-full rounded-xl bg-[#36C99A] px-4 py-2.5 text-sm font-semibold text-[#0B0F14] transition hover:brightness-110 disabled:opacity-50"
            >
              {busy ? "Resetting..." : "Reset Password"}
            </button>
          </form>
        )}

        <div className="mt-5 border-t border-[#263342] pt-4 text-center text-xs text-[#94A3B8]">
          <Link to="/login" className="text-[#4B91FF] hover:underline">
            Return to Sign In
          </Link>
        </div>
      </div>
    </div>
  );
}

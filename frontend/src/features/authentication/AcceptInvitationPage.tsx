import { AuthLayout } from "../../layouts/AuthLayout";
import React, { useEffect, useState } from "react";
import { Link, useNavigate } from "react-router-dom";
import { apiClient } from "../../services/apiClient";
import { useToast } from "../../hooks/useToast";
import type { SecurityQuestion } from "../../types/stockroom";

export function AcceptInvitationPage() {
  const { pushToast } = useToast();
  const navigate = useNavigate();
  const [questions, setQuestions] = useState<SecurityQuestion[]>([]);
  const [identity, setIdentity] = useState("");
  const [code, setCode] = useState("");
  const [password, setPassword] = useState("");
  const [confirm, setConfirm] = useState("");
  const [question, setQuestion] = useState("0");
  const [answer, setAnswer] = useState("");
  const [busy, setBusy] = useState(false);

  useEffect(() => {
    void apiClient.get<SecurityQuestion[]>("/api/auth/questions").then((res) => {
      if (res.ok && res.data) setQuestions(res.data);
    });
  }, []);

  const handleSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    setBusy(true);
    const res = await apiClient.post("/api/auth/accept-invitation", {
      identity,
      code,
      password,
      confirm,
      question,
      answer,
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
        <h1>Accept your invitation</h1>
        <p className="mt-2 text-sm leading-relaxed text-muted">Enter the 12-character code from your administrator to set up your account.</p>
      </header>

      <form onSubmit={handleSubmit} className="space-y-4">
        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">
              Gmail or Mobile
            </label>
            <input
              required
              value={identity}
              onChange={(e) => setIdentity(e.target.value)}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
            />
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">
              One-Time Code
            </label>
            <input
              required
              value={code}
              onChange={(e) => setCode(e.target.value.trim().toUpperCase())}
              placeholder="12-CHAR CODE"
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 font-mono text-sm text-ink outline-none focus:border-brand"
            />
          </div>
        </div>

        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">New Password</label>
            <input
              type="password"
              required
              value={password}
              onChange={(e) => setPassword(e.target.value)}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
            />
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">Confirm Password</label>
            <input
              type="password"
              required
              value={confirm}
              onChange={(e) => setConfirm(e.target.value)}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
            />
          </div>
        </div>

        <div>
          <label className="mb-1.5 block text-xs font-medium text-muted">Security Question</label>
          <select
            value={question}
            onChange={(e) => setQuestion(e.target.value)}
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
          >
            {questions.map((q) => (
              <option key={q.index} value={String(q.index)}>
                {q.text}
              </option>
            ))}
          </select>
        </div>

        <div>
          <label className="mb-1.5 block text-xs font-medium text-muted">Security Answer</label>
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
          {busy ? "Activating..." : "Activate Invited Account"}
        </button>
      </form>

      <div className="mt-5 border-t border-line pt-4 text-center text-xs text-muted">
        <Link to="/login" className="text-accent hover:underline">
          Back to Sign In
        </Link>
      </div>
    </AuthLayout>
  );
}

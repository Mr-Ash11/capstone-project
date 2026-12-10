import { AuthLayout } from "../../layouts/AuthLayout";
import React, { useEffect, useState } from "react";
import { ArrowRight } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import type { SecurityQuestion } from "../../types/stockroom";

export function FirstAdminSetupPage() {
  const { refreshAuth } = useAuth();
  const { pushToast } = useToast();
  const [questions, setQuestions] = useState<SecurityQuestion[]>([]);
  const [name, setName] = useState("");
  const [identity, setIdentity] = useState("");
  const [password, setPassword] = useState("");
  const [confirm, setConfirm] = useState("");
  const [question, setQuestion] = useState("0");
  const [answer, setAnswer] = useState("");
  const [submitting, setSubmitting] = useState(false);

  useEffect(() => {
    void apiClient.get<SecurityQuestion[]>("/api/auth/questions").then((res) => {
      if (res.ok && res.data) setQuestions(res.data);
    });
  }, []);

  const handleSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    if (password !== confirm) {
      pushToast("error", "Passwords do not match.");
      return;
    }
    setSubmitting(true);
    const res = await apiClient.post("/api/auth/first-admin", {
      name,
      identity,
      password,
      question,
      answer,
    });
    setSubmitting(false);
    if (res.ok) {
      pushToast("success", res.message);
      await refreshAuth();
    } else {
      pushToast("error", res.message);
    }
  };

  return (
    <AuthLayout>
      <header className="mb-7">
        <h1>Set up Stockroom</h1>
        <p className="mt-2 text-sm leading-relaxed text-muted">Create the first administrator account to open your workspace.</p>
      </header>

      <form onSubmit={handleSubmit} className="space-y-4">
        <div>
          <label className="mb-1.5 block text-xs font-medium text-muted">Full Name</label>
          <input
            required
            value={name}
            onChange={(e) => setName(e.target.value)}
            placeholder="e.g. Ashraful Islam"
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
          />
        </div>
        <div>
          <label className="mb-1.5 block text-xs font-medium text-muted">
            Gmail or Bangladeshi Mobile
          </label>
          <input
            required
            value={identity}
            onChange={(e) => setIdentity(e.target.value)}
            placeholder="admin@gmail.com or 017XXXXXXXX"
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
          />
        </div>
        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">Strong Password</label>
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
            placeholder="At least 2 characters"
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
          />
        </div>

        <button
          type="submit"
          disabled={submitting}
          className="flex w-full items-center justify-center gap-2 rounded-xl bg-brand px-4 py-2.5 text-sm font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
        >
          {submitting ? "Creating Administrator..." : "Create First Admin"}
          <ArrowRight className="h-4 w-4" />
        </button>
      </form>
    </AuthLayout>
  );
}

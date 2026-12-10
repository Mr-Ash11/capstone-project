import { AuthLayout } from "../../layouts/AuthLayout";
import React, { useEffect, useState } from "react";
import { Link, useNavigate } from "react-router-dom";
import { apiClient } from "../../services/apiClient";
import { useToast } from "../../hooks/useToast";
import type { SecurityQuestion } from "../../types/stockroom";

export function RegisterPage() {
  const { pushToast } = useToast();
  const navigate = useNavigate();
  const [questions, setQuestions] = useState<SecurityQuestion[]>([]);
  const [name, setName] = useState("");
  const [identity, setIdentity] = useState("");
  const [role, setRole] = useState<"staff" | "manager">("staff");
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
    setSubmitting(true);
    const res = await apiClient.post("/api/auth/register", {
      name,
      identity,
      role,
      password,
      confirm,
      question,
      answer,
    });
    setSubmitting(false);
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
        <h1>Request an account</h1>
        <p className="mt-2 text-sm leading-relaxed text-muted">An administrator will review your request before you can sign in.</p>
      </header>

      <form onSubmit={handleSubmit} className="space-y-4">
        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">Full Name</label>
            <input
              required
              value={name}
              onChange={(e) => setName(e.target.value)}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
            />
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">Requested Role</label>
            <select
              value={role}
              onChange={(e) => setRole(e.target.value as "staff" | "manager")}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
            >
              <option value="staff">Staff</option>
              <option value="manager">Manager</option>
            </select>
          </div>
        </div>

        <div>
          <label className="mb-1.5 block text-xs font-medium text-muted">
            Gmail or Bangladeshi Mobile
          </label>
          <input
            required
            value={identity}
            onChange={(e) => setIdentity(e.target.value)}
            placeholder="name@gmail.com or 017XXXXXXXX"
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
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
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
            />
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">Confirm Password</label>
            <input
              type="password"
              required
              value={confirm}
              onChange={(e) => setConfirm(e.target.value)}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
            />
          </div>
        </div>

        <div>
          <label className="mb-1.5 block text-xs font-medium text-muted">Security Question</label>
          <select
            value={question}
            onChange={(e) => setQuestion(e.target.value)}
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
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
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
          />
        </div>

        <button
          type="submit"
          disabled={submitting}
          className="w-full rounded-xl bg-accent px-4 py-2.5 text-sm font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
        >
          {submitting ? "Submitting..." : "Submit Registration"}
        </button>
      </form>

      <div className="mt-5 border-t border-line pt-4 text-center text-xs text-muted">
        Already approved?{" "}
        <Link to="/login" className="text-brand hover:underline">
          Back to Sign In
        </Link>
      </div>
    </AuthLayout>
  );
}

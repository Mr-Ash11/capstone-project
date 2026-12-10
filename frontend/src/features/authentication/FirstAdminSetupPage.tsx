import React, { useEffect, useState } from "react";
import { ShieldCheck, ArrowRight } from "lucide-react";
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
    <div className="flex min-h-screen items-center justify-center bg-[#0B0F14] p-4">
      <div className="w-full max-w-lg rounded-2xl border border-[#263342] bg-[#151E29] p-8 shadow-2xl">
        <div className="mb-6 flex items-center gap-3">
          <div className="rounded-xl bg-[#36C99A]/15 p-3 text-[#36C99A]">
            <ShieldCheck className="h-6 w-6" />
          </div>
          <div>
            <h1 className="text-xl font-bold text-[#F1F5F9]">Initial Administrator Setup</h1>
            <p className="text-xs text-[#94A3B8]">
              No Admin exists in PostgreSQL yet. Create the root Administrator account.
            </p>
          </div>
        </div>

        <form onSubmit={handleSubmit} className="space-y-4">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Full Name</label>
            <input
              required
              value={name}
              onChange={(e) => setName(e.target.value)}
              placeholder="e.g. Ashraful Islam"
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
            />
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
              Gmail or Bangladeshi Mobile
            </label>
            <input
              required
              value={identity}
              onChange={(e) => setIdentity(e.target.value)}
              placeholder="admin@gmail.com or 017XXXXXXXX"
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
            />
          </div>
          <div className="grid gap-4 sm:grid-cols-2">
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Strong Password</label>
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
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Confirm Password</label>
              <input
                type="password"
                required
                value={confirm}
                onChange={(e) => setConfirm(e.target.value)}
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
              />
            </div>
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Security Question</label>
            <select
              value={question}
              onChange={(e) => setQuestion(e.target.value)}
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
            >
              {questions.map((q) => (
                <option key={q.index} value={String(q.index)}>
                  {q.text}
                </option>
              ))}
            </select>
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Security Answer</label>
            <input
              type="password"
              required
              value={answer}
              onChange={(e) => setAnswer(e.target.value)}
              placeholder="At least 2 characters"
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
            />
          </div>

          <button
            type="submit"
            disabled={submitting}
            className="flex w-full items-center justify-center gap-2 rounded-xl bg-[#36C99A] px-4 py-2.5 text-sm font-semibold text-[#0B0F14] transition hover:brightness-110 disabled:opacity-50"
          >
            {submitting ? "Creating Administrator..." : "Create First Admin"}
            <ArrowRight className="h-4 w-4" />
          </button>
        </form>
      </div>
    </div>
  );
}

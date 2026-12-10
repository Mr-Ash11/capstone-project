import React, { useEffect, useState } from "react";
import { Link, useNavigate } from "react-router-dom";
import { TicketCheck } from "lucide-react";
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
    <div className="flex min-h-screen items-center justify-center bg-[#0B0F14] p-4">
      <div className="w-full max-w-lg rounded-2xl border border-[#263342] bg-[#151E29] p-8 shadow-2xl">
        <div className="mb-6 flex items-center gap-3">
          <div className="rounded-xl bg-[#36C99A]/15 p-3 text-[#36C99A]">
            <TicketCheck className="h-5 w-5" />
          </div>
          <div>
            <h1 className="text-lg font-bold text-[#F1F5F9]">Accept Admin Invitation</h1>
            <p className="text-xs text-[#94A3B8]">
              Enter your one-time 12-character code and configure your credentials.
            </p>
          </div>
        </div>

        <form onSubmit={handleSubmit} className="space-y-4">
          <div className="grid gap-4 sm:grid-cols-2">
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
                Gmail or Mobile
              </label>
              <input
                required
                value={identity}
                onChange={(e) => setIdentity(e.target.value)}
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
              />
            </div>
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
                One-Time Code
              </label>
              <input
                required
                value={code}
                onChange={(e) => setCode(e.target.value.trim().toUpperCase())}
                placeholder="12-CHAR CODE"
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 font-mono text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
              />
            </div>
          </div>

          <div className="grid gap-4 sm:grid-cols-2">
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">New Password</label>
              <input
                type="password"
                required
                value={password}
                onChange={(e) => setPassword(e.target.value)}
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
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
            />
          </div>

          <button
            type="submit"
            disabled={busy}
            className="w-full rounded-xl bg-[#36C99A] px-4 py-2.5 text-sm font-semibold text-[#0B0F14] transition hover:brightness-110 disabled:opacity-50"
          >
            {busy ? "Activating..." : "Activate Invited Account"}
          </button>
        </form>

        <div className="mt-5 border-t border-[#263342] pt-4 text-center text-xs text-[#94A3B8]">
          <Link to="/login" className="text-[#4B91FF] hover:underline">
            Back to Sign In
          </Link>
        </div>
      </div>
    </div>
  );
}

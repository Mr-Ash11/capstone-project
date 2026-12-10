import React, { useState } from "react";
import { useNavigate } from "react-router-dom";
import { KeyRound, UserCheck } from "lucide-react";
import { apiClient } from "../services/apiClient";
import { useAuth } from "../hooks/useAuth";
import { useToast } from "../hooks/useToast";
import { Badge } from "../components/Badge";
import { formatTimestamp } from "../utils/format";

export function ProfilePage() {
  const { user, logout } = useAuth();
  const { pushToast } = useToast();
  const navigate = useNavigate();

  const [oldPassword, setOldPassword] = useState("");
  const [newPassword, setNewPassword] = useState("");
  const [confirm, setConfirm] = useState("");
  const [busy, setBusy] = useState(false);

  const handleChangePassword = async (e: React.FormEvent) => {
    e.preventDefault();
    setBusy(true);
    const res = await apiClient.post("/api/auth/change-password", {
      old_password: oldPassword,
      password: newPassword,
      confirm,
    });
    setBusy(false);
    if (res.ok) {
      pushToast("success", res.message);
      await logout();
      navigate("/login");
    } else {
      pushToast("error", res.message);
    }
  };

  return (
    <div className="mx-auto max-w-3xl space-y-6">
      <div>
        <h1 className="text-2xl font-bold tracking-tight text-[#F1F5F9]">Profile & Security</h1>
        <p className="mt-1 text-sm text-[#94A3B8]">
          View your account metadata and rotate your PBKDF2-HMAC-SHA256 password.
        </p>
      </div>

      <div className="rounded-2xl border border-[#263342] bg-[#151E29] p-6">
        <div className="flex items-center gap-3 border-b border-[#263342] pb-4">
          <div className="rounded-xl bg-[#36C99A]/15 p-3 text-[#36C99A]">
            <UserCheck className="h-5 w-5" />
          </div>
          <div>
            <div className="flex items-center gap-2">
              <h2 className="text-base font-semibold text-[#F1F5F9]">{user?.name}</h2>
              <Badge tone="emerald">{user?.role}</Badge>
              <Badge tone="blue">{user?.status}</Badge>
            </div>
            <p className="font-mono text-xs text-[#94A3B8]">
              {user?.id} • {user?.identity}
            </p>
          </div>
        </div>
        <div className="mt-4 grid gap-4 text-xs sm:grid-cols-2">
          <div className="rounded-xl border border-[#263342] bg-[#0B0F14] p-3.5">
            <span className="text-[#94A3B8]">Account Created</span>
            <div className="mt-1 font-medium text-[#F1F5F9]">
              {formatTimestamp(user?.created_at ?? 0)}
            </div>
          </div>
          <div className="rounded-xl border border-[#263342] bg-[#0B0F14] p-3.5">
            <span className="text-[#94A3B8]">Security Question Index</span>
            <div className="mt-1 font-mono font-medium text-[#F1F5F9]">
              Question #{user?.question ?? 0}
            </div>
          </div>
        </div>
      </div>

      <form
        onSubmit={handleChangePassword}
        className="space-y-4 rounded-2xl border border-[#263342] bg-[#151E29] p-6"
      >
        <div className="flex items-center gap-2">
          <KeyRound className="h-4 w-4 text-[#4B91FF]" />
          <h2 className="text-sm font-semibold text-[#F1F5F9]">Change Password</h2>
        </div>

        <div>
          <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
            Current Password
          </label>
          <input
            type="password"
            required
            value={oldPassword}
            onChange={(e) => setOldPassword(e.target.value)}
            className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#4B91FF]"
          />
        </div>

        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
              New Strong Password
            </label>
            <input
              type="password"
              required
              value={newPassword}
              onChange={(e) => setNewPassword(e.target.value)}
              placeholder="8+ chars, Aa1!"
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#4B91FF]"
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
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#4B91FF]"
            />
          </div>
        </div>

        <div className="flex justify-end pt-2">
          <button
            type="submit"
            disabled={busy}
            className="rounded-xl bg-[#4B91FF] px-5 py-2.5 text-xs font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
          >
            {busy ? "Updating..." : "Update Password & Sign Out"}
          </button>
        </div>
      </form>
    </div>
  );
}

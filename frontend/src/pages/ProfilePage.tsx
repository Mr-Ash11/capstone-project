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
        <h1 className="text-2xl font-bold tracking-tight text-ink">Profile & Security</h1>
        <p className="mt-1 text-sm text-muted">
          View your account metadata and rotate your PBKDF2-HMAC-SHA256 password.
        </p>
      </div>

      <div className="rounded-2xl border border-line bg-surface p-6">
        <div className="flex items-center gap-3 border-b border-line pb-4">
          <div className="rounded-xl bg-brand/15 p-3 text-brand">
            <UserCheck className="h-5 w-5" />
          </div>
          <div>
            <div className="flex items-center gap-2">
              <h2 className="text-base font-semibold text-ink">{user?.name}</h2>
              <Badge tone="emerald">{user?.role}</Badge>
              <Badge tone="blue">{user?.status}</Badge>
            </div>
            <p className="font-mono text-xs text-muted">
              {user?.id} • {user?.identity}
            </p>
          </div>
        </div>
        <div className="mt-4 grid gap-4 text-xs sm:grid-cols-2">
          <div className="rounded-xl border border-line bg-canvas p-3.5">
            <span className="text-muted">Account Created</span>
            <div className="mt-1 font-medium text-ink">
              {formatTimestamp(user?.created_at ?? 0)}
            </div>
          </div>
          <div className="rounded-xl border border-line bg-canvas p-3.5">
            <span className="text-muted">Security Question Index</span>
            <div className="mt-1 font-mono font-medium text-ink">
              Question #{user?.question ?? 0}
            </div>
          </div>
        </div>
      </div>

      <form
        onSubmit={handleChangePassword}
        className="space-y-4 rounded-2xl border border-line bg-surface p-6"
      >
        <div className="flex items-center gap-2">
          <KeyRound className="h-4 w-4 text-accent" />
          <h2 className="text-sm font-semibold text-ink">Change Password</h2>
        </div>

        <div>
          <label className="mb-1.5 block text-xs font-medium text-muted">
            Current Password
          </label>
          <input
            type="password"
            required
            value={oldPassword}
            onChange={(e) => setOldPassword(e.target.value)}
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
          />
        </div>

        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">
              New Strong Password
            </label>
            <input
              type="password"
              required
              value={newPassword}
              onChange={(e) => setNewPassword(e.target.value)}
              placeholder="8+ chars, Aa1!"
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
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
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-accent"
            />
          </div>
        </div>

        <div className="flex justify-end pt-2">
          <button
            type="submit"
            disabled={busy}
            className="rounded-xl bg-accent px-5 py-2.5 text-xs font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
          >
            {busy ? "Updating..." : "Update Password & Sign Out"}
          </button>
        </div>
      </form>
    </div>
  );
}

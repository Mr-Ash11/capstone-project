import React, { useCallback, useEffect, useState } from "react";
import { UserPlus, Unlock, Check, Ban, RefreshCw, Edit2, Copy } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { canManageAccounts } from "../../utils/permissions";
import type { Role, UserAccount } from "../../types/stockroom";
import { Badge } from "../../components/Badge";
import { Modal } from "../../components/Modal";
import { SkeletonTable } from "../../components/SkeletonTable";
import { ErrorState } from "../../components/ErrorState";

export function AccountsPage() {
  const { user } = useAuth();
  const { pushToast } = useToast();
  const allowed = canManageAccounts(user?.role);

  const [accounts, setAccounts] = useState<UserAccount[]>([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);

  const [inviteOpen, setInviteOpen] = useState(false);
  const [inviteName, setInviteName] = useState("");
  const [inviteIdentity, setInviteIdentity] = useState("");
  const [inviteRole, setInviteRole] = useState<"staff" | "manager">("staff");
  const [generatedCode, setGeneratedCode] = useState<string | null>(null);

  const [approveTarget, setApproveTarget] = useState<UserAccount | null>(null);
  const [approveRole, setApproveRole] = useState<"staff" | "manager">("staff");

  const [renameTarget, setRenameTarget] = useState<UserAccount | null>(null);
  const [renameValue, setRenameValue] = useState("");
  const [busy, setBusy] = useState(false);

  const loadAccounts = useCallback(async () => {
    if (!allowed) {
      setLoading(false);
      return;
    }
    setError(null);
    const res = await apiClient.get<UserAccount[]>("/api/accounts");
    if (res.ok) {
      setAccounts(res.data ?? []);
    } else {
      setError(res.message);
    }
    setLoading(false);
  }, [allowed]);

  useEffect(() => {
    void loadAccounts();
  }, [loadAccounts]);

  if (!allowed) {
    return (
      <div className="rounded-2xl border border-rose-500/30 bg-rose-500/5 p-8 text-center">
        <h1 className="text-lg font-semibold text-[#F1F5F9]">Admin Access Required</h1>
        <p className="mt-1 text-sm text-[#94A3B8]">
          Account management is restricted to Administrators.
        </p>
      </div>
    );
  }

  const handleAction = async (id: string, action: string, role?: Role) => {
    setBusy(true);
    const res = await apiClient.post(`/api/accounts/${encodeURIComponent(id)}/action`, {
      action,
      role: role ?? "",
    });
    setBusy(false);
    if (res.ok) {
      pushToast("success", res.message);
      setApproveTarget(null);
      void loadAccounts();
    } else {
      pushToast("error", res.message);
    }
  };

  const handleInvite = async (e: React.FormEvent) => {
    e.preventDefault();
    setBusy(true);
    const res = await apiClient.post<{ user_id: string; invitation_code: string }>(
      "/api/accounts/invite",
      {
        name: inviteName.trim(),
        identity: inviteIdentity.trim(),
        role: inviteRole,
      }
    );
    setBusy(false);
    if (res.ok && res.data) {
      setGeneratedCode(res.data.invitation_code);
      pushToast("success", res.message);
      void loadAccounts();
    } else {
      pushToast("error", res.message);
    }
  };

  const handleRename = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!renameTarget) return;
    setBusy(true);
    const res = await apiClient.patch(
      `/api/accounts/${encodeURIComponent(renameTarget.id)}/rename`,
      { name: renameValue.trim() }
    );
    setBusy(false);
    if (res.ok) {
      pushToast("success", res.message);
      setRenameTarget(null);
      void loadAccounts();
    } else {
      pushToast("error", res.message);
    }
  };

  return (
    <div className="space-y-6">
      <div className="flex flex-wrap items-center justify-between gap-4">
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-[#F1F5F9]">Account Management</h1>
          <p className="mt-1 text-sm text-[#94A3B8]">
            Approve registrations, invite staff/managers, unlock locked accounts, and manage status.
          </p>
        </div>
        <div className="flex items-center gap-2.5">
          <button
            type="button"
            onClick={loadAccounts}
            className="inline-flex items-center gap-2 rounded-xl border border-[#263342] bg-[#151E29] px-3.5 py-2 text-xs font-medium text-[#F1F5F9]"
          >
            <RefreshCw className="h-3.5 w-3.5" />
            Refresh
          </button>
          <button
            type="button"
            onClick={() => {
              setGeneratedCode(null);
              setInviteName("");
              setInviteIdentity("");
              setInviteOpen(true);
            }}
            className="inline-flex items-center gap-2 rounded-xl bg-[#36C99A] px-4 py-2 text-xs font-semibold text-[#0B0F14] transition hover:brightness-110"
          >
            <UserPlus className="h-3.5 w-3.5" />
            Invite User
          </button>
        </div>
      </div>

      {loading ? (
        <SkeletonTable rows={5} cols={6} />
      ) : error ? (
        <ErrorState message={error} onRetry={loadAccounts} />
      ) : (
        <div className="overflow-hidden rounded-2xl border border-[#263342] bg-[#151E29]">
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-[#263342] bg-[#101720] text-[#94A3B8]">
                <tr>
                  <th className="px-5 py-3.5 font-medium">ID</th>
                  <th className="px-5 py-3.5 font-medium">Name</th>
                  <th className="px-5 py-3.5 font-medium">Identity</th>
                  <th className="px-5 py-3.5 font-medium">Role</th>
                  <th className="px-5 py-3.5 font-medium">Status</th>
                  <th className="px-5 py-3.5 font-medium">Fails</th>
                  <th className="px-5 py-3.5 text-right font-medium">Actions</th>
                </tr>
              </thead>
              <tbody className="divide-y divide-[#263342]">
                {accounts.map((acc) => (
                  <tr key={acc.id} className="hover:bg-[#0B0F14]/40">
                    <td className="px-5 py-3.5 font-mono text-[#4B91FF]">{acc.id}</td>
                    <td className="px-5 py-3.5 font-medium text-[#F1F5F9]">{acc.name}</td>
                    <td className="px-5 py-3.5 font-mono text-[#94A3B8]">{acc.identity}</td>
                    <td className="px-5 py-3.5">
                      <Badge
                        tone={
                          acc.role === "admin"
                            ? "emerald"
                            : acc.role === "manager"
                            ? "blue"
                            : "amber"
                        }
                      >
                        {acc.role}
                      </Badge>
                    </td>
                    <td className="px-5 py-3.5">
                      <Badge
                        tone={
                          acc.status === "active"
                            ? "emerald"
                            : acc.status === "pending" || acc.status === "invited"
                            ? "amber"
                            : "rose"
                        }
                      >
                        {acc.status}
                      </Badge>
                    </td>
                    <td className="px-5 py-3.5 font-mono text-[#94A3B8]">
                      pw:{acc.password_fails} ans:{acc.answer_fails}
                    </td>
                    <td className="px-5 py-3.5">
                      <div className="flex flex-wrap items-center justify-end gap-1.5">
                        <button
                          type="button"
                          onClick={() => {
                            setRenameTarget(acc);
                            setRenameValue(acc.name);
                          }}
                          className="inline-flex items-center gap-1 rounded-lg border border-[#263342] bg-[#0B0F14] px-2 py-1 text-[11px] text-[#F1F5F9]"
                        >
                          <Edit2 className="h-3 w-3" />
                          Rename
                        </button>
                        {acc.status === "pending" && (
                          <button
                            type="button"
                            onClick={() => {
                              setApproveTarget(acc);
                              setApproveRole(acc.role === "manager" ? "manager" : "staff");
                            }}
                            className="inline-flex items-center gap-1 rounded-lg bg-[#36C99A]/15 px-2 py-1 text-[11px] text-[#36C99A]"
                          >
                            <Check className="h-3 w-3" />
                            Approve
                          </button>
                        )}
                        {acc.role !== "admin" && acc.status === "active" && (
                          <button
                            type="button"
                            disabled={busy}
                            onClick={() => handleAction(acc.id, "disable")}
                            className="inline-flex items-center gap-1 rounded-lg bg-rose-500/15 px-2 py-1 text-[11px] text-rose-300"
                          >
                            <Ban className="h-3 w-3" />
                            Disable
                          </button>
                        )}
                        {acc.role !== "admin" && acc.status === "disabled" && (
                          <button
                            type="button"
                            disabled={busy}
                            onClick={() => handleAction(acc.id, "enable")}
                            className="inline-flex items-center gap-1 rounded-lg bg-[#36C99A]/15 px-2 py-1 text-[11px] text-[#36C99A]"
                          >
                            <Check className="h-3 w-3" />
                            Enable
                          </button>
                        )}
                        {(acc.password_fails > 0 || acc.answer_fails > 0 || acc.lock_until > 0) && (
                          <button
                            type="button"
                            disabled={busy}
                            onClick={() => handleAction(acc.id, "unlock")}
                            className="inline-flex items-center gap-1 rounded-lg bg-amber-500/15 px-2 py-1 text-[11px] text-amber-300"
                          >
                            <Unlock className="h-3 w-3" />
                            Unlock
                          </button>
                        )}
                      </div>
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </div>
      )}

      {/* Invite Modal */}
      <Modal
        open={inviteOpen}
        title="Invite New Team Member"
        subtitle="Generates a one-time 12-character code hashed with PBKDF2-SHA256."
        onClose={() => setInviteOpen(false)}
      >
        {generatedCode ? (
          <div className="space-y-4">
            <div className="rounded-xl border border-[#36C99A]/40 bg-[#36C99A]/10 p-4 text-center">
              <div className="text-xs text-[#94A3B8]">One-Time Invitation Code (Share Privately)</div>
              <div className="mt-2 font-mono text-2xl font-bold tracking-widest text-[#36C99A]">
                {generatedCode}
              </div>
            </div>
            <div className="flex justify-end gap-2.5">
              <button
                type="button"
                onClick={() => {
                  void navigator.clipboard.writeText(generatedCode);
                  pushToast("info", "Invitation code copied.");
                }}
                className="inline-flex items-center gap-1.5 rounded-xl border border-[#263342] px-4 py-2 text-xs font-medium text-[#F1F5F9]"
              >
                <Copy className="h-3.5 w-3.5" />
                Copy Code
              </button>
              <button
                type="button"
                onClick={() => setInviteOpen(false)}
                className="rounded-xl bg-[#36C99A] px-4 py-2 text-xs font-semibold text-[#0B0F14]"
              >
                Done
              </button>
            </div>
          </div>
        ) : (
          <form onSubmit={handleInvite} className="space-y-4">
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Full Name</label>
              <input
                required
                value={inviteName}
                onChange={(e) => setInviteName(e.target.value)}
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none"
              />
            </div>
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Gmail or Mobile</label>
              <input
                required
                value={inviteIdentity}
                onChange={(e) => setInviteIdentity(e.target.value)}
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none"
              />
            </div>
            <div>
              <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Role</label>
              <select
                value={inviteRole}
                onChange={(e) => setInviteRole(e.target.value as "staff" | "manager")}
                className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none"
              >
                <option value="staff">Staff</option>
                <option value="manager">Manager</option>
              </select>
            </div>
            <div className="flex justify-end gap-2.5">
              <button
                type="button"
                onClick={() => setInviteOpen(false)}
                className="rounded-xl border border-[#263342] px-4 py-2 text-xs text-[#94A3B8]"
              >
                Cancel
              </button>
              <button
                type="submit"
                disabled={busy}
                className="rounded-xl bg-[#36C99A] px-4 py-2 text-xs font-semibold text-[#0B0F14]"
              >
                {busy ? "Inviting..." : "Generate Invite"}
              </button>
            </div>
          </form>
        )}
      </Modal>

      {/* Approve Modal */}
      <Modal
        open={Boolean(approveTarget)}
        title={approveTarget ? `Approve ${approveTarget.name}` : ""}
        subtitle="Assign Manager or Staff role before activating."
        onClose={() => setApproveTarget(null)}
      >
        {approveTarget && (
          <div className="space-y-4">
            <select
              value={approveRole}
              onChange={(e) => setApproveRole(e.target.value as "staff" | "manager")}
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9]"
            >
              <option value="staff">Staff</option>
              <option value="manager">Manager</option>
            </select>
            <div className="flex justify-end gap-2.5">
              <button
                type="button"
                onClick={() => setApproveTarget(null)}
                className="rounded-xl border border-[#263342] px-4 py-2 text-xs text-[#94A3B8]"
              >
                Cancel
              </button>
              <button
                type="button"
                disabled={busy}
                onClick={() => handleAction(approveTarget.id, "approve", approveRole)}
                className="rounded-xl bg-[#36C99A] px-4 py-2 text-xs font-semibold text-[#0B0F14]"
              >
                Approve Account
              </button>
            </div>
          </div>
        )}
      </Modal>

      {/* Rename Modal */}
      <Modal
        open={Boolean(renameTarget)}
        title={renameTarget ? `Rename ${renameTarget.id}` : ""}
        onClose={() => setRenameTarget(null)}
      >
        <form onSubmit={handleRename} className="space-y-4">
          <input
            required
            maxLength={80}
            value={renameValue}
            onChange={(e) => setRenameValue(e.target.value)}
            className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9]"
          />
          <div className="flex justify-end gap-2.5">
            <button
              type="button"
              onClick={() => setRenameTarget(null)}
              className="rounded-xl border border-[#263342] px-4 py-2 text-xs text-[#94A3B8]"
            >
              Cancel
            </button>
            <button
              type="submit"
              disabled={busy}
              className="rounded-xl bg-[#4B91FF] px-4 py-2 text-xs font-semibold text-white"
            >
              Save Name
            </button>
          </div>
        </form>
      </Modal>
    </div>
  );
}

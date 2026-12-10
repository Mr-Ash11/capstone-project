import { RefreshButton } from "../../components/RefreshButton";
import React, { useCallback, useEffect, useState } from "react";
import { UserPlus, Unlock, Check, Ban, Edit2, Copy } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useAuth } from "../../hooks/useAuth";
import { useToast } from "../../hooks/useToast";
import { canManageAccounts, permissionOptions } from "../../utils/permissions";
import type { Role, UserAccount } from "../../types/stockroom";
import { Badge } from "../../components/Badge";
import { Modal } from "../../components/Modal";
import { SkeletonTable } from "../../components/SkeletonTable";
import { ErrorState } from "../../components/ErrorState";

export function AccountsPage() {
  const { user } = useAuth();
  const { pushToast } = useToast();
  const allowed = canManageAccounts(user);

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
  const [permissionTarget, setPermissionTarget] = useState<UserAccount | null>(null);
  const [grants, setGrants] = useState(0);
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
        <h1 className="text-lg font-semibold text-ink">Admin Access Required</h1>
        <p className="mt-1 text-sm text-muted">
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

  async function savePermissions(event: React.FormEvent) {
    event.preventDefault();
    if (!permissionTarget || busy) return;
    setBusy(true);
    try {
      const res = await apiClient.patch(`/api/accounts/${encodeURIComponent(permissionTarget.id)}/permissions`, { grants });
      pushToast(res.ok ? "success" : "error", res.message);
      if (res.ok) {
        setPermissionTarget(null);
        await loadAccounts();
      }
    } catch {
      pushToast("error", "Could not update account permissions.");
    } finally {
      setBusy(false);
    }
  }

  return (
    <div className="space-y-6">
      <div className="flex flex-wrap items-center justify-between gap-4">
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-ink">Account Management</h1>
          <p className="mt-1 text-sm text-muted">
            Approve registrations, invite staff/managers, unlock locked accounts, and manage status.
          </p>
        </div>
        <div className="flex items-center gap-2.5">
          <RefreshButton onRefresh={loadAccounts} />
          <button
            type="button"
            onClick={() => {
              setGeneratedCode(null);
              setInviteName("");
              setInviteIdentity("");
              setInviteOpen(true);
            }}
            className="inline-flex items-center gap-2 rounded-xl bg-brand px-4 py-2 text-xs font-semibold text-white transition hover:brightness-110"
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
        <div className="overflow-hidden rounded-2xl border border-line bg-surface">
          <div className="overflow-x-auto">
            <table className="w-full text-left text-xs">
              <thead className="border-b border-line bg-surface text-muted">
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
              <tbody className="divide-y divide-line">
                {accounts.map((acc) => (
                  <tr key={acc.id} className="hover:bg-canvas/40">
                    <td className="px-5 py-3.5 font-mono text-accent">{acc.id}</td>
                    <td className="px-5 py-3.5 font-medium text-ink">{acc.name}</td>
                    <td className="px-5 py-3.5 font-mono text-muted">{acc.identity}</td>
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
                    <td className="px-5 py-3.5 font-mono text-muted">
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
                          className="inline-flex items-center gap-1 rounded-lg border border-line bg-canvas px-2 py-1 text-[11px] text-ink"
                        >
                          <Edit2 className="h-3 w-3" />
                          Rename
                        </button>
                        {acc.status === "active" && permissionOptions[acc.role].length > 0 && (
                          <button
                            type="button"
                            onClick={() => { setPermissionTarget(acc); setGrants(acc.permission_grants ?? 0); }}
                            className="rounded-lg border border-line bg-canvas px-2 py-1 text-[11px] text-ink"
                          >
                            Permissions
                          </button>
                        )}
                        {acc.status === "active" && acc.role !== "admin" && (
                          <button
                            type="button"
                            onClick={() => { setApproveTarget(acc); setApproveRole(acc.role === "manager" ? "manager" : "staff"); }}
                            className="rounded-lg border border-line bg-canvas px-2 py-1 text-[11px] text-ink"
                          >
                            Change role
                          </button>
                        )}
                        {acc.status === "pending" && (
                          <button
                            type="button"
                            onClick={() => {
                              setApproveTarget(acc);
                              setApproveRole(acc.role === "manager" ? "manager" : "staff");
                            }}
                            className="inline-flex items-center gap-1 rounded-lg bg-brand/15 px-2 py-1 text-[11px] text-brand"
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
                            className="inline-flex items-center gap-1 rounded-lg bg-rose-500/15 px-2 py-1 text-[11px] text-rose-700"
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
                            className="inline-flex items-center gap-1 rounded-lg bg-brand/15 px-2 py-1 text-[11px] text-brand"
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
                            className="inline-flex items-center gap-1 rounded-lg bg-amber-500/15 px-2 py-1 text-[11px] text-amber-700"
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
      <Modal open={permissionTarget !== null} title="Account permissions" subtitle={permissionTarget?.name} onClose={() => setPermissionTarget(null)}>
        {permissionTarget && (
          <form className="space-y-4" onSubmit={savePermissions}>
            {permissionOptions[permissionTarget.role].map(({ value, label }) => (
              <label key={value} className="flex items-center gap-2 text-sm">
                <input type="checkbox" className="accent-brand" checked={(grants & value) !== 0} onChange={(event) => setGrants(event.target.checked ? grants | value : grants & ~value)} />
                {label}
              </label>
            ))}
            <button type="submit" disabled={busy} className="rounded-lg bg-brand px-4 py-2 text-sm font-semibold text-white disabled:opacity-50">Save permissions</button>
          </form>
        )}
      </Modal>

      <Modal
        open={inviteOpen}
        title="Invite New Team Member"
        subtitle="Generates a one-time 12-character code hashed with PBKDF2-SHA256."
        onClose={() => setInviteOpen(false)}
      >
        {generatedCode ? (
          <div className="space-y-4">
            <div className="rounded-xl border border-brand/40 bg-brand/10 p-4 text-center">
              <div className="text-xs text-muted">One-Time Invitation Code (Share Privately)</div>
              <div className="mt-2 font-mono text-2xl font-bold tracking-widest text-brand">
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
                className="inline-flex items-center gap-1.5 rounded-xl border border-line px-4 py-2 text-xs font-medium text-ink"
              >
                <Copy className="h-3.5 w-3.5" />
                Copy Code
              </button>
              <button
                type="button"
                onClick={() => setInviteOpen(false)}
                className="rounded-xl bg-brand px-4 py-2 text-xs font-semibold text-white"
              >
                Done
              </button>
            </div>
          </div>
        ) : (
          <form onSubmit={handleInvite} className="space-y-4">
            <div>
              <label className="mb-1.5 block text-xs font-medium text-muted">Full Name</label>
              <input
                required
                value={inviteName}
                onChange={(e) => setInviteName(e.target.value)}
                className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none"
              />
            </div>
            <div>
              <label className="mb-1.5 block text-xs font-medium text-muted">Gmail or Mobile</label>
              <input
                required
                value={inviteIdentity}
                onChange={(e) => setInviteIdentity(e.target.value)}
                className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none"
              />
            </div>
            <div>
              <label className="mb-1.5 block text-xs font-medium text-muted">Role</label>
              <select
                value={inviteRole}
                onChange={(e) => setInviteRole(e.target.value as "staff" | "manager")}
                className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none"
              >
                <option value="staff">Staff</option>
                <option value="manager">Manager</option>
              </select>
            </div>
            <div className="flex justify-end gap-2.5">
              <button
                type="button"
                onClick={() => setInviteOpen(false)}
                className="rounded-xl border border-line px-4 py-2 text-xs text-muted"
              >
                Cancel
              </button>
              <button
                type="submit"
                disabled={busy}
                className="rounded-xl bg-brand px-4 py-2 text-xs font-semibold text-white"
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
        title={approveTarget?.status === "active" ? `Change role for ${approveTarget.name}` : `Approve ${approveTarget?.name ?? ""}`}
        subtitle={approveTarget?.status === "active" ? "Changing roles resets optional permission grants." : "Assign a role before activating the account."}
        onClose={() => setApproveTarget(null)}
      >
        {approveTarget && (
          <div className="space-y-4">
            <select
              value={approveRole}
              onChange={(e) => setApproveRole(e.target.value as "staff" | "manager")}
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink"
            >
              <option value="staff">Staff</option>
              <option value="manager">Manager</option>
            </select>
            <div className="flex justify-end gap-2.5">
              <button
                type="button"
                onClick={() => setApproveTarget(null)}
                className="rounded-xl border border-line px-4 py-2 text-xs text-muted"
              >
                Cancel
              </button>
              <button
                type="button"
                disabled={busy}
                onClick={() => handleAction(approveTarget.id, approveTarget.status === "active" ? "role" : "approve", approveRole)}
                className="rounded-xl bg-brand px-4 py-2 text-xs font-semibold text-white"
              >
                {approveTarget.status === "active" ? "Save role" : "Approve account"}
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
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink"
          />
          <div className="flex justify-end gap-2.5">
            <button
              type="button"
              onClick={() => setRenameTarget(null)}
              className="rounded-xl border border-line px-4 py-2 text-xs text-muted"
            >
              Cancel
            </button>
            <button
              type="submit"
              disabled={busy}
              className="rounded-xl bg-accent px-4 py-2 text-xs font-semibold text-white"
            >
              Save Name
            </button>
          </div>
        </form>
      </Modal>
    </div>
  );
}

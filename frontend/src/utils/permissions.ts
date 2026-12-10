import type { Role, UserAccount } from "../types/stockroom";

// Wire values from backend/core/accounts/permissions.h.
const productWrite = 1;
const receiveStock = 2;
const adjustStock = 4;
const deleteProduct = 8;
const recordSales = 16;
const viewReports = 32;
const manageAccounts = 64;
const editMovementNote = 128;

const defaultPermissions: Record<Role, number> = {
  admin: 255,
  manager: receiveStock | recordSales | viewReports | editMovementNote,
  staff: recordSales,
};

function permits(user: UserAccount | null | undefined, permission: number): boolean {
  return Boolean(user && ((user.permissions ?? defaultPermissions[user.role]) & permission));
}

export const canWriteProducts = (user?: UserAccount | null) => permits(user, productWrite);
export const canReceiveStock = (user?: UserAccount | null) => permits(user, receiveStock);
export const canAdjustStock = (user?: UserAccount | null) => permits(user, adjustStock);
export const canDeleteProduct = (user?: UserAccount | null) => permits(user, deleteProduct);
export const canRecordSales = (user?: UserAccount | null) => permits(user, recordSales);
export const canViewReports = (user?: UserAccount | null) => permits(user, viewReports);
export const canManageAccounts = (user?: UserAccount | null) => permits(user, manageAccounts);
export const canEditMovementNote = (user?: UserAccount | null) => permits(user, editMovementNote);

export const permissionOptions = {
  admin: [],
  manager: [
    { value: productWrite, label: "Add and edit products" },
    { value: adjustStock, label: "Apply stock adjustments" },
  ],
  staff: [{ value: receiveStock, label: "Record stock receipts" }],
} satisfies Record<Role, ReadonlyArray<{ value: number; label: string }>>;

import type { Role } from "../types/stockroom";

export function canDeleteProduct(role?: Role): boolean {
  return role === "admin" || role === "manager";
}

export function canAdjustStock(role?: Role): boolean {
  return role === "admin" || role === "manager";
}

export function canEditMovementNote(role?: Role): boolean {
  return role === "admin" || role === "manager";
}

export function canViewReports(role?: Role): boolean {
  return role === "admin" || role === "manager";
}

export function canRecordSales(role?: Role): boolean {
  return role === "admin" || role === "staff";
}

export function canManageAccounts(role?: Role): boolean {
  return role === "admin";
}

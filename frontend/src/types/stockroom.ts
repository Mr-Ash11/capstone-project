export type Role = "admin" | "manager" | "staff";
export type AccountStatus = "pending" | "active" | "disabled" | "invited";

export interface ExecutionTraceValidation {
  field: string;
  status: "PASSED" | "FAILED";
}

export interface ExecutionTrace {
  request_id: string;
  timestamp: number;
  endpoint: string;
  module: string;
  function: string;
  repository: string;
  tables: string;
  result: "SUCCESS" | "FAILED" | "PENDING";
  db_effect: string;
  validations: ExecutionTraceValidation[];
}

export interface ApiEnvelope<T = unknown> {
  ok: boolean;
  message: string;
  data?: T;
  trace?: ExecutionTrace;
}

export interface UserAccount {
  id: string;
  name: string;
  identity: string;
  role: Role;
  permissions?: number;
  permission_grants?: number;
  status: AccountStatus;
  question: number;
  password_fails: number;
  answer_fails: number;
  lock_until: number;
  created_at: number;
}

export interface Product {
  id: string;
  name: string;
  category: string;
  quantity: number;
  price_cents: number;
  active: boolean;
  low_stock: boolean;
  created_at: number;
  updated_at: number;
}

export interface OrderItem {
  product_id: string;
  product_name: string;
  quantity: number;
  price_cents: number;
}

export interface Order {
  id: string;
  status: "draft" | "completed" | "cancelled";
  user_id: string;
  created_at: number;
  total_cents: number;
  completed_at: number;
  items: OrderItem[];
}

export interface StockMovement {
  id: string;
  product_id: string;
  delta: number;
  type: "receipt" | "adjustment" | "sale";
  user_id: string;
  order_id: string;
  note: string;
  after_quantity: number;
  created_at: number;
}

export interface CategorySummary {
  category: string;
  product_count: number;
  units: number;
  value_cents: number;
}

export interface ReportSummary {
  active_products: number;
  total_units: number;
  stock_value_cents: number;
  draft_orders: number;
  completed_orders: number;
  cancelled_orders: number;
  completed_sales_cents: number;
  filtered_orders: number;
  filtered_sales_cents: number;
  filtered_movements: number;
  receipt_units: number;
  sale_units: number;
  adjustment_net_units: number;
  categories: CategorySummary[];
  low_stock: Product[];
}

export interface SecurityQuestion {
  index: number;
  text: string;
}

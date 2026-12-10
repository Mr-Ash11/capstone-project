import type { ReactNode } from "react";
import { Link } from "react-router-dom";
import { Brand } from "../components/Brand";

export function AuthLayout({ children }: { children: ReactNode }) {
  return (
    <main className="auth-layout">
      <div className="auth-main">
        <div className="auth-content">
          <div className="auth-brand"><Link to="/" aria-label="Stockroom home"><Brand /></Link></div>
          {children}
        </div>
      </div>
    </main>
  );
}

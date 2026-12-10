import { ArrowRight } from "lucide-react";
import { Link } from "react-router-dom";
import inventoryArtwork from "../assets/inventory-operations.svg";
import { Brand } from "../components/Brand";
import { useAuth } from "../hooks/useAuth";

export function HomePage() {
  const { user } = useAuth();
  const workspacePath = user ? "/dashboard" : "/login";

  return (
    <div className="home-page">
      <header className="home-header">
        <Link to="/" aria-label="Stockroom home"><Brand /></Link>
        <nav aria-label="Account">
          <Link className="action-button" to={workspacePath}>
            {user ? "Open dashboard" : "Sign in"}
          </Link>
        </nav>
      </header>
      <main className="home-hero" aria-labelledby="home-title">
        <div className="home-intro">
          <h1 id="home-title">Inventory and sales in one place</h1>
          <p>Track what’s in stock, record sales, and see which products need replenishing.</p>
          <Link className="action-button action-primary home-cta" to={workspacePath}>
            {user ? "Open dashboard" : "Sign in to Stockroom"}
            <ArrowRight size={17} aria-hidden="true" />
          </Link>
        </div>
        <img className="home-artwork" src={inventoryArtwork} alt="" width="690" height="500" />
      </main>
    </div>
  );
}

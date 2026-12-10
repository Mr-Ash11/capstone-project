import React, { useState } from "react";
import { Link, useNavigate } from "react-router-dom";
import { ArrowLeft, PlusSquare } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useToast } from "../../hooks/useToast";
import type { Product } from "../../types/stockroom";

export function AddProductPage() {
  const { pushToast } = useToast();
  const navigate = useNavigate();
  const [id, setId] = useState("");
  const [name, setName] = useState("");
  const [category, setCategory] = useState("");
  const [price, setPrice] = useState("");
  const [quantity, setQuantity] = useState("0");
  const [submitting, setSubmitting] = useState(false);

  const handleSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    setSubmitting(true);
    const res = await apiClient.post<Product>("/api/products", {
      id: id.trim(),
      name: name.trim(),
      category: category.trim(),
      price: price.trim(),
      quantity: quantity.trim() || "0",
    });
    setSubmitting(false);

    if (res.ok) {
      pushToast("success", `${res.message} (${id.trim()})`);
      navigate("/products");
    } else {
      pushToast("error", res.message);
    }
  };

  return (
    <div className="mx-auto max-w-2xl space-y-6">
      <div className="flex items-center gap-3">
        <Link
          to="/products"
          className="rounded-xl border border-line bg-surface p-2 text-muted hover:text-ink"
        >
          <ArrowLeft className="h-4 w-4" />
        </Link>
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-ink">Add New Product</h1>
          <p className="text-xs text-muted">
            Validated & persisted by <code className="text-brand">products/add_product.c</code>
          </p>
        </div>
      </div>

      <form
        onSubmit={handleSubmit}
        className="space-y-5 rounded-2xl border border-line bg-surface p-6"
      >
        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">
              Product ID (Unique SKU)
            </label>
            <input
              required
              value={id}
              onChange={(e) => setId(e.target.value)}
              placeholder="e.g. SKU-101"
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 font-mono text-sm text-ink outline-none focus:border-brand"
            />
            <p className="mt-1 text-[11px] text-muted">Letters, digits, hyphens, underscores (max 64)</p>
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">Category</label>
            <input
              required
              value={category}
              onChange={(e) => setCategory(e.target.value)}
              placeholder="e.g. Hardware"
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
            />
          </div>
        </div>

        <div>
          <label className="mb-1.5 block text-xs font-medium text-muted">Product Name</label>
          <input
            required
            value={name}
            onChange={(e) => setName(e.target.value)}
            placeholder="e.g. Wireless Barcode Scanner"
            className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 text-sm text-ink outline-none focus:border-brand"
          />
        </div>

        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">Unit Price (BDT)</label>
            <input
              required
              value={price}
              onChange={(e) => setPrice(e.target.value)}
              placeholder="e.g. 450.00"
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 font-mono text-sm text-ink outline-none focus:border-brand"
            />
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-muted">Initial Stock Quantity</label>
            <input
              required
              value={quantity}
              onChange={(e) => setQuantity(e.target.value)}
              placeholder="0"
              className="w-full rounded-xl border border-line bg-canvas px-3.5 py-2.5 font-mono text-sm text-ink outline-none focus:border-brand"
            />
          </div>
        </div>

        <div className="flex justify-end gap-3 border-t border-line pt-4">
          <Link
            to="/products"
            className="rounded-xl border border-line px-4 py-2 text-xs font-medium text-muted hover:text-ink"
          >
            Cancel
          </Link>
          <button
            type="submit"
            disabled={submitting}
            className="inline-flex items-center gap-2 rounded-xl bg-brand px-5 py-2 text-xs font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
          >
            <PlusSquare className="h-3.5 w-3.5" />
            {submitting ? "Saving..." : "Save Product"}
          </button>
        </div>
      </form>
    </div>
  );
}

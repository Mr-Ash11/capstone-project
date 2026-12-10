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
          className="rounded-xl border border-[#263342] bg-[#151E29] p-2 text-[#94A3B8] hover:text-[#F1F5F9]"
        >
          <ArrowLeft className="h-4 w-4" />
        </Link>
        <div>
          <h1 className="text-2xl font-bold tracking-tight text-[#F1F5F9]">Add New Product</h1>
          <p className="text-xs text-[#94A3B8]">
            Validated & persisted by <code className="text-[#36C99A]">products/add_product.c</code>
          </p>
        </div>
      </div>

      <form
        onSubmit={handleSubmit}
        className="space-y-5 rounded-2xl border border-[#263342] bg-[#151E29] p-6"
      >
        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">
              Product ID (Unique SKU)
            </label>
            <input
              required
              value={id}
              onChange={(e) => setId(e.target.value)}
              placeholder="e.g. SKU-101"
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 font-mono text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
            />
            <p className="mt-1 text-[11px] text-[#94A3B8]">Letters, digits, hyphens, underscores (max 64)</p>
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Category</label>
            <input
              required
              value={category}
              onChange={(e) => setCategory(e.target.value)}
              placeholder="e.g. Hardware"
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
            />
          </div>
        </div>

        <div>
          <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Product Name</label>
          <input
            required
            value={name}
            onChange={(e) => setName(e.target.value)}
            placeholder="e.g. Wireless Barcode Scanner"
            className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
          />
        </div>

        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Unit Price (BDT)</label>
            <input
              required
              value={price}
              onChange={(e) => setPrice(e.target.value)}
              placeholder="e.g. 450.00"
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 font-mono text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
            />
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Initial Stock Quantity</label>
            <input
              required
              value={quantity}
              onChange={(e) => setQuantity(e.target.value)}
              placeholder="0"
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 font-mono text-sm text-[#F1F5F9] outline-none focus:border-[#36C99A]"
            />
          </div>
        </div>

        <div className="flex justify-end gap-3 border-t border-[#263342] pt-4">
          <Link
            to="/products"
            className="rounded-xl border border-[#263342] px-4 py-2 text-xs font-medium text-[#94A3B8] hover:text-[#F1F5F9]"
          >
            Cancel
          </Link>
          <button
            type="submit"
            disabled={submitting}
            className="inline-flex items-center gap-2 rounded-xl bg-[#36C99A] px-5 py-2 text-xs font-semibold text-[#0B0F14] transition hover:brightness-110 disabled:opacity-50"
          >
            <PlusSquare className="h-3.5 w-3.5" />
            {submitting ? "Saving..." : "Save Product"}
          </button>
        </div>
      </form>
    </div>
  );
}

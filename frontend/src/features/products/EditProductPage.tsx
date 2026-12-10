import React, { useEffect, useState } from "react";
import { Link, useNavigate, useParams } from "react-router-dom";
import { ArrowLeft, Save } from "lucide-react";
import { apiClient } from "../../services/apiClient";
import { useToast } from "../../hooks/useToast";
import { formatMoneyInputFromCents } from "../../utils/format";
import type { Product } from "../../types/stockroom";
import { ErrorState } from "../../components/ErrorState";

export function EditProductPage() {
  const { id } = useParams<{ id: string }>();
  const navigate = useNavigate();
  const { pushToast } = useToast();
  const [name, setName] = useState("");
  const [category, setCategory] = useState("");
  const [price, setPrice] = useState("");
  const [quantity, setQuantity] = useState(0);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [saving, setSaving] = useState(false);

  useEffect(() => {
    if (!id) return;
    void apiClient.get<Product>(`/api/products/${encodeURIComponent(id)}`).then((res) => {
      if (res.ok && res.data) {
        setName(res.data.name);
        setCategory(res.data.category);
        setPrice(formatMoneyInputFromCents(res.data.price_cents));
        setQuantity(res.data.quantity);
      } else {
        setError(res.message);
      }
      setLoading(false);
    });
  }, [id]);

  const handleSubmit = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!id) return;
    setSaving(true);
    const res = await apiClient.patch<Product>(`/api/products/${encodeURIComponent(id)}`, {
      name: name.trim(),
      category: category.trim(),
      price: price.trim(),
    });
    setSaving(false);
    if (res.ok) {
      pushToast("success", res.message);
      navigate("/products");
    } else {
      pushToast("error", res.message);
    }
  };

  if (loading) {
    return <div className="h-64 animate-pulse rounded-2xl border border-[#263342] bg-[#151E29]" />;
  }
  if (error) return <ErrorState message={error} />;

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
          <h1 className="text-2xl font-bold tracking-tight text-[#F1F5F9]">Edit Product: {id}</h1>
          <p className="text-xs text-[#94A3B8]">
            Current stock quantity: <span className="font-mono text-[#F1F5F9]">{quantity}</span> (use
            Stock Management to change quantity)
          </p>
        </div>
      </div>

      <form
        onSubmit={handleSubmit}
        className="space-y-5 rounded-2xl border border-[#263342] bg-[#151E29] p-6"
      >
        <div>
          <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Product Name</label>
          <input
            required
            value={name}
            onChange={(e) => setName(e.target.value)}
            className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#4B91FF]"
          />
        </div>
        <div className="grid gap-4 sm:grid-cols-2">
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Category</label>
            <input
              required
              value={category}
              onChange={(e) => setCategory(e.target.value)}
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 text-sm text-[#F1F5F9] outline-none focus:border-[#4B91FF]"
            />
          </div>
          <div>
            <label className="mb-1.5 block text-xs font-medium text-[#94A3B8]">Unit Price (BDT)</label>
            <input
              required
              value={price}
              onChange={(e) => setPrice(e.target.value)}
              className="w-full rounded-xl border border-[#263342] bg-[#0B0F14] px-3.5 py-2.5 font-mono text-sm text-[#F1F5F9] outline-none focus:border-[#4B91FF]"
            />
          </div>
        </div>
        <div className="flex justify-end gap-3 border-t border-[#263342] pt-4">
          <Link
            to="/products"
            className="rounded-xl border border-[#263342] px-4 py-2 text-xs font-medium text-[#94A3B8]"
          >
            Cancel
          </Link>
          <button
            type="submit"
            disabled={saving}
            className="inline-flex items-center gap-2 rounded-xl bg-[#4B91FF] px-5 py-2 text-xs font-semibold text-white transition hover:brightness-110 disabled:opacity-50"
          >
            <Save className="h-3.5 w-3.5" />
            {saving ? "Saving..." : "Save Changes"}
          </button>
        </div>
      </form>
    </div>
  );
}

import { useEffect, useRef } from "react";
import { getSupabaseRealtimeClient } from "../services/supabaseRealtime";

/**
 * Subscribes to Supabase Realtime postgres_changes on `products`
 * (and runs an optional gentle fallback poll every 15s when Realtime keys are omitted)
 * so changes made from the Native C Terminal appear automatically on the website.
 */
export function useRealtimeSync(onChange: () => void, enabled = true): boolean {
  const cbRef = useRef(onChange);
  cbRef.current = onChange;

  const client = getSupabaseRealtimeClient();

  useEffect(() => {
    if (!enabled) return;

    if (client) {
      const channel = client
        .channel("stockroom-live-sync")
        .on(
          "postgres_changes",
          { event: "*", schema: "public", table: "products" },
          () => {
            cbRef.current();
          }
        )
        .subscribe();

      return () => {
        void client.removeChannel(channel);
      };
    }

    const timer = window.setInterval(() => {
      if (document.visibilityState === "visible") {
        cbRef.current();
      }
    }, 15000);
    return () => window.clearInterval(timer);
  }, [client, enabled]);

  return Boolean(client);
}

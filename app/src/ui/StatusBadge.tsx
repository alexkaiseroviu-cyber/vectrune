import type { Confidence, Support } from "../data/types";

type Kind = "unverified" | "estimated" | "unsupported" | "warning" | "info" | "neutral";

const KIND: Record<Kind, string> = {
  unverified: "badge badge-warning",
  estimated: "badge badge-warning",
  unsupported: "badge badge-neutral",
  warning: "badge badge-warning",
  info: "badge badge-info",
  neutral: "badge badge-neutral",
};

export function StatusBadge({ kind, children }: { kind: Kind; children: string }) {
  return <span className={KIND[kind]} role="status">{children}</span>;
}

export function supportKind(support: Support): Kind {
  if (support === "unsupported") return "unsupported";
  if (support === "estimated" || support === "partial") return "estimated";
  return "info";
}

export function confidenceLabel(c: Confidence): string {
  return c === "low" ? "Low confidence" : c === "medium" ? "Medium confidence" : "High confidence";
}

/** Display precision follows the value. Do not invent digits. */
export function formatValue(value: number, unit: string): string {
  if (!Number.isFinite(value)) return "—";
  const text = Number.isInteger(value) ? String(value) : String(Math.round(value * 100) / 100);
  return unit ? `${text} ${unit}` : text;
}

export function labelFromId(id: string): string {
  return id.replace(/_/g, " ").replace(/\b\w/g, (c) => c.toUpperCase());
}

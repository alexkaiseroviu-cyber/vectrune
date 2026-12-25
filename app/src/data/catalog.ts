import catalog from "./fm2023-catalog.json";
import type { Vehicle } from "./types";

export interface CatalogVehicle {
  vehicle_id: string;
  game_id: "FM2023";
  make: string;
  model: string;
  model_year: number;
  performance_index: number | null;
  drivetrain: "FWD" | "RWD" | "AWD";
  power_kw: number | null;
  weight_kg: number | null;
  torque_nm: number | null;
  country: string;
  division: string;
  verification_status: "community_unverified";
  source: string;
}

export const FM2023_CATALOG = catalog.vehicles as CatalogVehicle[];
export const FM2023_META = {
  count: catalog.count as number,
  source: catalog.source as string,
  notes: catalog.notes as string,
};

export const FM2023_MAKES = [...new Set(FM2023_CATALOG.map((v) => v.make))].sort();

export function toVehicle(row: CatalogVehicle): Vehicle {
  return {
    vehicle_id: row.vehicle_id,
    game_id: "FM2023",
    make: row.make,
    model: row.model,
    model_year: row.model_year,
    performance_index: row.performance_index ?? 0,
    drivetrain: row.drivetrain,
    car_class: 0,
    stock: {
      weight_kg: row.weight_kg
        ? {
            value: row.weight_kg,
            unit: "kg",
            provenance: [{
              source_id: "SRC-FM23DATA-MODELEXPORT",
              source_type: "community_submission",
              verification_status: "community_unverified",
              confidence: "low",
              notes: "Community catalog. Not second-checked.",
            }],
          }
        : undefined,
      power_w: row.power_kw
        ? {
            value: row.power_kw * 1000,
            unit: "W",
            provenance: [{
              source_id: "SRC-FM23DATA-MODELEXPORT",
              source_type: "community_submission",
              verification_status: "community_unverified",
              confidence: "low",
              notes: "Converted from community kW. May be off by 1.",
            }],
          }
        : undefined,
    },
    notes: "Community-unverified FM23Data. Not verified in-game.",
  };
}

export function brandMark(make: string): string {
  const parts = make.split(/\s+/).filter(Boolean);
  if (parts.length === 1) return parts[0].slice(0, 2).toUpperCase();
  return (parts[0][0] + parts[1][0]).toUpperCase();
}

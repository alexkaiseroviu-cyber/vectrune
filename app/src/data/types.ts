export type GameId = "FM2023" | "FH6";
export type Support = "full" | "partial" | "estimated" | "unsupported";
export type Confidence = "low" | "medium" | "high";

export interface Provenance {
  source_id: string;
  source_type: string;
  verification_status: string;
  confidence: Confidence;
  notes?: string;
}

export interface Cell {
  value: number | string | null;
  unit: string;
  provenance: Provenance[];
}

export interface Vehicle {
  vehicle_id: string;
  game_id: GameId;
  make: string;
  model: string;
  model_year: number;
  performance_index: number;
  drivetrain: "FWD" | "RWD" | "AWD";
  car_class: number;
  stock: {
    weight_kg?: Cell;
    power_w?: Cell;
    front_weight_pct?: Cell;
  };
  notes?: string;
}

export interface TuneValue {
  parameter_id: string;
  value: number;
  unit: string;
  support: Support;
  confidence: Confidence;
  methodology: string;
  limitation?: string;
}

export const OBJECTIVES = [
  { id: "circuit", label: "Circuit", available: true },
  { id: "road", label: "Road Racing", available: true },
  { id: "street", label: "Street", available: true },
  { id: "touge", label: "Hillclimb / Touge", available: true },
  { id: "oval", label: "Oval", available: false },
  { id: "drag", label: "Drag", available: true },
  { id: "drift", label: "Drift", available: true },
  { id: "rally", label: "Rally", available: false },
  { id: "rallycross", label: "Rallycross", available: false },
  { id: "offroad", label: "Cross-Country", available: false },
] as const;

export const CATEGORIES = [
  "Tires",
  "Gearing",
  "Alignment",
  "Anti-roll Bars",
  "Springs",
  "Ride Height",
  "Damping",
  "Aero",
  "Brakes",
  "Differential",
] as const;

export type Category = (typeof CATEGORIES)[number];

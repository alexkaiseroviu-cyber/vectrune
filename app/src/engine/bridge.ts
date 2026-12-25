/**
 * Engine bridge.
 *
 * Native integration path: link against vectrune_core and call the version-1 C ABI
 * (core/include/vectrune/vectrune.h) or the C++ catalog/calculation APIs.
 *
 * This browser implementation mirrors the experimental heuristics from
 * core/src/calculations.cpp. All outputs are Support.estimated / Confidence.low
 * and must not be presented as verified game values.
 *
 * No fabricated vehicle data is introduced here.
 */
import type { Category, TuneValue, Vehicle } from "../data/types";

export interface GenerateInput {
  vehicle: Vehicle;
  objective: string;
  category: Category;
}

export function generateTune(input: GenerateInput): TuneValue[] {
  const { vehicle, objective, category } = input;
  const weight = typeof vehicle.stock.weight_kg?.value === "number" ? vehicle.stock.weight_kg.value : null;
  const results: TuneValue[] = [];

  const base = (id: string, value: number, unit: string, methodology: string): TuneValue => ({
    parameter_id: id,
    value,
    unit,
    support: "estimated",
    confidence: "low",
    methodology,
    limitation: "Experimental heuristic. Not verified in-game. Ranges are community estimates.",
  });

  if (!weight) {
    return [{
      parameter_id: "unavailable",
      value: 0,
      unit: "",
      support: "unsupported",
      confidence: "low",
      methodology: "missing weight_kg",
      limitation: "Required vehicle data is missing.",
    }];
  }

  switch (category) {
    case "Tires": {
      let psi = 32;
      if (objective === "drag") psi = 28;
      else if (objective === "drift") psi = 30;
      results.push(base("tire_pressure_front", psi, "psi", "Community consensus starting pressure."));
      results.push(base("tire_pressure_rear", psi, "psi", "Community consensus starting pressure."));
      break;
    }
    case "Springs": {
      const front = Math.max(50, weight * 0.5 * 0.15);
      const rear = Math.max(50, weight * 0.5 * 0.15);
      results.push(base("spring_front", Math.round(front), "N/mm (est.)", "Mass-scaled experimental starting rate."));
      results.push(base("spring_rear", Math.round(rear), "N/mm (est.)", "Mass-scaled experimental starting rate."));
      break;
    }
    case "Anti-roll Bars": {
      let front = 20;
      let rear = 20;
      if (vehicle.drivetrain === "RWD") rear -= 2;
      if (vehicle.drivetrain === "FWD") front -= 2;
      results.push(base("arb_front", front, "abstract 1-65", "Drivetrain-biased experimental ARB."));
      results.push(base("arb_rear", rear, "abstract 1-65", "Drivetrain-biased experimental ARB."));
      break;
    }
    case "Alignment":
      results.push(base("camber_front", -1.5, "deg", "Typical community starting camber."));
      results.push(base("camber_rear", -1.0, "deg", "Typical community starting camber."));
      break;
    case "Damping":
      results.push(base("bump", 8, "abstract", "Community starting damping."));
      results.push(base("rebound", 10, "abstract", "Community starting damping."));
      break;
    case "Aero":
      results.push(base("aero_front", 50, "%", "Experimental aero split. Sources conflict."));
      results.push(base("aero_rear", 50, "%", "Experimental aero split. Sources conflict."));
      break;
    case "Differential": {
      let accel = 30;
      let decel = 20;
      if (objective === "drag") accel = 80;
      if (objective === "drift") { accel = 10; decel = 10; }
      results.push(base("diff_accel", accel, "% lock", "Objective-biased experimental lock."));
      results.push(base("diff_decel", decel, "% lock", "Objective-biased experimental lock."));
      break;
    }
    case "Brakes":
      results.push(base("brake_bias", 55, "% front", "Static bias estimate. Not verified."));
      break;
    case "Gearing":
    case "Ride Height":
      results.push({
        parameter_id: "unavailable",
        value: 0,
        unit: "",
        support: "unsupported",
        confidence: "low",
        methodology: "Required inputs (gear ratios, tire diameter, or ride-height range) are missing from the pilot dataset.",
        limitation: "Cannot generate without verified or complete configuration data.",
      });
      break;
  }
  return results;
}

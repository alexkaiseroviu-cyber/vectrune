import { describe, expect, it } from "vitest";
import { generateTune } from "./bridge";
import { PILOT_VEHICLES } from "../data/pilot";

describe("engine bridge", () => {
  it("returns estimated values for tires when weight is present", () => {
    const v = PILOT_VEHICLES[0];
    const out = generateTune({ vehicle: v, objective: "circuit", category: "Tires" });
    expect(out.length).toBeGreaterThan(0);
    expect(out[0].support).toBe("estimated");
    expect(out[0].confidence).toBe("low");
  });

  it("returns unsupported for gearing when ratios are missing", () => {
    const v = PILOT_VEHICLES[0];
    const out = generateTune({ vehicle: v, objective: "circuit", category: "Gearing" });
    expect(out[0].support).toBe("unsupported");
  });

  it("does not invent vehicles beyond the pilot set", () => {
    expect(PILOT_VEHICLES.every((v) => v.game_id === "FM2023")).toBe(true);
    expect(PILOT_VEHICLES.length).toBe(6);
  });
});

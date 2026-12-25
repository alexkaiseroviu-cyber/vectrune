import { beforeEach, describe, expect, it } from "vitest";
import { loadSessions, saveSessions, type SavedSession } from "./sessions";

const sample: SavedSession = {
  id: "ses-1",
  vehicle: {
    vehicle_id: "2020-chevrolet-corvette-stingray-coupe",
    game_id: "FM2023",
    make: "Chevrolet",
    model: "Corvette Stingray Coupe",
    model_year: 2020,
    performance_index: 678,
    drivetrain: "RWD",
    car_class: 0,
    stock: {},
  },
  objective: "circuit",
  category: "Tires",
  values: [],
  savedAt: "2026-12-23T00:00:00.000Z",
};

describe("sessions", () => {
  beforeEach(() => localStorage.clear());

  it("returns empty when nothing is stored", () => {
    expect(loadSessions()).toEqual([]);
  });

  it("round-trips a saved session", () => {
    saveSessions([sample]);
    expect(loadSessions()[0].vehicle.vehicle_id).toBe(sample.vehicle.vehicle_id);
  });
});

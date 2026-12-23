import { brandMark } from "../../data/catalog";
import type { Vehicle } from "../../data/types";

export function GaragePreview({ vehicle, tuneCount, onOpen }: { vehicle: Vehicle; tuneCount: number; onOpen: () => void }) {
  return (
    <button type="button" className="garage-card" onClick={onOpen}>
      <span className="brand-mark" aria-hidden="true">{brandMark(vehicle.make)}</span>
      <span>
        <strong>{vehicle.model_year} {vehicle.make} {vehicle.model}</strong>
        <span className="meta">{vehicle.game_id} · {vehicle.drivetrain} · PI {vehicle.performance_index}</span>
        <span className="meta">{tuneCount} saved tune{tuneCount === 1 ? "" : "s"}</span>
      </span>
    </button>
  );
}

import type { SavedSession } from "../../data/sessions";

export function ContinueCard({ session, onResume }: { session: SavedSession; onResume: () => void }) {
  const v = session.vehicle;
  return (
    <button type="button" className="continue-card" onClick={onResume}>
      <strong>{v.model_year} {v.make} {v.model}</strong>
      <span className="meta">
        {v.game_id} · {v.drivetrain} · PI {v.performance_index} · {session.objective}
      </span>
      <span className="meta">{new Date(session.savedAt).toLocaleString()}</span>
      <span className="resume">Resume</span>
    </button>
  );
}

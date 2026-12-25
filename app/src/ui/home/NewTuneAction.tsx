export function NewTuneAction({ onClick }: { onClick: () => void }) {
  return (
    <button type="button" className="new-tune" onClick={onClick}>
      <span className="new-tune-kicker">Primary</span>
      <strong>New tune</strong>
      <span>Configure a vehicle and generate a tuning setup.</span>
    </button>
  );
}

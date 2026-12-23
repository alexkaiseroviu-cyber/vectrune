export function SectionHeader({ title, action, onAction }: { title: string; action?: string; onAction?: () => void }) {
  return (
    <div className="section-header">
      <h2>{title}</h2>
      {action && onAction && (
        <button type="button" className="text-btn" onClick={onAction}>{action}</button>
      )}
    </div>
  );
}

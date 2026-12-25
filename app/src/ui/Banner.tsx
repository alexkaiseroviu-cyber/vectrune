export function Banner({ tone, children }: { tone: "warning" | "info"; children: string }) {
  return (
    <div className={`banner banner-${tone}`} role="status">
      {children}
    </div>
  );
}

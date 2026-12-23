import { formatValue, labelFromId } from "./format";
import { StatusBadge, confidenceLabel, supportKind } from "./StatusBadge";
import type { TuneValue } from "../data/types";

export function ValueReadout({ row }: { row: TuneValue }) {
  const unavailable = row.support === "unsupported";
  return (
    <div className="tune-row">
      <div className="tune-row-head">
        <span className="tune-label">{labelFromId(row.parameter_id)}</span>
        <StatusBadge kind={supportKind(row.support)}>{row.support}</StatusBadge>
      </div>
      <div className="tune-value" aria-label={labelFromId(row.parameter_id)}>
        {unavailable ? <span className="unavailable">Unavailable</span> : <span className="readout">{formatValue(row.value, row.unit)}</span>}
      </div>
      <div className="tune-meta">
        <span>{confidenceLabel(row.confidence)}</span>
        <span className="dot" aria-hidden="true">·</span>
        <span>{row.methodology}</span>
      </div>
      {row.limitation && <p className="tune-limit">{row.limitation}</p>}
    </div>
  );
}

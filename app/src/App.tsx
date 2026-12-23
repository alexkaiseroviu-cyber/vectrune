import { useEffect, useId, useMemo, useRef, useState } from "react";
import { FM2023_CATALOG, FM2023_MAKES, FM2023_META, brandMark, toVehicle } from "./data/catalog";
import { CATEGORIES, OBJECTIVES, type Category, type GameId, type TuneValue, type Vehicle } from "./data/types";
import { generateTune } from "./engine/bridge";
import "./styles/app.css";

type Tab = "garage" | "tune" | "saved" | "compare" | "settings";

export default function App() {
  const [tab, setTab] = useState<Tab>("tune");
  const [game, setGame] = useState<GameId>("FM2023");
  const [vehicle, setVehicle] = useState<Vehicle | null>(null);
  const [objective, setObjective] = useState("circuit");
  const [category, setCategory] = useState<Category>("Tires");
  const [sheetOpen, setSheetOpen] = useState(false);
  const [query, setQuery] = useState("");
  const [brand, setBrand] = useState("");
  const [modelName, setModelName] = useState("");
  const [year, setYear] = useState<number | "">("");
  const [results, setResults] = useState<TuneValue[] | null>(null);
  const [generating, setGenerating] = useState(false);
  const [saved, setSaved] = useState<{ vehicle: Vehicle; values: TuneValue[] }[]>([]);

  const searchId = useId();
  const dialogTitleId = useId();
  const closeBtnRef = useRef<HTMLButtonElement>(null);

  const vehicles = useMemo(
    () => (game === "FM2023" ? FM2023_CATALOG : []),
    [game]
  );
  const modelsForBrand = useMemo(
    () => [...new Set(vehicles.filter((v) => v.make === brand).map((v) => v.model))].sort(),
    [vehicles, brand]
  );
  const yearsForModel = useMemo(
    () => vehicles.filter((v) => v.make === brand && v.model === modelName).map((v) => v.model_year).sort(),
    [vehicles, brand, modelName]
  );

  const filtered = useMemo(() => {
    const q = query.toLowerCase();
    return vehicles.filter(
      (v) =>
        v.make.toLowerCase().includes(q) ||
        v.model.toLowerCase().includes(q) ||
        String(v.model_year).includes(q)
    );
  }, [vehicles, query]);

  useEffect(() => {
    if (!sheetOpen) return;
    const prev = document.activeElement as HTMLElement | null;
    closeBtnRef.current?.focus();
    function onKey(e: KeyboardEvent) {
      if (e.key === "Escape") setSheetOpen(false);
    }
    document.addEventListener("keydown", onKey);
    return () => {
      document.removeEventListener("keydown", onKey);
      prev?.focus();
    };
  }, [sheetOpen]);

  function onGenerate() {
    if (!vehicle) return;
    setGenerating(true);
    setTimeout(() => {
      const out = generateTune({ vehicle, objective, category });
      setResults(out);
      setGenerating(false);
      setTab("tune");
    }, 180);
  }

  function saveCurrent() {
    if (vehicle && results) setSaved((s) => [...s, { vehicle, values: results }]);
  }

  return (
    <div className="app">
      <a href="#main" className="skip-link">Skip to content</a>

      <header className="header">
        <div>
          <h1>Vectrune</h1>
          <div className="sub">Tuning workspace</div>
        </div>
      </header>

      <div className="game-selector" role="tablist" aria-label="Game">
        <button
          role="tab"
          aria-selected={game === "FM2023"}
          className={game === "FM2023" ? "active" : ""}
          onClick={() => setGame("FM2023")}
        >
          Forza Motorsport (2023)
        </button>
        <button
          role="tab"
          aria-selected={false}
          disabled
          title="No verified FH6 data"
        >
          Forza Horizon 6
        </button>
      </div>

      <main id="main" className="workspace" tabIndex={-1}>
        {tab === "tune" && (
          <>
            <div className="vehicle-row">
              <div className="card picker">
                <div className="picker-head">
                  <span className="brand-mark" aria-hidden="true">{brand ? brandMark(brand) : "—"}</span>
                  <div>
                    <strong>Vehicle</strong>
                    <div className="meta">
                      {game === "FM2023"
                        ? `${FM2023_META.count} community-unverified FM2023 models`
                        : "FH6 catalog not imported — no complete permitted dump"}
                    </div>
                  </div>
                </div>
                <label>
                  Brand / make
                  <select
                    value={brand}
                    disabled={game !== "FM2023"}
                    onChange={(e) => {
                      setBrand(e.target.value);
                      setModelName("");
                      setYear("");
                      setVehicle(null);
                      setResults(null);
                    }}
                  >
                    <option value="">Select brand</option>
                    {FM2023_MAKES.map((m) => (
                      <option key={m} value={m}>{m}</option>
                    ))}
                  </select>
                </label>
                <label>
                  Model
                  <select
                    value={modelName}
                    disabled={!brand}
                    onChange={(e) => {
                      setModelName(e.target.value);
                      setYear("");
                      setVehicle(null);
                      setResults(null);
                    }}
                  >
                    <option value="">Select model</option>
                    {modelsForBrand.map((m) => (
                      <option key={m} value={m}>{m}</option>
                    ))}
                  </select>
                </label>
                <label>
                  Year
                  <select
                    value={year}
                    disabled={!modelName}
                    onChange={(e) => {
                      const y = Number(e.target.value);
                      setYear(y);
                      const row = vehicles.find((v) => v.make === brand && v.model === modelName && v.model_year === y);
                      setVehicle(row ? toVehicle(row) : null);
                      setResults(null);
                    }}
                  >
                    <option value="">Select year</option>
                    {yearsForModel.map((y) => (
                      <option key={y} value={y}>{y}</option>
                    ))}
                  </select>
                </label>
                {vehicle && (
                  <div className="meta">
                    {vehicle.drivetrain} · PI {vehicle.performance_index}
                    <span className="badge" role="status">community unverified</span>
                  </div>
                )}
                <p className="note">Brand mark is a generated monogram, not an official logo.</p>
              </div>
            </div>

            <div className="objective-row" role="group" aria-label="Objective">
              <div className="objectives">
                {OBJECTIVES.map((o) => (
                  <button
                    key={o.id}
                    className={objective === o.id ? "active" : ""}
                    aria-pressed={objective === o.id}
                    onClick={() => setObjective(o.id)}
                  >
                    {o.label}
                  </button>
                ))}
              </div>
            </div>

            <div className="categories" role="tablist" aria-label="Category">
              {CATEGORIES.map((c) => (
                <button
                  key={c}
                  role="tab"
                  aria-selected={category === c}
                  className={category === c ? "active" : ""}
                  onClick={() => setCategory(c)}
                >
                  {c}
                </button>
              ))}
            </div>

            <div className="panel" role="tabpanel">
              {results ? (
                results.map((r) => (
                  <div key={r.key} className="param">
                    <div className="param-head">
                      <strong>{r.label}</strong>
                      <span className="badge" role="status">{r.support}</span>
                    </div>
                    <div className="param-controls">
                      <input
                        type="range"
                        min={r.min}
                        max={r.max}
                        step={r.step}
                        value={r.value}
                        aria-label={r.label}
                        readOnly
                      />
                      <input
                        type="number"
                        value={r.value}
                        aria-label={`${r.label} value`}
                        readOnly
                      />
                    </div>
                    <div className="note">{r.note}</div>
                  </div>
                ))
              ) : (
                <p className="meta">Generate a tune to see estimated values. All results are experimental.</p>
              )}
            </div>

            <div className="generate">
              <button
                onClick={onGenerate}
                disabled={!vehicle || generating}
                aria-busy={generating}
              >
                {generating ? "Generating…" : "Generate Tune"}
              </button>
            </div>
          </>
        )}

        {tab === "garage" && (
          <div className="garage">
            <h2>Garage</h2>
            <p className="meta">Pilot vehicles only. All community unverified.</p>
          </div>
        )}

        {tab === "saved" && (
          <div className="saved">
            <h2>Saved</h2>
            {saved.length === 0 ? (
              <p className="meta">No saved results.</p>
            ) : (
              saved.map((s, i) => (
                <div key={i} className="card">
                  <strong>{s.vehicle.model_year} {s.vehicle.make} {s.vehicle.model}</strong>
                  <div className="meta">{s.values.length} values · estimated</div>
                </div>
              ))
            )}
            {results && vehicle && (
              <button onClick={saveCurrent} style={{ marginTop: 12 }}>
                Save current result
              </button>
            )}
          </div>
        )}

        {tab === "compare" && (
          <div className="compare">
            <h2>Compare</h2>
            <p className="meta">No baseline or measured results available. Comparison requires real-game records.</p>
          </div>
        )}

        {tab === "settings" && (
          <div className="settings">
            <h2>Settings</h2>
            <div className="card">
              <div>Units: Metric</div>
              <div className="meta">Engine: C++17 core via C ABI (native). Browser bridge is experimental heuristic mirror.</div>
              <div className="meta">iOS / Android builds: not verified in this environment.</div>
            </div>
          </div>
        )}
      </main>

      <nav className="bottom-nav" aria-label="Primary">
        {(["garage", "tune", "saved", "compare", "settings"] as Tab[]).map((t) => (
          <button
            key={t}
            className={tab === t ? "active" : ""}
            aria-current={tab === t ? "page" : undefined}
            onClick={() => setTab(t)}
          >
            {t}
          </button>
        ))}
      </nav>

      {sheetOpen && (
        <div
          className="sheet"
          role="dialog"
          aria-modal="true"
          aria-labelledby={dialogTitleId}
          onClick={() => setSheetOpen(false)}
        >
          <div className="sheet-body" onClick={(e) => e.stopPropagation()}>
            <div className="sheet-header">
              <strong id={dialogTitleId}>Select vehicle</strong>
              <button ref={closeBtnRef} onClick={() => setSheetOpen(false)}>
                Close
              </button>
            </div>
            <div className="sheet-search">
              <label htmlFor={searchId} className="sr-only">Search vehicles</label>
              <input
                id={searchId}
                placeholder="Search make, model, year"
                value={query}
                onChange={(e) => setQuery(e.target.value)}
              />
            </div>
            <div className="sheet-list" role="listbox" aria-label="Vehicles">
              {filtered.length === 0 && (
                <div style={{ padding: 16 }} className="meta">No matches.</div>
              )}
              {filtered.map((v) => (
                <button
                  key={v.vehicle_id}
                  role="option"
                  aria-selected={vehicle?.vehicle_id === v.vehicle_id}
                  className={vehicle?.vehicle_id === v.vehicle_id ? "selected" : ""}
                  onClick={() => {
                    setVehicle(toVehicle(v));
                    setBrand(v.make);
                    setModelName(v.model);
                    setYear(v.model_year);
                    setResults(null);
                    setSheetOpen(false);
                  }}
                >
                  <div>{v.model_year} {v.make} {v.model}</div>
                  <div className="meta">{v.drivetrain} · PI {v.performance_index} · community unverified</div>
                </button>
              ))}
            </div>
          </div>
        </div>
      )}
    </div>
  );
}

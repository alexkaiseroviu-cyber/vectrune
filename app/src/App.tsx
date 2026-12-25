import { useEffect, useId, useMemo, useRef, useState } from "react";
import { FM2023_CATALOG, FM2023_MAKES, FM2023_META, brandMark, toVehicle } from "./data/catalog";
import type { CatalogVehicle } from "./data/catalog";
import { loadSessions, newSessionId, saveSessions, type SavedSession } from "./data/sessions";
import { CATEGORIES, OBJECTIVES, type Category, type GameId, type TuneValue, type Vehicle } from "./data/types";
import { generateTune } from "./engine/bridge";
import { Banner } from "./ui/Banner";
import { EmptyState } from "./ui/EmptyState";
import { ContinueCard } from "./ui/home/ContinueCard";
import { GaragePreview } from "./ui/home/GaragePreview";
import { NewTuneAction } from "./ui/home/NewTuneAction";
import { SectionHeader } from "./ui/home/SectionHeader";
import { StatusBadge } from "./ui/StatusBadge";
import { ValueReadout } from "./ui/ValueReadout";
import "./styles/app.css";

type Tab = "home" | "garage" | "tune" | "library" | "settings" | "compare";

export default function App() {
  const [tab, setTab] = useState<Tab>("home");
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
  const [sessions, setSessions] = useState<SavedSession[]>([]);
  const [ready, setReady] = useState(false);
  const [loadError, setLoadError] = useState(false);

  const searchId = useId();
  const dialogTitleId = useId();
  const closeBtnRef = useRef<HTMLButtonElement>(null);

  useEffect(() => {
    try {
      setSessions(loadSessions());
    } catch {
      setLoadError(true);
    } finally {
      setReady(true);
    }
  }, []);

  useEffect(() => {
    if (ready) saveSessions(sessions);
  }, [sessions, ready]);

  const vehicles = useMemo(() => (game === "FM2023" ? FM2023_CATALOG : []), [game]);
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
      (v) => v.make.toLowerCase().includes(q) || v.model.toLowerCase().includes(q) || String(v.model_year).includes(q)
    );
  }, [vehicles, query]);

  const garageVehicles = useMemo(() => {
    const map = new Map<string, { vehicle: Vehicle; count: number }>();
    for (const s of sessions) {
      const cur = map.get(s.vehicle.vehicle_id);
      map.set(s.vehicle.vehicle_id, { vehicle: s.vehicle, count: (cur?.count ?? 0) + 1 });
    }
    return [...map.values()];
  }, [sessions]);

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

  function startNewTune() {
    setVehicle(null);
    setBrand("");
    setModelName("");
    setYear("");
    setResults(null);
    setObjective("circuit");
    setCategory("Tires");
    setTab("tune");
  }

  function resume(session: SavedSession) {
    setVehicle(session.vehicle);
    setBrand(session.vehicle.make);
    setModelName(session.vehicle.model);
    setYear(session.vehicle.model_year);
    setObjective(session.objective);
    setCategory(session.category);
    setResults(session.values);
    setTab("tune");
  }

  function onGenerate() {
    if (!vehicle) return;
    setGenerating(true);
    setTimeout(() => {
      setResults(generateTune({ vehicle, objective, category }));
      setGenerating(false);
      setTab("tune");
    }, 120);
  }

  function saveCurrent() {
    if (!vehicle || !results) return;
    const session: SavedSession = {
      id: newSessionId(),
      vehicle,
      objective,
      category,
      values: results,
      savedAt: new Date().toISOString(),
    };
    setSessions((s) => [session, ...s]);
    setTab("library");
  }

  function pick(row: CatalogVehicle) {
    setVehicle(toVehicle(row));
    setBrand(row.make);
    setModelName(row.model);
    setYear(row.model_year);
    setResults(null);
    setSheetOpen(false);
  }

  const nav: Tab[] = ["home", "garage", "tune", "library", "settings"];

  return (
    <div className="app">
      <a href="#main" className="skip-link">Skip to content</a>

      <header className="header">
        <div>
          <h1>Vectrune</h1>
          <div className="sub">Vehicle tuning engine</div>
        </div>
        <button type="button" className="text-btn" onClick={() => setTab("settings")}>Settings</button>
      </header>

      <main id="main" className="workspace" tabIndex={-1}>
        {tab === "home" && (
          <div className="page home">
            {!ready && <p className="meta">Loading saved sessions…</p>}
            {loadError && <Banner tone="warning">Saved sessions could not be read. Starting empty.</Banner>}
            <NewTuneAction onClick={startNewTune} />

            <SectionHeader title="Continue" />
            {sessions.length === 0 ? (
              <EmptyState title="No sessions" body="Your tuning sessions will appear here." />
            ) : (
              <ContinueCard session={sessions[0]} onResume={() => resume(sessions[0])} />
            )}

            <SectionHeader title="My garage" action="View garage" onAction={() => setTab("garage")} />
            {garageVehicles.length === 0 ? (
              <EmptyState title="Garage is empty" body="Saved vehicles appear after you save a tune." />
            ) : (
              garageVehicles.slice(0, 3).map((g) => (
                <GaragePreview key={g.vehicle.vehicle_id} vehicle={g.vehicle} tuneCount={g.count} onOpen={() => setTab("garage")} />
              ))
            )}

            <SectionHeader title="Recent tunes" action="Library" onAction={() => setTab("library")} />
            {sessions.length === 0 ? (
              <EmptyState title="No recent tunes" body="Generate and save a tune to see it here." />
            ) : (
              sessions.slice(0, 3).map((s) => (
                <ContinueCard key={s.id} session={s} onResume={() => resume(s)} />
              ))
            )}

            <SectionHeader title="Quick access" />
            <div className="quick-access">
              <button type="button" onClick={() => setTab("garage")}>Garage</button>
              <button type="button" onClick={() => setTab("library")}>Library</button>
              <button type="button" onClick={() => setTab("compare")}>Compare</button>
              <button type="button" onClick={() => setTab("tune")}>Tuning</button>
            </div>
          </div>
        )}

        {tab === "tune" && (
          <>
            <div className="game-selector" role="group" aria-label="Game">
              <button type="button" className={game === "FM2023" ? "active" : ""} aria-pressed={game === "FM2023"} onClick={() => setGame("FM2023")}>Motorsport</button>
              <button type="button" className={game === "FH6" ? "active" : ""} aria-pressed={game === "FH6"} onClick={() => setGame("FH6")} disabled title="No complete permitted FH6 catalog">Horizon 6</button>
            </div>
            <Banner tone="warning">Experimental heuristics only. Not an optimal or verified tune.</Banner>
            <div className="card picker">
              <div className="picker-head">
                <span className="brand-mark" aria-hidden="true">{brand ? brandMark(brand) : "—"}</span>
                <div>
                  <strong>Vehicle</strong>
                  <p className="meta">{game === "FM2023" ? `${FM2023_META.count} community-unverified FM2023 models` : "FH6 catalog not imported"}</p>
                </div>
              </div>
              <label>Brand / make
                <select value={brand} disabled={game !== "FM2023"} onChange={(e) => { setBrand(e.target.value); setModelName(""); setYear(""); setVehicle(null); setResults(null); }}>
                  <option value="">Select brand</option>
                  {FM2023_MAKES.map((m) => <option key={m} value={m}>{m}</option>)}
                </select>
              </label>
              <label>Model
                <select value={modelName} disabled={!brand} onChange={(e) => { setModelName(e.target.value); setYear(""); setVehicle(null); setResults(null); }}>
                  <option value="">Select model</option>
                  {modelsForBrand.map((m) => <option key={m} value={m}>{m}</option>)}
                </select>
              </label>
              <label>Year
                <select value={year} disabled={!modelName} onChange={(e) => {
                  const y = Number(e.target.value);
                  setYear(y);
                  const row = vehicles.find((v) => v.make === brand && v.model === modelName && v.model_year === y);
                  setVehicle(row ? toVehicle(row) : null);
                  setResults(null);
                }}>
                  <option value="">Select year</option>
                  {yearsForModel.map((y) => <option key={y} value={y}>{y}</option>)}
                </select>
              </label>
              {vehicle && <p className="meta">{vehicle.drivetrain} · PI {vehicle.performance_index}<StatusBadge kind="warning">community unverified</StatusBadge></p>}
              <p className="note">Brand mark is a generated monogram, not an official logo.</p>
            </div>
            <div className="objectives" role="group" aria-label="Objective">
              {OBJECTIVES.map((o) => (
                <button key={o.id} type="button" className={objective === o.id ? "active" : ""} aria-pressed={objective === o.id} disabled={!o.available} onClick={() => setObjective(o.id)}>{o.label}</button>
              ))}
            </div>
            <div className="categories" role="tablist" aria-label="Category">
              {CATEGORIES.map((c) => (
                <button key={c} type="button" role="tab" aria-selected={category === c} className={category === c ? "active" : ""} onClick={() => setCategory(c)}>{c}</button>
              ))}
            </div>
            <section className="panel" role="tabpanel" aria-label={`${category} results`}>
              {results ? results.map((r) => <ValueReadout key={r.parameter_id} row={r} />) : <EmptyState title="No tune yet" body="Select a vehicle and generate. All results are experimental." />}
            </section>
            {vehicle && results && <button type="button" className="btn" onClick={saveCurrent}>Save this tune</button>}
          </>
        )}

        {tab === "garage" && (
          <div className="page">
            <h2>Garage</h2>
            <p className="meta">Vehicles with a saved tune. Catalog selection is not a saved garage.</p>
            {garageVehicles.length === 0 ? (
              <EmptyState title="No saved vehicles" body="Save a tune to add a vehicle here." />
            ) : (
              garageVehicles.map((g) => (
                <GaragePreview key={g.vehicle.vehicle_id} vehicle={g.vehicle} tuneCount={g.count} onOpen={() => setTab("library")} />
              ))
            )}
          </div>
        )}

        {tab === "library" && (
          <div className="page">
            <h2>Library</h2>
            {sessions.length === 0 ? (
              <EmptyState title="No saved tunes" body="Generate a tune, then save it." />
            ) : (
              sessions.map((s) => <ContinueCard key={s.id} session={s} onResume={() => resume(s)} />)
            )}
          </div>
        )}

        {tab === "compare" && (
          <div className="page">
            <h2>Compare</h2>
            <Banner tone="info">No measured baseline. Impact direction is unavailable.</Banner>
            {results ? (
              <>
                <div className="compare-row" aria-hidden="true"><span>Parameter</span><span>Baseline</span><span>Proposed</span><span>Delta</span></div>
                {results.map((r) => (
                  <div className="compare-row" key={r.parameter_id}>
                    <span>{r.parameter_id.replace(/_/g, " ")}</span>
                    <span>—</span>
                    <span>{r.support === "unsupported" ? "Unavailable" : `${r.value} ${r.unit}`}</span>
                    <span className="delta-unknown">Unknown</span>
                  </div>
                ))}
              </>
            ) : (
              <EmptyState title="Nothing to compare" body="Generate a tune first. Deltas stay unknown until a measured baseline exists." />
            )}
          </div>
        )}

        {tab === "settings" && (
          <div className="page">
            <h2>Settings</h2>
            <div className="card">
              <div>Units: Metric</div>
              <p className="meta">Sessions are stored in this browser only.</p>
              <p className="meta">Engine: C++17 core via C ABI. Browser results are experimental.</p>
              <p className="meta">iOS / Android builds: not verified.</p>
              <p className="meta">Source: {FM2023_META.source}</p>
            </div>
          </div>
        )}
      </main>

      {tab === "tune" && (
        <div className="generate">
          <button type="button" onClick={onGenerate} disabled={!vehicle || generating}>{generating ? "Generating…" : "Generate"}</button>
        </div>
      )}

      <nav className="bottom-nav" aria-label="Primary">
        {nav.map((t) => (
          <button key={t} type="button" className={tab === t ? "active" : ""} aria-current={tab === t ? "page" : undefined} onClick={() => setTab(t)}>
            {t === "tune" ? "Tuning" : t}
          </button>
        ))}
      </nav>

      {sheetOpen && (
        <div className="sheet" role="dialog" aria-modal="true" aria-labelledby={dialogTitleId} onClick={() => setSheetOpen(false)}>
          <div className="sheet-body" onClick={(e) => e.stopPropagation()}>
            <div className="sheet-header">
              <strong id={dialogTitleId}>Select vehicle</strong>
              <button type="button" ref={closeBtnRef} onClick={() => setSheetOpen(false)}>Close</button>
            </div>
            <div className="sheet-search">
              <label htmlFor={searchId} className="sr-only">Search vehicles</label>
              <input id={searchId} placeholder="Search make, model, year" value={query} onChange={(e) => setQuery(e.target.value)} />
            </div>
            <div className="sheet-list" role="listbox" aria-label="Vehicles">
              {filtered.length === 0 && <div style={{ padding: 16 }} className="meta">No matches.</div>}
              {filtered.map((v) => (
                <button key={v.vehicle_id} type="button" role="option" aria-selected={vehicle?.vehicle_id === v.vehicle_id} className={vehicle?.vehicle_id === v.vehicle_id ? "selected" : ""} onClick={() => pick(v)}>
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

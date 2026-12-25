import type { Category, TuneValue, Vehicle } from "./types";

const KEY = "vectrune.sessions.v1";

export interface SavedSession {
  id: string;
  vehicle: Vehicle;
  objective: string;
  category: Category;
  values: TuneValue[];
  savedAt: string;
}

export function loadSessions(): SavedSession[] {
  try {
    const raw = localStorage.getItem(KEY);
    if (!raw) return [];
    const parsed = JSON.parse(raw) as SavedSession[];
    return Array.isArray(parsed) ? parsed : [];
  } catch {
    return [];
  }
}

export function saveSessions(sessions: SavedSession[]): void {
  localStorage.setItem(KEY, JSON.stringify(sessions));
}

export function newSessionId(): string {
  return `ses-${Date.now().toString(36)}-${Math.random().toString(36).slice(2, 7)}`;
}

import {
  profileOptions,
  type ProfileDefinition,
  type ProfileOption,
  type Reading,
  type ThermoEvent,
  type WithId,
} from '@thermo/contract';
import { useEffect, useMemo, useState } from 'react';

import type { RepositoryProblem, Session } from '@/services/thermo-repository';

import { useRepository } from './repository-context';

export type SessionState = { status: 'loading' } | { status: 'signedOut' } | { status: 'signedIn'; session: Session };

export function useSession(): SessionState {
  const repository = useRepository();
  const [state, setState] = useState<SessionState>({ status: 'loading' });
  useEffect(
    () =>
      repository.watchSession((session) =>
        setState(session ? { status: 'signedIn', session } : { status: 'signedOut' }),
      ),
    [repository],
  );
  return state;
}

export function useCurrentReading(): Reading | null {
  const repository = useRepository();
  const [reading, setReading] = useState<Reading | null>(null);
  useEffect(() => repository.watchCurrent(setReading), [repository]);
  return reading;
}

const HISTORY_WINDOW_TICK_MS = 30_000;

export interface HistoryWindow {
  readings: WithId<Reading>[];
  startMs: number;
  endMs: number;
}

export function useHistory(windowMs: number): HistoryWindow {
  const repository = useRepository();
  const now = useNow(HISTORY_WINDOW_TICK_MS);
  const [loaded, setLoaded] = useState<{ windowMs: number; readings: WithId<Reading>[] }>({
    windowMs,
    readings: [],
  });
  useEffect(
    () => repository.watchHistory(Date.now() - windowMs, (readings) => setLoaded({ windowMs, readings })),
    [repository, windowMs],
  );
  const startMs = now - windowMs;
  const visible = useMemo(
    () =>
      loaded.windowMs === windowMs
        ? loaded.readings.filter((reading) => reading.ts >= startMs).sort((a, b) => a.ts - b.ts)
        : [],
    [loaded, windowMs, startMs],
  );
  return { readings: visible, startMs, endMs: now };
}

export function useRepositoryProblem(): RepositoryProblem | null {
  const repository = useRepository();
  const [problem, setProblem] = useState<RepositoryProblem | null>(null);
  useEffect(() => repository.watchProblem(setProblem), [repository]);
  return problem;
}

export function useProfiles(): { custom: WithId<ProfileDefinition>[]; options: ProfileOption[] } {
  const repository = useRepository();
  const [custom, setCustom] = useState<WithId<ProfileDefinition>[]>([]);
  useEffect(() => repository.watchProfiles(setCustom), [repository]);
  const options = useMemo(() => profileOptions(custom), [custom]);
  return { custom, options };
}

export function useProfileNames(): Record<string, string> {
  const { options } = useProfiles();
  return useMemo(() => Object.fromEntries(options.map((option) => [option.id, option.name])), [options]);
}

export function useEvents(limit: number): WithId<ThermoEvent>[] {
  const repository = useRepository();
  const [events, setEvents] = useState<WithId<ThermoEvent>[]>([]);
  useEffect(() => repository.watchEvents(limit, setEvents), [repository, limit]);
  return events;
}

export function useNow(intervalMs = 1_000): number {
  const [now, setNow] = useState(() => Date.now());
  useEffect(() => {
    const timer = setInterval(() => setNow(Date.now()), intervalMs);
    return () => clearInterval(timer);
  }, [intervalMs]);
  return now;
}

import type { Reading, ThermoEvent, WithId } from '@thermo/contract';
import { useEffect, useState } from 'react';

import type { Session } from '@/services/thermo-repository';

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

export function useHistory(limit: number): WithId<Reading>[] {
  const repository = useRepository();
  const [readings, setReadings] = useState<WithId<Reading>[]>([]);
  useEffect(() => repository.watchHistory(limit, setReadings), [repository, limit]);
  return readings;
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

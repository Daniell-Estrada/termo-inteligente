import {
  COMMAND_CONFIRMATION_TIMEOUT_MS,
  confirmsCommand,
  type CommandProfile,
  type CommandType,
} from '@thermo/contract';
import { useCallback, useEffect, useRef, useState } from 'react';

import { useRepository } from './repository-context';

export type CommandPhase = 'idle' | 'sending' | 'waiting' | 'done' | 'failed';

export interface CommandState {
  phase: CommandPhase;
  command: CommandType | null;
}

const RESULT_VISIBLE_MS = 2_500;
const RECENT_EVENTS = 20;

export function useCommand() {
  const repository = useRepository();
  const [state, setState] = useState<CommandState>({ phase: 'idle', command: null });
  const cleanup = useRef<() => void>(() => undefined);
  const mounted = useRef(true);

  useEffect(() => {
    mounted.current = true;
    return () => {
      mounted.current = false;
      cleanup.current();
    };
  }, []);

  const send = useCallback(
    async (command: CommandType, profile?: CommandProfile) => {
      cleanup.current();
      if (!mounted.current) return;
      setState({ phase: 'sending', command });

      let settled = false;
      let unsubscribe: () => void = () => undefined;
      let timeout: ReturnType<typeof setTimeout> | undefined;
      let reset: ReturnType<typeof setTimeout> | undefined;
      const stop = () => {
        settled = true;
        if (timeout) clearTimeout(timeout);
        unsubscribe();
      };
      cleanup.current = () => {
        stop();
        if (reset) clearTimeout(reset);
      };
      const finish = (phase: 'done' | 'failed') => {
        if (settled) return;
        stop();
        if (!mounted.current) return;
        setState({ phase, command });
        reset = setTimeout(() => setState({ phase: 'idle', command: null }), RESULT_VISIBLE_MS);
      };

      const knownIds = new Set<string>();
      let sentAt: number | null = null;
      let baselineTaken = false;
      unsubscribe = repository.watchEvents(RECENT_EVENTS, (events) => {
        if (settled) return;
        if (!baselineTaken) {
          events.forEach((event) => knownIds.add(event.id));
          baselineTaken = true;
          return;
        }
        const fresh = events.filter((event) => !knownIds.has(event.id));
        if (sentAt !== null && fresh.some((event) => confirmsCommand(event, command, sentAt as number, profile?.id))) {
          finish('done');
        }
        events.forEach((event) => knownIds.add(event.id));
      });

      try {
        sentAt = Date.now();
        await repository.sendCommand(command, profile);
      } catch {
        finish('failed');
        return;
      }
      if (settled) return;
      if (mounted.current) setState({ phase: 'waiting', command });
      timeout = setTimeout(() => finish('failed'), COMMAND_CONFIRMATION_TIMEOUT_MS);
    },
    [repository],
  );

  return { state, send, busy: state.phase === 'sending' || state.phase === 'waiting' };
}

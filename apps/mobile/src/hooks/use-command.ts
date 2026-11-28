import { COMMAND_CONFIRMATION_TIMEOUT_MS, confirmsCommand, type CommandType } from '@thermo/contract';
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

  useEffect(() => () => cleanup.current(), []);

  const finish = useCallback((phase: 'done' | 'failed', command: CommandType) => {
    cleanup.current();
    setState({ phase, command });
    const reset = setTimeout(() => setState({ phase: 'idle', command: null }), RESULT_VISIBLE_MS);
    cleanup.current = () => clearTimeout(reset);
  }, []);

  const send = useCallback(
    async (command: CommandType) => {
      cleanup.current();
      setState({ phase: 'sending', command });
      const sentAt = Date.now();
      try {
        await repository.sendCommand(command);
      } catch {
        finish('failed', command);
        return;
      }
      setState({ phase: 'waiting', command });
      const timeout = setTimeout(() => finish('failed', command), COMMAND_CONFIRMATION_TIMEOUT_MS);
      const unsubscribe = repository.watchEvents(RECENT_EVENTS, (events) => {
        if (events.some((event) => confirmsCommand(event, command, sentAt))) finish('done', command);
      });
      cleanup.current = () => {
        clearTimeout(timeout);
        unsubscribe();
      };
    },
    [repository, finish],
  );

  return { state, send, busy: state.phase === 'sending' || state.phase === 'waiting' };
}

import { COMMAND_CONFIRMATION_TIMEOUT_MS, type ThermoEvent, type WithId } from '@thermo/contract';
import { act, renderHook } from '@testing-library/react-native';
import type { PropsWithChildren } from 'react';

import { RepositoryProvider } from '@/hooks/repository-context';
import { useCommand } from '@/hooks/use-command';
import type { ThermoRepository } from '@/services/thermo-repository';

type EventListener = (events: WithId<ThermoEvent>[]) => void;

function fakeRepository(initial: WithId<ThermoEvent>[] = [], emitOnSubscribe = false) {
  let listener: EventListener = () => undefined;
  const repository: ThermoRepository = {
    mode: 'demo',
    watchSession: () => () => undefined,
    watchProblem: () => () => undefined,
    signIn: async () => undefined,
    signOut: async () => undefined,
    watchCurrent: () => () => undefined,
    watchHistory: () => () => undefined,
    watchEvents: (_limit, next) => {
      listener = next;
      if (emitOnSubscribe) next(initial);
      return () => undefined;
    },
    sendCommand: jest.fn(async () => undefined),
    watchProfiles: () => () => undefined,
    saveProfile: async () => undefined,
    deleteProfile: async () => undefined,
  };
  return { repository, publish: (events: WithId<ThermoEvent>[]) => listener(events) };
}

function wrapperFor(repository: ThermoRepository) {
  function Wrapper({ children }: PropsWithChildren) {
    return <RepositoryProvider repository={repository}>{children}</RepositoryProvider>;
  }
  return Wrapper;
}

const unlockEvent = (id: string, ts: number): WithId<ThermoEvent> => ({
  id,
  v: 3,
  ts,
  type: 'REMOTE_UNLOCK',
  detail: 'App/Daniel',
});

describe('useCommand', () => {
  beforeEach(() => jest.useFakeTimers());
  afterEach(() => jest.useRealTimers());

  it('waits for a new confirming event published by the thermo', async () => {
    const { repository, publish } = fakeRepository([], true);
    const { result } = await renderHook(() => useCommand(), { wrapper: wrapperFor(repository) });
    await act(() => result.current.send('UNLOCK'));
    expect(repository.sendCommand).toHaveBeenCalledWith('UNLOCK', undefined);
    expect(result.current.state.phase).toBe('waiting');
    await act(async () => publish([unlockEvent('new', Date.now())]));
    expect(result.current.state.phase).toBe('done');
  });

  it('fails when the thermo does not answer in time', async () => {
    const { repository } = fakeRepository([], true);
    const { result } = await renderHook(() => useCommand(), { wrapper: wrapperFor(repository) });
    await act(() => result.current.send('SILENCE'));
    await act(async () => jest.advanceTimersByTime(COMMAND_CONFIRMATION_TIMEOUT_MS));
    expect(result.current.state.phase).toBe('failed');
  });

  it('does not confirm with an event that already existed before sending', async () => {
    const { repository } = fakeRepository([unlockEvent('old', Date.now())], true);
    const { result } = await renderHook(() => useCommand(), { wrapper: wrapperFor(repository) });
    await act(() => result.current.send('UNLOCK'));
    expect(result.current.state.phase).toBe('waiting');
    await act(async () => jest.advanceTimersByTime(COMMAND_CONFIRMATION_TIMEOUT_MS));
    expect(result.current.state.phase).toBe('failed');
  });

  it('does not report a failure after a success when the timeout would still fire', async () => {
    const { repository, publish } = fakeRepository([], true);
    const { result } = await renderHook(() => useCommand(), { wrapper: wrapperFor(repository) });
    await act(() => result.current.send('UNLOCK'));
    await act(async () => publish([unlockEvent('new', Date.now())]));
    expect(result.current.state.phase).toBe('done');
    await act(async () => jest.advanceTimersByTime(COMMAND_CONFIRMATION_TIMEOUT_MS));
    expect(result.current.state.phase).not.toBe('failed');
  });

  it('fails right away when the command cannot be sent', async () => {
    const { repository } = fakeRepository([], true);
    (repository.sendCommand as jest.Mock).mockRejectedValueOnce(new Error('denied'));
    const { result } = await renderHook(() => useCommand(), { wrapper: wrapperFor(repository) });
    await act(() => result.current.send('SILENCE'));
    expect(result.current.state.phase).toBe('failed');
  });
});

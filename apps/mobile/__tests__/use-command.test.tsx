import { COMMAND_CONFIRMATION_TIMEOUT_MS, type ThermoEvent, type WithId } from '@thermo/contract';
import { act, renderHook } from '@testing-library/react-native';
import type { PropsWithChildren } from 'react';

import { RepositoryProvider } from '@/hooks/repository-context';
import { useCommand } from '@/hooks/use-command';
import type { ThermoRepository } from '@/services/thermo-repository';

function fakeRepository() {
  let emit: (events: WithId<ThermoEvent>[]) => void = () => undefined;
  const repository: ThermoRepository = {
    mode: 'demo',
    watchSession: () => () => undefined,
    signIn: async () => undefined,
    signOut: async () => undefined,
    watchCurrent: () => () => undefined,
    watchHistory: () => () => undefined,
    watchEvents: (_limit, listener) => {
      emit = listener;
      return () => undefined;
    },
    sendCommand: jest.fn(async () => undefined),
  };
  return { repository, publish: (events: WithId<ThermoEvent>[]) => emit(events) };
}

const wrapperFor =
  (repository: ThermoRepository) =>
  ({ children }: PropsWithChildren) => <RepositoryProvider repository={repository}>{children}</RepositoryProvider>;

describe('useCommand', () => {
  beforeEach(() => jest.useFakeTimers());
  afterEach(() => jest.useRealTimers());

  it('waits for the confirming event published by the thermo', async () => {
    const { repository, publish } = fakeRepository();
    const { result } = await renderHook(() => useCommand(), { wrapper: wrapperFor(repository) });
    await act(() => result.current.send('UNLOCK'));
    expect(repository.sendCommand).toHaveBeenCalledWith('UNLOCK');
    expect(result.current.state.phase).toBe('waiting');
    await act(async () => publish([{ id: 'e1', v: 3, ts: Date.now(), type: 'REMOTE_UNLOCK', detail: 'App/Daniel' }]));
    expect(result.current.state.phase).toBe('done');
  });

  it('fails when the thermo does not answer in time', async () => {
    const { repository } = fakeRepository();
    const { result } = await renderHook(() => useCommand(), { wrapper: wrapperFor(repository) });
    await act(() => result.current.send('SILENCE'));
    await act(async () => jest.advanceTimersByTime(COMMAND_CONFIRMATION_TIMEOUT_MS));
    expect(result.current.state.phase).toBe('failed');
  });

  it('ignores older events of the same type', async () => {
    const { repository, publish } = fakeRepository();
    const { result } = await renderHook(() => useCommand(), { wrapper: wrapperFor(repository) });
    await act(() => result.current.send('UNLOCK'));
    await act(async () => publish([{ id: 'old', v: 3, ts: Date.now() - 60_000, type: 'REMOTE_UNLOCK', detail: 'Telegram' }]));
    expect(result.current.state.phase).toBe('waiting');
  });
});

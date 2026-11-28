import type { Reading, ThermoEvent, WithId } from '@thermo/contract';

import { DEMO_DEVICE_DELAY_MS, DemoThermoRepository } from '@/services/demo-repository';

describe('DemoThermoRepository', () => {
  beforeEach(() => jest.useFakeTimers());
  afterEach(() => jest.useRealTimers());

  it('publishes a valid reading in the controlled room profile', () => {
    const repository = new DemoThermoRepository(() => 1_000_000_000);
    const readings: (Reading | null)[] = [];
    const stop = repository.watchCurrent((reading) => readings.push(reading));
    stop();
    expect(readings[0]?.profile).toBe('CONTROLLED_ROOM');
    expect(readings[0]?.locked).toBe(true);
  });

  it('simulates the device executing a profile command', () => {
    const repository = new DemoThermoRepository(() => 1_000_000_000);
    let latest: WithId<ThermoEvent>[] = [];
    let reading: Reading | null = null;
    repository.watchEvents(5, (events) => {
      latest = events;
    });
    const stop = repository.watchCurrent((value) => {
      reading = value;
    });
    repository.sendCommand('USE_COLD_CHAIN');
    jest.advanceTimersByTime(DEMO_DEVICE_DELAY_MS);
    stop();
    expect(latest.at(-1)?.type).toBe('PROFILE_CHANGED');
    expect(latest.at(-1)?.detail).toBe('COLD_CHAIN App/Demo');
    expect((reading as Reading | null)?.profile).toBe('COLD_CHAIN');
  });

  it('unlocks for ten seconds after an unlock command', () => {
    let now = 1_000_000_000;
    const repository = new DemoThermoRepository(() => now);
    let reading: Reading | null = null;
    const stop = repository.watchCurrent((value) => {
      reading = value;
    });
    repository.sendCommand('UNLOCK');
    jest.advanceTimersByTime(DEMO_DEVICE_DELAY_MS);
    expect((reading as Reading | null)?.locked).toBe(false);
    now += 11_000;
    jest.advanceTimersByTime(2_000);
    stop();
    expect((reading as Reading | null)?.locked).toBe(true);
  });
});

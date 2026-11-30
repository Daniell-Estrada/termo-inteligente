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

  it('runs a custom profile and the new controls', () => {
    const repository = new DemoThermoRepository(() => 1_000_000_000);
    let reading: Reading | null = null;
    let latest: WithId<ThermoEvent>[] = [];
    repository.watchEvents(5, (events) => {
      latest = events;
    });
    const stop = repository.watchCurrent((value) => {
      reading = value;
    });
    repository.sendCommand('USE_PROFILE', { id: 'pins01', name: 'Insulina', min: 2, max: 12 });
    repository.sendCommand('FAN_ON');
    repository.sendCommand('SILENCE');
    jest.advanceTimersByTime(DEMO_DEVICE_DELAY_MS);
    stop();
    const current = reading as Reading | null;
    expect(current?.profile).toBe('pins01');
    expect(current?.profile_name).toBe('Insulina');
    expect(current?.safe_max).toBe(12);
    expect(current?.fan_mode).toBe('ON');
    expect(current?.fan_on).toBe(true);
    expect(current?.silenced).toBe(true);
    expect(latest.map((event) => event.detail)).toContain('pins01 App/Demo');
  });

  it('saves and deletes custom profiles', async () => {
    const repository = new DemoThermoRepository(() => 1_000_000_000);
    let names: string[] = [];
    const stop = repository.watchProfiles((profiles) => {
      names = profiles.map((profile) => profile.name);
    });
    await repository.saveProfile('pvac01', { name: 'Vacunas', min: 2, max: 8 });
    expect(names).toContain('Vacunas');
    await repository.deleteProfile('pvac01');
    stop();
    expect(names).not.toContain('Vacunas');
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

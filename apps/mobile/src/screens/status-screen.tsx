import { es, thermoStatus, type Reading } from '@thermo/contract';
import { StyleSheet, Text, View } from 'react-native';
import Animated, { FadeIn, FadeOut } from 'react-native-reanimated';

import { BoxIcon, ClockIcon, DoorIcon, DropIcon, PulseIcon, WarningIcon } from '@/components/icons';
import { LevelBar, MetricTile, SpinningFan, TileGrid } from '@/components/metrics';
import { Card, Screen, StatusPill } from '@/components/primitives';
import { TemperatureGauge } from '@/components/temperature-gauge';
import { useCurrentReading, useNow, useRepositoryProblem } from '@/hooks/thermo-data';
import { palette, radius, space, typography } from '@/theme/tokens';

const s = es.ui.status;

function trendText(reading: Reading): string {
  if (reading.eta_safe_min !== null) return s.entersRangeIn(reading.eta_safe_min);
  if (reading.eta_min !== null) return s.leavesRangeIn(reading.eta_min);
  if (reading.trend === null) return s.noData;
  return Math.abs(reading.trend) < 0.02 ? s.stable : `${reading.trend > 0 ? '+' : ''}${reading.trend.toFixed(2)} °C/min`;
}

export function StatusScreen() {
  const reading = useCurrentReading();
  const now = useNow();
  const status = thermoStatus(reading, now);
  const problem = useRepositoryProblem();
  const secondsAgo = reading ? Math.max(0, Math.round((now - reading.ts) / 1000)) : null;

  return (
    <Screen
      title={es.ui.tabs.status}
      subtitle={
        <View style={styles.subtitle}>
          <StatusPill status={status} />
          {secondsAgo !== null ? <Text style={styles.updated}>{s.updatedAgo(secondsAgo)}</Text> : null}
        </View>
      }>
      {problem ? (
        <Animated.View entering={FadeIn} exiting={FadeOut} style={styles.problem} accessibilityRole="alert">
          <WarningIcon size={20} color={palette.warn} />
          <Text style={styles.problemText}>
            {problem === 'permission' ? s.problemPermission : s.problemDisconnected}
          </Text>
        </Animated.View>
      ) : null}
      {reading?.alarm ? (
        <Animated.View entering={FadeIn} exiting={FadeOut} style={styles.alarm} accessibilityRole="alert">
          <WarningIcon size={22} color={palette.danger} />
          <Text style={styles.alarmText}>{es.alarmLabels[reading.alarm_reason]}</Text>
        </Animated.View>
      ) : null}

      <Card index={0} style={styles.gaugeCard}>
        <TemperatureGauge reading={reading} status={status} />
        {reading ? (
          <View style={styles.trendRow}>
            <PulseIcon size={16} color={palette.textMuted} />
            <Text style={styles.trend}>{trendText(reading)}</Text>
          </View>
        ) : null}
      </Card>

      {reading ? (
        <TileGrid>
          <MetricTile
            index={1}
            icon={<DropIcon size={18} color={palette.ice} />}
            label={s.outside}
            value={es.formatCelsius(reading.t_out)}
            hint={`${s.humidity} ${es.formatPercent(reading.hum === null ? null : Math.round(reading.hum))} · ${s.dewPoint} ${es.formatCelsius(reading.dew_point)}`}
          />
          <MetricTile
            index={2}
            icon={<BoxIcon size={18} color={palette.violet} />}
            accent={palette.violet}
            label={s.occupancy}
            value={`${reading.occupancy} %`}
            hint={s.compartments(reading.occupancy_upper, reading.occupancy_lower)}
          />
          <MetricTile
            index={3}
            icon={<DoorIcon size={18} color={reading.door_open ? palette.warn : palette.ok} open={reading.door_open} />}
            accent={reading.door_open ? palette.warn : palette.ok}
            label={s.lid}
            value={reading.door_open ? s.open : s.closed}
            hint={`${s.lock} ${reading.locked ? s.locked.toLowerCase() : s.unlocked.toLowerCase()}`}
          />
          <MetricTile
            index={4}
            icon={<SpinningFan on={reading.fan_on} size={18} color={palette.ice} />}
            label={s.fan}
            value={reading.fan_on ? s.on : s.off}
            hint={s.uptime(reading.uptime)}
          />
          <MetricTile
            index={5}
            icon={<ClockIcon size={18} color={palette.ok} />}
            accent={palette.ok}
            label={s.quality}
            value={`${reading.in_range_pct.toFixed(1)} %`}
            hint={`${s.timeInRange} · ${s.mkt} ${es.formatCelsius(reading.mkt, 2)}`}
          />
        </TileGrid>
      ) : null}

      {reading ? (
        <Card index={6}>
          <Text style={styles.label}>{`${s.upperCompartment} · ${es.formatPercent(reading.occupancy_upper)}`}</Text>
          <LevelBar
            fraction={(reading.occupancy_upper ?? 0) / 100}
            color={reading.occupancy_upper === null ? palette.textFaint : palette.violet}
          />
          <Text style={styles.label}>{`${s.lowerCompartment} · ${es.formatPercent(reading.occupancy_lower)}`}</Text>
          <LevelBar
            fraction={(reading.occupancy_lower ?? 0) / 100}
            color={reading.occupancy_lower === null ? palette.textFaint : palette.violet}
          />
        </Card>
      ) : null}
    </Screen>
  );
}

const styles = StyleSheet.create({
  subtitle: { flexDirection: 'row', alignItems: 'center', gap: space.md, flexWrap: 'wrap' },
  updated: { ...typography.caption, color: palette.textFaint },
  problem: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: space.md,
    backgroundColor: palette.warnSoft,
    borderRadius: radius.md,
    borderCurve: 'continuous',
    padding: space.lg,
  },
  problemText: { ...typography.caption, color: palette.text, flex: 1 },
  alarm: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: space.md,
    backgroundColor: palette.dangerSoft,
    borderRadius: radius.md,
    borderCurve: 'continuous',
    padding: space.lg,
  },
  alarmText: { ...typography.heading, color: palette.danger, flex: 1 },
  gaugeCard: { alignItems: 'center', paddingVertical: space.xl },
  trendRow: { flexDirection: 'row', alignItems: 'center', gap: space.sm },
  trend: { ...typography.body, color: palette.textMuted },
  label: { ...typography.label, color: palette.textMuted },
});

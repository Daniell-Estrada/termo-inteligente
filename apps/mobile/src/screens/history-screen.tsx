import { es, missingSequenceCount, temperatureSpan, timeInRangePercent } from '@thermo/contract';
import * as Haptics from 'expo-haptics';
import { useState } from 'react';
import { Pressable, StyleSheet, Text, View } from 'react-native';

import { chartableCount, LineChart } from '@/components/line-chart';
import { Card, Screen, SectionLabel } from '@/components/primitives';
import { useHistory } from '@/hooks/thermo-data';
import { palette, radius, space, typography } from '@/theme/tokens';

const h = es.ui.history;
const HOUR_MS = 3_600_000;

const RANGES = [
  { key: 'hour', label: h.ranges.hour, windowMs: HOUR_MS },
  { key: 'sixHours', label: h.ranges.sixHours, windowMs: HOUR_MS * 6 },
  { key: 'day', label: h.ranges.day, windowMs: HOUR_MS * 24 },
] as const;

function Stat({ label, value }: { label: string; value: string }) {
  return (
    <View style={styles.stat}>
      <Text style={styles.statLabel}>{label}</Text>
      <Text style={styles.statValue}>{value}</Text>
    </View>
  );
}

export function HistoryScreen() {
  const [rangeIndex, setRangeIndex] = useState(0);
  const range = RANGES[rangeIndex] ?? RANGES[0];
  const { readings, startMs, endMs } = useHistory(range.windowMs);
  const span = temperatureSpan(readings);
  const inRange = timeInRangePercent(readings);

  return (
    <Screen title={es.ui.tabs.history}>
      <View style={styles.chips} accessibilityRole="tablist">
        {RANGES.map((option, index) => {
          const selected = index === rangeIndex;
          return (
            <Pressable
              key={option.key}
              accessibilityRole="tab"
              accessibilityState={{ selected }}
              onPress={() => {
                Haptics.selectionAsync();
                setRangeIndex(index);
              }}
              style={[styles.chip, selected && styles.chipActive]}>
              <Text style={[styles.chipText, selected && styles.chipTextActive]}>{option.label}</Text>
            </Pressable>
          );
        })}
      </View>

      <Card index={0}>
        <SectionLabel>{h.title}</SectionLabel>
        {chartableCount(readings) >= 2 ? (
          <LineChart readings={readings} startMs={startMs} endMs={endMs} animationKey={range.key} />
        ) : (
          <Text style={styles.empty}>{h.empty}</Text>
        )}
      </Card>

      <Card index={1} style={styles.statsCard}>
        <Stat label={h.min} value={es.formatCelsius(span?.min ?? null)} />
        <Stat label={h.max} value={es.formatCelsius(span?.max ?? null)} />
        <Stat label={h.mean} value={es.formatCelsius(span?.mean ?? null)} />
        <Stat label={h.inRange} value={inRange === null ? es.NO_VALUE : `${inRange.toFixed(1)} %`} />
        <Stat label={h.lost} value={String(missingSequenceCount(readings))} />
      </Card>
    </Screen>
  );
}

const styles = StyleSheet.create({
  chips: { flexDirection: 'row', gap: space.sm },
  chip: {
    paddingVertical: space.sm,
    paddingHorizontal: space.lg,
    borderRadius: radius.pill,
    backgroundColor: palette.surface,
    borderWidth: StyleSheet.hairlineWidth,
    borderColor: palette.border,
  },
  chipActive: { backgroundColor: palette.iceSoft, borderColor: palette.ice },
  chipText: { ...typography.caption, color: palette.textMuted, fontWeight: '600' },
  chipTextActive: { color: palette.ice },
  empty: { ...typography.body, color: palette.textFaint, paddingVertical: space.xxl, textAlign: 'center' },
  statsCard: { flexDirection: 'row', flexWrap: 'wrap', gap: space.lg },
  stat: { minWidth: '28%', flexGrow: 1, gap: 2 },
  statLabel: { ...typography.label, color: palette.textMuted },
  statValue: { ...typography.value, color: palette.text },
});

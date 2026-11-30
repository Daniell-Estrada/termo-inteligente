import { PROFILE_RANGES, es, readingProfile, type Reading, type ThermoStatus } from '@thermo/contract';
import { useEffect } from 'react';
import { StyleSheet, Text, View } from 'react-native';
import Animated, { Easing, useAnimatedProps, useSharedValue, withTiming } from 'react-native-reanimated';
import Svg, { Path } from 'react-native-svg';

import { arcPath, clamp01, linearScale } from '@/theme/geometry';
import { palette, space, statusTone, typography } from '@/theme/tokens';

const SIZE = 248;
const STROKE = 14;
const RADIUS = (SIZE - STROKE) / 2 - 6;
const CENTER = { x: SIZE / 2, y: SIZE / 2 };
const START_DEG = -130;
const END_DEG = 130;
const SWEEP_DEG = END_DEG - START_DEG;
const ARC_LENGTH = (Math.PI * RADIUS * SWEEP_DEG) / 180;
const MARGIN_C = 6;

const AnimatedPath = Animated.createAnimatedComponent(Path);

export function TemperatureGauge({ reading, status }: { reading: Reading | null; status: ThermoStatus }) {
  const fallback = PROFILE_RANGES.CONTROLLED_ROOM;
  const safeMin = reading?.safe_min ?? fallback.min;
  const safeMax = reading?.safe_max ?? fallback.max;
  const toFraction = linearScale([safeMin - MARGIN_C, safeMax + MARGIN_C], [0, 1]);
  const toDeg = (celsius: number) => START_DEG + clamp01(toFraction(celsius)) * SWEEP_DEG;
  const value = reading?.t_in ?? null;
  const progress = useSharedValue(0);

  useEffect(() => {
    const fraction = linearScale([safeMin - MARGIN_C, safeMax + MARGIN_C], [0, 1]);
    const target = value === null ? 0 : clamp01(fraction(value));
    progress.set(withTiming(target, { duration: 900, easing: Easing.out(Easing.cubic) }));
  }, [value, safeMin, safeMax, progress]);

  const valueProps = useAnimatedProps(() => ({ strokeDashoffset: ARC_LENGTH * (1 - progress.get()) }));
  const tone = statusTone[status];
  const profile = reading ? readingProfile(reading) : null;

  return (
    <View style={styles.wrapper} accessible accessibilityLabel={`${es.ui.status.inside} ${es.formatCelsius(value)}`}>
      <Svg width={SIZE} height={SIZE}>
        <Path d={arcPath(CENTER, RADIUS, START_DEG, END_DEG)} stroke={palette.track} strokeWidth={STROKE} strokeLinecap="round" fill="none" />
        <Path
          d={arcPath(CENTER, RADIUS, toDeg(safeMin), toDeg(safeMax))}
          stroke={palette.okSoft}
          strokeWidth={STROKE + 8}
          fill="none"
        />
        <AnimatedPath
          d={arcPath(CENTER, RADIUS, START_DEG, END_DEG)}
          stroke={tone.color}
          strokeWidth={STROKE}
          strokeLinecap="round"
          strokeDasharray={ARC_LENGTH}
          animatedProps={valueProps}
          fill="none"
        />
      </Svg>
      <View style={styles.center} pointerEvents="none">
        <Text style={styles.caption}>{es.ui.status.inside}</Text>
        <View style={styles.valueRow}>
          {value === null ? (
            <Text style={styles.noValue}>{es.NO_VALUE}</Text>
          ) : (
            <>
              <Text style={[styles.value, { color: palette.text }]}>{value.toFixed(1)}</Text>
              <Text style={styles.unit}>°C</Text>
            </>
          )}
        </View>
      </View>
      {profile ? <Text style={styles.profile}>{`${profile.name} · ${es.formatRange(profile.min, profile.max)}`}</Text> : null}
    </View>
  );
}

const styles = StyleSheet.create({
  noValue: { ...typography.heading, color: palette.textMuted, paddingVertical: space.lg },
  wrapper: { width: SIZE, height: SIZE, alignSelf: 'center', alignItems: 'center', justifyContent: 'center' },
  center: { position: 'absolute', inset: 0, alignItems: 'center', justifyContent: 'center', gap: space.xs },
  valueRow: { flexDirection: 'row', alignItems: 'flex-start' },
  value: { ...typography.hero },
  unit: { ...typography.heading, color: palette.textMuted, marginTop: space.md },
  caption: { ...typography.caption, color: palette.textMuted },
  profile: { ...typography.caption, color: palette.textMuted, position: 'absolute', bottom: space.lg },
});

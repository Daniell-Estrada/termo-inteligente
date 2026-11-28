import { useEffect, type ReactNode } from 'react';
import { StyleSheet, Text, View } from 'react-native';
import Animated, {
  Easing,
  cancelAnimation,
  useAnimatedStyle,
  useSharedValue,
  withRepeat,
  withTiming,
} from 'react-native-reanimated';

import { palette, radius, space, typography } from '@/theme/tokens';

import { FanIcon } from './icons';
import { Card } from './primitives';

export function MetricTile({
  icon,
  label,
  value,
  hint,
  index,
  accent = palette.ice,
}: {
  icon: ReactNode;
  label: string;
  value: string;
  hint?: string;
  index: number;
  accent?: string;
}) {
  return (
    <Card index={index} style={styles.tile}>
      <View style={[styles.iconBadge, { backgroundColor: `${accent}22` }]}>{icon}</View>
      <Text style={styles.label} numberOfLines={1}>
        {label}
      </Text>
      <Text style={styles.value} numberOfLines={1} adjustsFontSizeToFit>
        {value}
      </Text>
      {hint ? (
        <Text style={styles.hint} numberOfLines={2}>
          {hint}
        </Text>
      ) : null}
    </Card>
  );
}

export function TileGrid({ children }: { children: ReactNode }) {
  return <View style={styles.grid}>{children}</View>;
}

export function SpinningFan({ on, size = 20, color }: { on: boolean; size?: number; color: string }) {
  const rotation = useSharedValue(0);
  useEffect(() => {
    if (!on) {
      cancelAnimation(rotation);
      return;
    }
    rotation.set(0);
    rotation.set(withRepeat(withTiming(1, { duration: 900, easing: Easing.linear }), -1, false));
    return () => cancelAnimation(rotation);
  }, [on, rotation]);
  const style = useAnimatedStyle(() => ({ transform: [{ rotate: `${rotation.get() * 360}deg` }] }));
  return (
    <Animated.View style={style}>
      <FanIcon size={size} color={color} />
    </Animated.View>
  );
}

export function LevelBar({ fraction, color }: { fraction: number; color: string }) {
  const level = useSharedValue(0);
  useEffect(() => {
    level.set(withTiming(Math.min(1, Math.max(0, fraction)), { duration: 700, easing: Easing.out(Easing.cubic) }));
  }, [fraction, level]);
  const style = useAnimatedStyle(() => ({ transform: [{ scaleX: level.get() }] }));
  return (
    <View style={styles.track}>
      <Animated.View style={[styles.fill, { backgroundColor: color }, style]} />
    </View>
  );
}

const styles = StyleSheet.create({
  grid: { flexDirection: 'row', flexWrap: 'wrap', gap: space.md },
  tile: { flexBasis: '47%', flexGrow: 1, gap: space.xs },
  iconBadge: {
    width: 36,
    height: 36,
    borderRadius: radius.sm,
    borderCurve: 'continuous',
    alignItems: 'center',
    justifyContent: 'center',
    marginBottom: space.xs,
  },
  label: { ...typography.label, color: palette.textMuted },
  value: { ...typography.value, color: palette.text },
  hint: { ...typography.caption, color: palette.textFaint },
  track: { height: 6, borderRadius: 3, backgroundColor: palette.track, overflow: 'hidden' },
  fill: { height: 6, borderRadius: 3, width: '100%', transformOrigin: 'left' },
});

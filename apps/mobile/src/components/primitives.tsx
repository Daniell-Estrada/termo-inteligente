import { es, type ThermoStatus } from '@thermo/contract';
import { useEffect, type PropsWithChildren, type ReactNode } from 'react';
import { ScrollView, StyleSheet, Text, View, type StyleProp, type ViewStyle } from 'react-native';
import { useSafeAreaInsets } from 'react-native-safe-area-context';
import Animated, {
  Easing,
  FadeInDown,
  cancelAnimation,
  useAnimatedStyle,
  useSharedValue,
  withRepeat,
  withTiming,
} from 'react-native-reanimated';

import { useRepository } from '@/hooks/repository-context';
import { motion, palette, radius, space, statusTone, typography } from '@/theme/tokens';

export function useScreenPadding() {
  const insets = useSafeAreaInsets();
  return { paddingTop: insets.top + space.sm };
}

export function Screen({ title, subtitle, children }: PropsWithChildren<{ title: string; subtitle?: ReactNode }>) {
  const padding = useScreenPadding();
  return (
    <ScrollView style={styles.screen} contentContainerStyle={[styles.screenContent, padding]}>
      <View style={styles.header}>
        <Text style={styles.title} accessibilityRole="header">
          {title}
        </Text>
        {subtitle}
      </View>
      <DemoBanner />
      {children}
    </ScrollView>
  );
}

export function Card({ children, style, index = 0 }: PropsWithChildren<{ style?: StyleProp<ViewStyle>; index?: number }>) {
  return (
    <Animated.View
      entering={FadeInDown.delay(index * motion.stagger).duration(motion.base).springify().damping(18)}
      style={[styles.card, style]}>
      {children}
    </Animated.View>
  );
}

export function SectionLabel({ children }: PropsWithChildren) {
  return <Text style={styles.sectionLabel}>{children}</Text>;
}

function DemoBanner() {
  const repository = useRepository();
  if (repository.mode !== 'demo') return null;
  return (
    <View style={styles.demo} accessibilityRole="alert">
      <Text style={styles.demoTitle}>{es.ui.demoBadge}</Text>
      <Text style={styles.demoText}>{es.ui.demoHint}</Text>
    </View>
  );
}

export function StatusPill({ status }: { status: ThermoStatus }) {
  const tone = statusTone[status];
  const pulse = useSharedValue(0);
  const urgent = status === 'alarm';

  useEffect(() => {
    pulse.set(withRepeat(withTiming(1, { duration: urgent ? 650 : 1_600, easing: Easing.inOut(Easing.quad) }), -1, true));
    return () => cancelAnimation(pulse);
  }, [pulse, urgent]);

  const haloStyle = useAnimatedStyle(() => ({
    opacity: 0.55 * (1 - pulse.get()),
    transform: [{ scale: 1 + pulse.get() * 1.4 }],
  }));

  return (
    <View style={[styles.pill, { backgroundColor: tone.soft }]} accessibilityLabel={es.statusLabels[status]}>
      <View style={styles.dotBox}>
        <Animated.View style={[styles.dot, styles.halo, { backgroundColor: tone.color }, haloStyle]} />
        <View style={[styles.dot, { backgroundColor: tone.color }]} />
      </View>
      <Text style={[styles.pillText, { color: tone.color }]}>{es.statusLabels[status]}</Text>
    </View>
  );
}

const styles = StyleSheet.create({
  screen: { flex: 1, backgroundColor: palette.background },
  screenContent: { padding: space.lg, paddingBottom: space.xxl * 3, gap: space.md },
  header: { gap: space.sm, paddingTop: space.sm, paddingBottom: space.xs },
  title: { ...typography.title, color: palette.text },
  card: {
    backgroundColor: palette.surface,
    borderRadius: radius.md,
    borderCurve: 'continuous',
    borderWidth: StyleSheet.hairlineWidth,
    borderColor: palette.border,
    padding: space.lg,
    gap: space.sm,
  },
  sectionLabel: { ...typography.label, color: palette.textMuted },
  demo: {
    backgroundColor: palette.violetSoft,
    borderRadius: radius.sm,
    borderCurve: 'continuous',
    padding: space.md,
    gap: space.xs,
  },
  demoTitle: { ...typography.label, color: palette.violet },
  demoText: { ...typography.caption, color: palette.textMuted },
  pill: {
    flexDirection: 'row',
    alignItems: 'center',
    alignSelf: 'flex-start',
    gap: space.sm,
    paddingVertical: space.xs + 2,
    paddingHorizontal: space.md,
    borderRadius: radius.pill,
  },
  dotBox: { width: 10, height: 10, alignItems: 'center', justifyContent: 'center' },
  dot: { width: 8, height: 8, borderRadius: 4 },
  halo: { position: 'absolute' },
  pillText: { ...typography.label },
});

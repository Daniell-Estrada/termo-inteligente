import { es } from '@thermo/contract';
import * as SplashScreen from 'expo-splash-screen';
import { useEffect, useState } from 'react';
import { StyleSheet, Text, View } from 'react-native';
import Animated, {
  Easing,
  useAnimatedProps,
  useAnimatedStyle,
  useSharedValue,
  withDelay,
  withTiming,
} from 'react-native-reanimated';
import Svg, { Circle } from 'react-native-svg';
import { scheduleOnRN } from 'react-native-worklets';

import { palette, space, typography } from '@/theme/tokens';

import { SnowflakeIcon } from './icons';

const RING_SIZE = 168;
const RING_STROKE = 3;
const RING_RADIUS = (RING_SIZE - RING_STROKE) / 2;
const RING_LENGTH = 2 * Math.PI * RING_RADIUS;
const ENTER_MS = 900;
const HOLD_MS = 1_900;
const EXIT_MS = 380;
const easeOut = Easing.out(Easing.cubic);

const AnimatedCircle = Animated.createAnimatedComponent(Circle);

export function BootSplash({ onFinish }: { onFinish: () => void }) {
  const [started, setStarted] = useState(false);
  const ring = useSharedValue(0);
  const flake = useSharedValue(0);
  const words = useSharedValue(0);
  const tagline = useSharedValue(0);
  const exit = useSharedValue(0);

  useEffect(() => {
    if (!started) return;
    ring.set(withTiming(1, { duration: ENTER_MS, easing: easeOut }));
    flake.set(withDelay(120, withTiming(1, { duration: ENTER_MS, easing: Easing.out(Easing.back(1.6)) })));
    words.set(withDelay(520, withTiming(1, { duration: 520, easing: easeOut })));
    tagline.set(withDelay(820, withTiming(1, { duration: 520, easing: easeOut })));
    exit.set(
      withDelay(
        HOLD_MS,
        withTiming(1, { duration: EXIT_MS, easing: Easing.in(Easing.quad) }, (finished) => {
          'worklet';
          if (finished) scheduleOnRN(onFinish);
        }),
      ),
    );
  }, [started, ring, flake, words, tagline, exit, onFinish]);

  const ringProps = useAnimatedProps(() => ({ strokeDashoffset: RING_LENGTH * (1 - ring.get()) }));
  const flakeStyle = useAnimatedStyle(() => ({
    opacity: flake.get(),
    transform: [{ rotate: `${(1 - flake.get()) * -120}deg` }, { scale: 0.35 + 0.65 * flake.get() }],
  }));
  const wordsStyle = useAnimatedStyle(() => ({
    opacity: words.get(),
    transform: [{ translateY: (1 - words.get()) * 14 }],
  }));
  const taglineStyle = useAnimatedStyle(() => ({
    opacity: tagline.get() * 0.9,
    transform: [{ translateY: (1 - tagline.get()) * 10 }],
  }));
  const containerStyle = useAnimatedStyle(() => ({
    opacity: 1 - exit.get(),
    transform: [{ scale: 1 + exit.get() * 0.08 }],
  }));

  return (
    <Animated.View
      style={[StyleSheet.absoluteFill, styles.container, containerStyle]}
      onLayout={() => {
        SplashScreen.hideAsync().finally(() => setStarted(true));
      }}
      pointerEvents="none"
      testID="boot-splash">
      <View style={styles.mark}>
        <Svg width={RING_SIZE} height={RING_SIZE} style={StyleSheet.absoluteFill}>
          <Circle cx={RING_SIZE / 2} cy={RING_SIZE / 2} r={RING_RADIUS} stroke={palette.track} strokeWidth={RING_STROKE} fill="none" />
          <AnimatedCircle
            cx={RING_SIZE / 2}
            cy={RING_SIZE / 2}
            r={RING_RADIUS}
            stroke={palette.ice}
            strokeWidth={RING_STROKE}
            strokeLinecap="round"
            strokeDasharray={RING_LENGTH}
            animatedProps={ringProps}
            fill="none"
            transform={`rotate(-90 ${RING_SIZE / 2} ${RING_SIZE / 2})`}
          />
        </Svg>
        <Animated.View style={flakeStyle}>
          <SnowflakeIcon size={92} color={palette.text} strokeWidth={1.6} />
        </Animated.View>
      </View>
      <Animated.Text style={[styles.wordmark, wordsStyle]}>{es.ui.appName}</Animated.Text>
      <Animated.View style={taglineStyle}>
        <Text style={styles.tagline}>{es.ui.tagline}</Text>
      </Animated.View>
    </Animated.View>
  );
}

const styles = StyleSheet.create({
  container: {
    backgroundColor: palette.background,
    alignItems: 'center',
    justifyContent: 'center',
    gap: space.xl,
    zIndex: 10,
  },
  mark: {
    width: RING_SIZE,
    height: RING_SIZE,
    alignItems: 'center',
    justifyContent: 'center',
  },
  wordmark: {
    ...typography.title,
    color: palette.text,
  },
  tagline: {
    ...typography.caption,
    color: palette.textMuted,
    letterSpacing: 0.6,
  },
});

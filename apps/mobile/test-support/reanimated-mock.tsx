import { Image, ScrollView, Text, View } from 'react-native';

class LayoutAnimationBuilder {
  static delay() {
    return new LayoutAnimationBuilder();
  }
  static duration() {
    return new LayoutAnimationBuilder();
  }
  static springify() {
    return new LayoutAnimationBuilder();
  }
  delay() {
    return this;
  }
  duration() {
    return this;
  }
  springify() {
    return this;
  }
  damping() {
    return this;
  }
  withCallback() {
    return this;
  }
}

const identity = <T,>(value: T) => value;
const easingFactory = () => identity;

const Animated = {
  View,
  Text,
  Image,
  ScrollView,
  createAnimatedComponent: identity,
};

module.exports = {
  __esModule: true,
  default: Animated,
  ...Animated,
  useSharedValue: <T,>(initial: T) => {
    let current = initial;
    return {
      get: () => current,
      set: (next: T) => {
        current = next;
      },
    };
  },
  useAnimatedStyle: <T,>(factory: () => T) => factory(),
  useAnimatedProps: <T,>(factory: () => T) => factory(),
  withTiming: identity,
  withSpring: identity,
  withRepeat: identity,
  withDelay: (_delay: number, value: unknown) => value,
  withSequence: (...values: unknown[]) => values.at(-1),
  cancelAnimation: () => undefined,
  Easing: {
    linear: identity,
    quad: identity,
    cubic: identity,
    in: easingFactory,
    out: easingFactory,
    inOut: easingFactory,
    back: easingFactory,
    elastic: easingFactory,
  },
  FadeIn: LayoutAnimationBuilder,
  FadeOut: LayoutAnimationBuilder,
  FadeInDown: LayoutAnimationBuilder,
  FadeInRight: LayoutAnimationBuilder,
};

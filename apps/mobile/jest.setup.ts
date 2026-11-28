import '@testing-library/react-native/matchers';

jest.mock('react-native-reanimated', () => require('./test-support/reanimated-mock'));
jest.mock('react-native-safe-area-context', () => require('./test-support/safe-area-mock'));
jest.mock('react-native-worklets', () => ({ scheduleOnRN: (callback: () => void) => callback() }));
jest.mock('@react-native-async-storage/async-storage', () =>
  require('@react-native-async-storage/async-storage/jest/async-storage-mock'),
);
jest.mock('expo-haptics', () => ({
  impactAsync: jest.fn(),
  selectionAsync: jest.fn(),
  ImpactFeedbackStyle: { Light: 'light', Medium: 'medium', Heavy: 'heavy' },
}));

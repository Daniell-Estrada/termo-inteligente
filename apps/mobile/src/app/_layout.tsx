import { es } from '@thermo/contract';
import { DarkTheme, ThemeProvider } from 'expo-router';
import { NativeTabs } from 'expo-router/native-tabs';
import * as SplashScreen from 'expo-splash-screen';
import { StatusBar } from 'expo-status-bar';
import { useState } from 'react';
import { StyleSheet, View } from 'react-native';

import { BootSplash } from '@/components/boot-splash';
import { RepositoryProvider } from '@/hooks/repository-context';
import { useSession } from '@/hooks/thermo-data';
import { LoginScreen } from '@/screens/login-screen';
import { createRepository } from '@/services/create-repository';
import { palette } from '@/theme/tokens';

SplashScreen.preventAutoHideAsync();

const repository = createRepository();

const navigationTheme = {
  ...DarkTheme,
  colors: {
    ...DarkTheme.colors,
    background: palette.background,
    card: palette.surface,
    text: palette.text,
    border: palette.border,
    primary: palette.ice,
  },
};

const TABS = [
  { name: 'index', label: es.ui.tabs.status, icon: require('@/assets/images/tabIcons/status.png') },
  { name: 'history', label: es.ui.tabs.history, icon: require('@/assets/images/tabIcons/history.png') },
  { name: 'events', label: es.ui.tabs.events, icon: require('@/assets/images/tabIcons/events.png') },
  { name: 'control', label: es.ui.tabs.control, icon: require('@/assets/images/tabIcons/control.png') },
] as const;

function SessionGate() {
  const session = useSession();
  if (session.status !== 'signedOut') return null;
  return (
    <View style={StyleSheet.absoluteFill}>
      <LoginScreen />
    </View>
  );
}

export default function RootLayout() {
  const [booting, setBooting] = useState(true);
  return (
    <RepositoryProvider repository={repository}>
      <ThemeProvider value={navigationTheme}>
        <StatusBar style="light" />
        <NativeTabs
          backgroundColor={palette.surface}
          indicatorColor={palette.iceSoft}
          iconColor={{ default: palette.textFaint, selected: palette.ice }}
          labelStyle={{ default: { color: palette.textFaint }, selected: { color: palette.ice } }}>
          {TABS.map((tab) => (
            <NativeTabs.Trigger key={tab.name} name={tab.name}>
              <NativeTabs.Trigger.Label>{tab.label}</NativeTabs.Trigger.Label>
              <NativeTabs.Trigger.Icon src={tab.icon} renderingMode="template" />
            </NativeTabs.Trigger>
          ))}
        </NativeTabs>
        <SessionGate />
        {booting ? <BootSplash onFinish={() => setBooting(false)} /> : null}
      </ThemeProvider>
    </RepositoryProvider>
  );
}

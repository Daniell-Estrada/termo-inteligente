import { es } from '@thermo/contract';
import { useState } from 'react';
import { ActivityIndicator, KeyboardAvoidingView, Pressable, StyleSheet, Text, TextInput, View } from 'react-native';
import Animated, { FadeInDown } from 'react-native-reanimated';

import { CapsuleMark } from '@/components/icons';
import { useRepository } from '@/hooks/repository-context';
import { palette, radius, space, typography } from '@/theme/tokens';

const l = es.ui.login;

export function LoginScreen() {
  const repository = useRepository();
  const [email, setEmail] = useState('');
  const [password, setPassword] = useState('');
  const [error, setError] = useState(false);
  const [loading, setLoading] = useState(false);

  const submit = async () => {
    setLoading(true);
    setError(false);
    try {
      await repository.signIn(email.trim(), password);
    } catch {
      setError(true);
    } finally {
      setLoading(false);
    }
  };

  return (
    <KeyboardAvoidingView behavior="padding" style={styles.container}>
      <Animated.View entering={FadeInDown.duration(500)} style={styles.form}>
        <View style={styles.brand}>
          <CapsuleMark size={64} warm={palette.text} cold={palette.ice} />
          <Text style={styles.title}>{es.ui.appName}</Text>
          <Text style={styles.subtitle}>{l.title}</Text>
        </View>
        <TextInput
          style={styles.input}
          placeholder={l.email}
          accessibilityLabel={l.email}
          placeholderTextColor={palette.textFaint}
          autoCapitalize="none"
          autoComplete="email"
          keyboardType="email-address"
          value={email}
          onChangeText={setEmail}
        />
        <TextInput
          style={styles.input}
          placeholder={l.password}
          accessibilityLabel={l.password}
          placeholderTextColor={palette.textFaint}
          secureTextEntry
          autoComplete="password"
          value={password}
          onChangeText={setPassword}
          onSubmitEditing={submit}
        />
        {error ? (
          <Text style={styles.error} accessibilityRole="alert">
            {l.error}
          </Text>
        ) : null}
        <Pressable
          accessibilityRole="button"
          style={styles.button}
          disabled={loading || !email || !password}
          accessibilityState={{ disabled: loading || !email || !password, busy: loading }}
          onPress={submit}>
          {loading ? <ActivityIndicator color={palette.background} /> : <Text style={styles.buttonText}>{l.submit}</Text>}
        </Pressable>
      </Animated.View>
    </KeyboardAvoidingView>
  );
}

const styles = StyleSheet.create({
  container: { flex: 1, backgroundColor: palette.background, justifyContent: 'center', padding: space.xl },
  form: { gap: space.md },
  brand: { alignItems: 'center', gap: space.sm, marginBottom: space.xl },
  title: { ...typography.title, color: palette.text },
  subtitle: { ...typography.body, color: palette.textMuted },
  input: {
    ...typography.body,
    color: palette.text,
    backgroundColor: palette.surface,
    borderRadius: radius.md,
    borderCurve: 'continuous',
    borderWidth: StyleSheet.hairlineWidth,
    borderColor: palette.border,
    paddingHorizontal: space.lg,
    paddingVertical: space.md + 2,
  },
  error: { ...typography.caption, color: palette.danger },
  button: {
    backgroundColor: palette.ice,
    borderRadius: radius.md,
    borderCurve: 'continuous',
    alignItems: 'center',
    paddingVertical: space.lg,
    marginTop: space.sm,
  },
  buttonText: { ...typography.heading, color: palette.background },
});

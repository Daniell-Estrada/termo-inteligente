import { render, screen } from '@testing-library/react-native';

import { RepositoryProvider } from '@/hooks/repository-context';
import { StatusScreen } from '@/screens/status-screen';
import { DemoThermoRepository } from '@/services/demo-repository';

describe('StatusScreen', () => {
  it('shows the live inside temperature, the profile and the demo banner', async () => {
    const repository = new DemoThermoRepository();
    await render(
      <RepositoryProvider repository={repository}>
        <StatusScreen />
      </RepositoryProvider>,
    );
    expect(screen.getByRole('header', { name: 'Estado' })).toBeOnTheScreen();
    expect(screen.getByText('Modo demostración')).toBeOnTheScreen();
    expect(screen.getByText('Ambiente controlado · 15 a 25 °C')).toBeOnTheScreen();
    expect(screen.getByLabelText('En rango')).toBeOnTheScreen();
  });
});

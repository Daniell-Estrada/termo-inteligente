import { createContext, use, type PropsWithChildren } from 'react';

import type { ThermoRepository } from '@/services/thermo-repository';

const RepositoryContext = createContext<ThermoRepository | null>(null);

export function RepositoryProvider({ repository, children }: PropsWithChildren<{ repository: ThermoRepository }>) {
  return <RepositoryContext value={repository}>{children}</RepositoryContext>;
}

export function useRepository(): ThermoRepository {
  const repository = use(RepositoryContext);
  if (!repository) throw new Error('RepositoryProvider is missing');
  return repository;
}

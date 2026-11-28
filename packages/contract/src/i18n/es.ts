import type { AlarmReason, CommandType, EventType, Profile, ThermoEvent } from '../schema';
import type { ThermoStatus } from '../logic';

export const alarmLabels: Record<AlarmReason, string> = {
  OK: 'Sin alarmas',
  SENSOR_FAULT: 'Falla de la sonda interior',
  TEMP_HIGH: 'Temperatura alta',
  TEMP_LOW: 'Temperatura baja',
  DOOR_FORCED: 'Tapa forzada',
  DOOR_OPEN_TOO_LONG: 'Tapa abierta demasiado tiempo',
  AMBIENT_HOT: 'Calor exterior extremo',
};

export const eventLabels: Record<EventType, string> = {
  SYSTEM_STARTED: 'Termo encendido',
  SELF_TEST: 'Autodiagnóstico',
  ACCESS_GRANTED: 'Acceso autorizado',
  ACCESS_DENIED: 'Tarjeta rechazada',
  REMOTE_UNLOCK: 'Apertura remota',
  BUZZER_SILENCED: 'Buzzer silenciado',
  DOOR_OPENED: 'Tapa abierta',
  DOOR_FORCED: 'Tapa forzada',
  DOOR_CLOSED: 'Tapa cerrada',
  LOCKED: 'Cerradura bloqueada',
  ALARM_RAISED: 'Alarma',
  ALARM_CLEARED: 'Alarma resuelta',
  SAFE_RANGE_REACHED: 'Rango seguro alcanzado',
  CAPACITY_HIGH: 'Caja casi llena',
  CAPACITY_NORMAL: 'Capacidad normal',
  ITEM_ADDED: 'Ingreso de medicamento',
  ITEM_REMOVED: 'Retiro de medicamento',
  PROFILE_CHANGED: 'Perfil cambiado',
};

export interface ProfileInfo {
  name: string;
  range: string;
  description: string;
}

export const profileInfo: Record<Profile, ProfileInfo> = {
  COLD_CHAIN: { name: 'Refrigerado', range: '2 a 8 °C', description: 'Vacunas, insulina y biológicos' },
  CONTROLLED_ROOM: {
    name: 'Ambiente controlado',
    range: '15 a 25 °C',
    description: 'Medicamentos que se conservan por debajo de 25 °C',
  },
};

export const commandLabels: Record<CommandType, string> = {
  UNLOCK: 'Abrir cerradura',
  SILENCE: 'Silenciar buzzer',
  USE_COLD_CHAIN: 'Usar perfil refrigerado',
  USE_CONTROLLED_ROOM: 'Usar perfil ambiente controlado',
};

export const statusLabels: Record<ThermoStatus, string> = {
  ok: 'En rango',
  alarm: 'Alarma',
  out_of_range: 'Fuera de rango',
  offline: 'Fuera de línea',
  unknown: 'Conectando…',
};

const SOURCE_PREFIX_APP = 'App/';

function describeSource(source: string): string {
  if (source.startsWith(SOURCE_PREFIX_APP)) return `desde la app · ${source.slice(SOURCE_PREFIX_APP.length)}`;
  if (source === 'Telegram') return 'desde Telegram';
  if (source === 'Serial') return 'desde el puerto serie';
  return source;
}

const COMPARTMENT_PHRASE: Record<string, string> = {
  UPPER: ' (arriba)',
  LOWER: ' (abajo)',
};

function describeItemChange(detail: string, verb: string): string {
  const match = /^(.*) ([+-])(\d+)%(?: (UPPER|LOWER))?$/.exec(detail);
  if (!match) return detail;
  const [, user, , amount, compartment] = match;
  const where = compartment ? (COMPARTMENT_PHRASE[compartment] ?? '') : '';
  const who = user === '?' ? 'Alguien sin permiso' : user;
  return `${who} ${verb} ${amount} %${where}`;
}

function isProfile(value: string): value is Profile {
  return value === 'COLD_CHAIN' || value === 'CONTROLLED_ROOM';
}

function isAlarmReason(value: string): value is AlarmReason {
  return value in alarmLabels;
}

export function describeEventDetail(event: Pick<ThermoEvent, 'type' | 'detail'>): string {
  const { type, detail } = event;
  switch (type) {
    case 'ALARM_RAISED':
    case 'ALARM_CLEARED':
      return isAlarmReason(detail) ? alarmLabels[detail] : detail;
    case 'REMOTE_UNLOCK':
    case 'BUZZER_SILENCED':
      return describeSource(detail);
    case 'PROFILE_CHANGED': {
      const [code = '', ...source] = detail.split(' ');
      const name = isProfile(code) ? `${profileInfo[code].name} (${profileInfo[code].range})` : code;
      return source.length > 0 ? `${name} · ${describeSource(source.join(' '))}` : name;
    }
    case 'ITEM_REMOVED':
      return describeItemChange(detail, 'retiró');
    case 'ITEM_ADDED':
      return describeItemChange(detail, 'ingresó');
    case 'SELF_TEST':
      return `${detail} componentes OK`;
    case 'DOOR_FORCED':
      return 'Se abrió sin tarjeta ni orden remota';
    case 'ACCESS_DENIED':
      return `UID ${detail}`;
    default:
      return detail;
  }
}

export const ui = {
  appName: 'Termo inteligente',
  tagline: 'Temperatura y acceso de medicamentos',
  tabs: { status: 'Estado', history: 'Historial', events: 'Eventos', control: 'Control' },
  demoBadge: 'Modo demostración',
  demoHint: 'Datos simulados. Configure Firebase para ver el termo real.',
  login: {
    title: 'Iniciar sesión',
    email: 'Correo',
    password: 'Contraseña',
    submit: 'Entrar',
    error: 'Correo o contraseña incorrectos',
    signOut: 'Cerrar sesión',
  },
  status: {
    inside: 'Interior',
    outside: 'Exterior',
    humidity: 'Humedad',
    dewPoint: 'Punto de rocío',
    occupancy: 'Ocupación',
    upperCompartment: 'Compartimento superior',
    lowerCompartment: 'Compartimento inferior',
    compartments: (upper: number | null, lower: number | null) =>
      `Arriba ${formatPercent(upper)}, abajo ${formatPercent(lower)}`,
    lid: 'Tapa',
    lock: 'Cerradura',
    fan: 'Ventilador',
    quality: 'Calidad',
    mkt: 'MKT',
    timeInRange: 'Tiempo en rango',
    autonomy: 'Autonomía',
    trend: 'Tendencia',
    open: 'Abierta',
    closed: 'Cerrada',
    locked: 'Bloqueada',
    unlocked: 'Desbloqueada',
    on: 'Encendido',
    off: 'Apagado',
    noData: 'Sin datos',
    stable: 'Estable',
    leavesRangeIn: (minutes: number) => `Sale de rango en ~${formatDuration(minutes)}`,
    entersRangeIn: (minutes: number) => `Entra al rango en ~${formatDuration(minutes)}`,
    updatedAgo: (seconds: number) => (seconds < 5 ? 'Actualizado ahora' : `Actualizado hace ${seconds} s`),
    uptime: (seconds: number) => `Termo en marcha hace ${formatDuration(Math.floor(seconds / 60))}`,
  },
  history: {
    title: 'Temperatura interior',
    ranges: { hour: '1 h', sixHours: '6 h', day: '24 h' },
    min: 'Mínima',
    max: 'Máxima',
    mean: 'Promedio',
    inRange: 'En rango',
    lost: 'Lecturas perdidas',
    empty: 'Aún no hay lecturas en este periodo',
  },
  events: {
    title: 'Eventos recientes',
    empty: 'Sin eventos todavía',
  },
  control: {
    title: 'Control remoto',
    unlockHint: 'Desbloquea 10 s para abrir la tapa',
    silenceHint: 'Calla el buzzer 5 min; la alarma sigue visible',
    profileTitle: 'Perfil de temperatura',
    confirmTitle: '¿Confirmar?',
    confirmUnlock: 'Se abrirá la cerradura del termo.',
    confirmProfile: 'Cambiar el perfil reinicia el pre-enfriamiento y las estadísticas.',
    confirm: 'Confirmar',
    cancel: 'Cancelar',
    sending: 'Enviando…',
    waiting: 'Esperando al termo…',
    done: 'Hecho',
    failed: 'El termo no respondió',
    offline: 'El termo está fuera de línea',
    active: 'Activo',
  },
} as const;

export function formatDuration(totalMinutes: number): string {
  if (totalMinutes < 60) return `${totalMinutes} min`;
  const hours = Math.floor(totalMinutes / 60);
  const rest = totalMinutes % 60;
  return rest === 0 ? `${hours} h` : `${hours} h ${rest} min`;
}

export function formatTimeAgo(elapsedMs: number): string {
  const seconds = Math.max(0, Math.round(elapsedMs / 1000));
  if (seconds < 10) return 'ahora';
  if (seconds < 60) return `hace ${seconds} s`;
  const minutes = Math.round(seconds / 60);
  if (minutes < 60) return `hace ${minutes} min`;
  const hours = Math.round(minutes / 60);
  if (hours < 24) return `hace ${hours} h`;
  return `hace ${Math.round(hours / 24)} d`;
}

export function formatCelsius(value: number | null, decimals = 1): string {
  return value === null ? '--' : `${value.toFixed(decimals)} °C`;
}

export function formatPercent(value: number | null): string {
  return value === null ? '--' : `${value} %`;
}

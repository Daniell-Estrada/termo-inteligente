#pragma once

namespace ui::es {

namespace oled {
constexpr const char* BOOT_TITLE = "Termo inteligente";
constexpr const char* BOOT_SUBTITLE = "Iniciando...";
constexpr const char* INSIDE_FORMAT = "%.1f C";
constexpr const char* INSIDE_UNKNOWN = "--.- C";
constexpr const char* ALARM_BANNER = "ALARMA";
constexpr const char* AMBIENT_FORMAT = "Afuera %.0fC  H %.0f%%";
constexpr const char* AMBIENT_UNKNOWN = "Afuera --C  H --%";
constexpr const char* LID_OPEN = "ABIERTA";
constexpr const char* LID_CLOSED = "cerrada";
constexpr const char* FAN_ON = "ON";
constexpr const char* FAN_OFF = "OFF";
constexpr const char* LID_FAN_FORMAT = "Tapa %s  Vent %s";
constexpr const char* ALARM_LINE_FORMAT = "! %s";
constexpr const char* UNLOCK_COUNTDOWN_FORMAT = "Abra la tapa: %lu s";
constexpr const char* PRECOOLING_FORMAT = "Enfriando... (> %.0f C)";
constexpr const char* OCCUPANCY_FORMAT = "Ocup %d%%  %s";
constexpr const char* LOCKED = "BLOQUEADO";
constexpr const char* UNLOCKED = "ABIERTO";
constexpr const char* ACCESS_GRANTED = "Acceso OK";
constexpr const char* ACCESS_DENIED = "Acceso DENEGADO";
constexpr const char* REMOTE_UNLOCK = "Acceso remoto";
constexpr const char* BUZZER_SILENCED = "Buzzer silenciado";
}

namespace alarm {
constexpr const char* OK = "OK";
constexpr const char* SENSOR_FAULT = "FALLA SENSOR";
constexpr const char* TEMP_HIGH = "TEMP ALTA";
constexpr const char* TEMP_LOW = "TEMP BAJA";
constexpr const char* DOOR_FORCED = "PUERTA FORZADA";
constexpr const char* DOOR_OPEN_TOO_LONG = "PUERTA ABIERTA";
}

namespace telegram {
constexpr const char* COMMAND_STATUS = "/estado";
constexpr const char* COMMAND_UNLOCK = "/abrir";
constexpr const char* COMMAND_SILENCE = "/silenciar";
constexpr const char* SOURCE_NAME = "Telegram";
constexpr const char* ONLINE = "✅ Termo inteligente en línea. Escriba /ayuda.";
constexpr const char* UNAUTHORIZED_FORMAT = "No autorizado. Su chat ID es %s";
constexpr const char* UNLOCK_REPLY = "Desbloqueando la cerradura por 10 s...";
constexpr const char* SILENCE_REPLY = "🔕 Buzzer silenciado 5 min. Las alarmas siguen activas en la pantalla.";
constexpr const char* HELP =
    "Termo inteligente 2–8 °C\n"
    "/estado – temperaturas, humedad, capacidad y tapa\n"
    "/abrir – desbloquear la cerradura 10 s\n"
    "/silenciar – apagar el buzzer 5 min\n"
    "/ayuda – esta lista";
constexpr const char* STATUS_INSIDE_FORMAT = "🌡️ Interior: %.1f °C (rango 2–8 °C)\n";
constexpr const char* STATUS_INSIDE_UNKNOWN = "🌡️ Interior: sin lectura (rango 2–8 °C)\n";
constexpr const char* STATUS_AMBIENT_FORMAT = "🌤️ Ambiente: %.1f °C · %.0f %% HR\n";
constexpr const char* STATUS_AMBIENT_UNKNOWN = "🌤️ Ambiente: sin lectura\n";
constexpr const char* STATUS_OCCUPANCY_FORMAT = "📦 Ocupación: %d %%\n";
constexpr const char* STATUS_LID_FORMAT = "🚪 Tapa: %s · Cerradura: %s\n";
constexpr const char* STATUS_FAN_FORMAT = "🌀 Ventilador: %s\n";
constexpr const char* STATUS_ALARM_FORMAT = "⚠️ Alarma: %s";
constexpr const char* STATUS_NO_ALARM = "✅ Sin alarmas";
constexpr const char* OPEN = "abierta";
constexpr const char* CLOSED = "cerrada";
constexpr const char* LOCKED = "bloqueada";
constexpr const char* UNLOCKED = "desbloqueada";
constexpr const char* ON = "encendido";
constexpr const char* OFF = "apagado";
constexpr const char* ACCESS_GRANTED_FORMAT = "🔓 Acceso autorizado: %s";
constexpr const char* ACCESS_DENIED_FORMAT = "⛔ Tarjeta no autorizada: %s";
constexpr const char* REMOTE_UNLOCK_FORMAT = "🔓 Apertura remota: %s";
constexpr const char* DOOR_FORCED = "🚨 La tapa se abrió sin autorización";
constexpr const char* CAPACITY_HIGH_FORMAT = "📦 La caja está casi llena: %s";
constexpr const char* ALARM_RAISED_FORMAT = "⚠️ ALARMA: %s\nTi = %s °C · Te = %s °C · Tapa %s";
constexpr const char* ALARM_CLEARED_FORMAT = "✅ El termo volvió a la normalidad. Ti = %s °C";
constexpr const char* UNKNOWN_VALUE = "--";
}

}

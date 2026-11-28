#pragma once

namespace ui::es {

namespace oled {
constexpr const char* LOCKED = "BLOQUEADO";
constexpr const char* UNLOCKED = "ABIERTO";
constexpr const char* ACCESS_GRANTED = "Acceso OK";
constexpr const char* ACCESS_DENIED = "Acceso DENEGADO";
constexpr const char* REMOTE_UNLOCK = "Apertura remota";
constexpr const char* SPLASH_TITLE = "TERMO";
constexpr const char* SPLASH_SUBTITLE = "Medicamentos seguros";
constexpr const char* SELF_TEST_TITLE = "Autodiagnostico";
constexpr const char* SELF_TEST_FAIL = "--";
constexpr const char* SELF_TEST_SUMMARY_FORMAT = "%d/%d componentes OK";
constexpr const char* PART_PROBE = "Sonda DS18B20";
constexpr const char* PART_AMBIENT = "Ambiente DHT11";
constexpr const char* PART_ULTRASONIC = "HC-SR04 arriba";
constexpr const char* PART_LOWER_ULTRASONIC = "HC-SR04 abajo";
constexpr const char* PART_RFID = "Lector RFID";
constexpr const char* PART_DISPLAY = "Pantalla OLED";
constexpr const char* PART_FAN = "Ventilador";
constexpr const char* PART_SERVO = "Cerradura";
constexpr const char* PART_BUZZER = "Buzzer";
constexpr const char* PAGE_INSIDE_FORMAT = "Interior %.0f-%.0fC";
constexpr const char* PAGE_TREND = "Tendencia 10 min";
constexpr const char* PAGE_AMBIENT = "Exterior";
constexpr const char* PAGE_QUALITY = "Calidad";
constexpr const char* PAGE_NETWORK = "Conexion";
constexpr const char* TEMPERATURE_FORMAT = "%.1f";
constexpr const char* TEMPERATURE_UNKNOWN = "--.-";
constexpr const char* TREND_FORMAT = "%+.2f C/min";
constexpr const char* TREND_UNKNOWN = "midiendo...";
constexpr const char* AMBIENT_TEMP_FORMAT = "Temp   %.1f C";
constexpr const char* AMBIENT_HUMIDITY_FORMAT = "Humedad %.0f %%";
constexpr const char* AMBIENT_DEW_FORMAT = "Rocio  %.1f C";
constexpr const char* AMBIENT_NO_DATA = "Sin lectura DHT11";
constexpr const char* OCCUPANCY_LABEL_FORMAT = "Ocupacion %d%%";
constexpr const char* COMPARTMENTS_FORMAT = "Sup %s  Inf %s";
constexpr const char* COMPARTMENT_PERCENT_FORMAT = "%d%%";
constexpr const char* COMPARTMENT_UNKNOWN = "--";
constexpr const char* MKT_FORMAT = "MKT     %.2f C";
constexpr const char* IN_RANGE_FORMAT = "En rango %.1f %%";
constexpr const char* MIN_MAX_FORMAT = "Min %.1f  Max %.1f";
constexpr const char* AUTONOMY_FORMAT = "Sale de rango ~%luh%02lu";
constexpr const char* AUTONOMY_STABLE = "Temperatura estable";
constexpr const char* WIFI_ONLINE_FORMAT = "WiFi  %d dBm";
constexpr const char* WIFI_OFFLINE = "WiFi  sin conexion";
constexpr const char* WIFI_DISABLED = "WiFi  no configurado";
constexpr const char* CLOUD_OK = "Nube  sincronizada";
constexpr const char* CLOUD_ERROR = "Nube  sin respuesta";
constexpr const char* CLOUD_DISABLED = "Nube  no configurada";
constexpr const char* TELEGRAM_ON = "Telegram activo";
constexpr const char* TELEGRAM_OFF = "Telegram apagado";
constexpr const char* UPTIME_FORMAT = "Encendido %luh%02lum";
constexpr const char* ALARM_TITLE = "ALARMA";
constexpr const char* ALARM_HINT = "Silencie desde Telegram";
constexpr const char* ALARM_SILENCED = "Buzzer silenciado";
constexpr const char* WELCOME_FORMAT = "Hola, %s";
constexpr const char* WELCOME_HINT = "Abra la tapa";
constexpr const char* DENIED_HINT = "Tarjeta no registrada";
constexpr const char* REMOTE_HINT = "Abierto desde";
constexpr const char* LID_OPEN_TITLE = "Tapa abierta";
constexpr const char* LID_TIMER_FORMAT = "%lu:%02lu / %lu:%02lu";
constexpr const char* LID_CLOSE_HINT = "Cierre pronto";
constexpr const char* UNLOCK_TITLE = "Desbloqueado";
constexpr const char* PRECOOLING_TITLE = "Enfriando";
constexpr const char* PRECOOLING_ETA_FORMAT = "Llega a %.0f C en ~%lu min";
constexpr const char* PRECOOLING_WAIT = "Calculando tiempo...";
constexpr const char* SAFE_RANGE_TITLE = "En rango";
constexpr const char* SAFE_RANGE_STORE_HINT = "Ya puede guardar";
constexpr const char* SAFE_RANGE_HINT_FORMAT = "%.0f-%.0f C alcanzado";
constexpr const char* ITEM_REMOVED_TITLE = "Retiro";
constexpr const char* ITEM_ADDED_TITLE = "Ingreso";
constexpr const char* ITEM_UPPER_LABEL = "Arriba";
constexpr const char* ITEM_UNKNOWN_PERSON = "Sin permiso";
constexpr const char* ITEM_LOWER_LABEL = "Abajo";
constexpr const char* ITEM_CHANGE_FORMAT = "%d%% > %d%%";
constexpr const char* SILENCED_TITLE = "Silencio 5 min";
constexpr const char* LOCKED_BY_TITLE = "Cerrado";
constexpr const char* LOCKED_BY_FORMAT = "por %s";
constexpr const char* PROFILE_TITLE = "Perfil";
constexpr const char* PROFILE_RANGE_FORMAT = "%.1f a %.1f C";
constexpr const char* LOCATE_TITLE = "Aqui estoy";
constexpr const char* LOCATE_HINT = "Localizando termo";
constexpr const char* FAN_TITLE = "Ventilador";
constexpr const char* FAN_AUTO = "Automatico";
constexpr const char* FAN_ON = "Encendido 30 min";
constexpr const char* FAN_OFF = "Apagado 30 min";
constexpr const char* CALIBRATED_TITLE = "Calibracion";
constexpr const char* CALIBRATED_FORMAT = "Sup %s  Inf %s";
constexpr const char* CALIBRATION_FAILED = "Sin lectura valida";
constexpr const char* STATS_RESET_TITLE = "Estadisticas";
constexpr const char* STATS_RESET_HINT = "Reiniciadas";
constexpr const char* SOUND_BACK_TITLE = "Sonido activo";
constexpr const char* REBOOT_TITLE = "Reiniciando";
}

namespace alarm {
constexpr const char* OK = "OK";
constexpr const char* SENSOR_FAULT = "FALLA SENSOR";
constexpr const char* TEMP_HIGH = "TEMP ALTA";
constexpr const char* TEMP_LOW = "TEMP BAJA";
constexpr const char* DOOR_FORCED = "TAPA FORZADA";
constexpr const char* DOOR_OPEN_TOO_LONG = "TAPA ABIERTA";
constexpr const char* AMBIENT_HOT = "CALOR EXTERIOR";
}

namespace telegram {
constexpr const char* COMMAND_STATUS = "/estado";
constexpr const char* COMMAND_UNLOCK = "/abrir";
constexpr const char* COMMAND_SILENCE = "/silenciar";
constexpr const char* COMMAND_COLD_CHAIN = "/perfil_2_8";
constexpr const char* COMMAND_CONTROLLED_ROOM = "/perfil_15_25";
constexpr const char* COMMAND_LOCK = "/bloquear";
constexpr const char* COMMAND_UNSILENCE = "/sonido";
constexpr const char* COMMAND_CALIBRATE = "/calibrar";
constexpr const char* COMMAND_FAN_AUTO = "/ventilador_auto";
constexpr const char* COMMAND_FAN_ON = "/ventilador_encender";
constexpr const char* COMMAND_FAN_OFF = "/ventilador_apagar";
constexpr const char* COMMAND_LOCATE = "/localizar";
constexpr const char* COMMAND_SELF_TEST = "/autotest";
constexpr const char* COMMAND_REBOOT = "/reiniciar";
constexpr const char* COMMAND_RESET_STATS = "/reiniciar_estadisticas";
constexpr const char* LOCK_REPLY = "Bloqueando la cerradura.";
constexpr const char* UNSILENCE_REPLY = "Sonido de alarmas reactivado.";
constexpr const char* CALIBRATE_REPLY = "Calibrando los sensores de nivel. El termo debe estar vacío y con la tapa cerrada.";
constexpr const char* FAN_AUTO_REPLY = "Ventilador en modo automático.";
constexpr const char* FAN_ON_REPLY = "Ventilador encendido por 30 min. Después vuelve a automático.";
constexpr const char* FAN_OFF_REPLY = "Ventilador apagado por 30 min. Después vuelve a automático.";
constexpr const char* LOCATE_REPLY = "El termo va a sonar y parpadear por 10 s.";
constexpr const char* SELF_TEST_REPLY = "Ejecutando el autodiagnóstico. El resultado llega en unos segundos.";
constexpr const char* REBOOT_REPLY = "Reiniciando el termo. Vuelve en línea en menos de un minuto.";
constexpr const char* RESET_STATS_REPLY = "Estadísticas reiniciadas: mínima, máxima, MKT y tiempo en rango empiezan de nuevo.";
constexpr const char* PROFILE_REPLY_FORMAT = "Cambiando al perfil %s.";
constexpr const char* PROFILE_COLD_CHAIN = "refrigerado (2 a 8 °C)";
constexpr const char* PROFILE_CONTROLLED_ROOM = "ambiente controlado (15 a 25 °C)";
constexpr const char* SOURCE_NAME = "Telegram";
constexpr const char* ONLINE = "Termo en línea. Escriba /ayuda para ver los comandos.";
constexpr const char* UNAUTHORIZED_FORMAT = "Este chat no está autorizado. Su chat ID es %s.";
constexpr const char* STALE_COMMAND_REPLY = "Esa orden llegó con retraso y no se ejecutó. Envíela de nuevo si todavía la necesita.";
constexpr const char* UNLOCK_REPLY = "Abriendo la cerradura. Tiene 10 s para abrir la tapa.";
constexpr const char* SILENCE_REPLY = "Buzzer en silencio por 5 min. La alarma sigue en la pantalla.";
constexpr const char* HELP =
    "Comandos del termo:\n"
    "/estado  temperaturas, humedad, ocupación y tapa\n"
    "/abrir  abre la cerradura por 10 s\n"
    "/silenciar  calla el buzzer por 5 min\n"
    "/perfil_2_8  medicamentos refrigerados, de 2 a 8 °C\n"
    "/perfil_15_25  medicamentos a temperatura ambiente, de 15 a 25 °C\n"
    "/bloquear  cierra la cerradura ya\n"
    "/sonido  reactiva el sonido de las alarmas\n"
    "/ventilador_auto  el ventilador vuelve a automático\n"
    "/ventilador_encender  enciende el ventilador 30 min\n"
    "/ventilador_apagar  apaga el ventilador 30 min\n"
    "/localizar  hace sonar el termo 10 s\n"
    "/autotest  revisa los componentes\n"
    "/calibrar  toma el termo vacío como 0 %\n"
    "/reiniciar_estadisticas  empieza una prueba nueva\n"
    "/reiniciar  reinicia el termo\n"
    "/ayuda  esta lista";
constexpr const char* STATUS_INSIDE_FORMAT = "Interior: %.1f °C (rango de %.0f a %.0f °C)\n";
constexpr const char* STATUS_INSIDE_UNKNOWN = "Interior: sin lectura (rango de %.0f a %.0f °C)\n";
constexpr const char* STATUS_AMBIENT_FORMAT = "Exterior: %.1f °C, humedad %.0f %%\n";
constexpr const char* STATUS_AMBIENT_UNKNOWN = "Exterior: sin lectura\n";
constexpr const char* STATUS_OCCUPANCY_FORMAT = "Ocupación: %d %% (arriba %s, abajo %s)\n";
constexpr const char* STATUS_COMPARTMENT_FORMAT = "%d %%";
constexpr const char* STATUS_COMPARTMENT_UNKNOWN = "sin lectura";
constexpr const char* STATUS_LID_FORMAT = "Tapa %s, cerradura %s\n";
constexpr const char* STATUS_FAN_FORMAT = "Ventilador %s\n";
constexpr const char* STATUS_ALARM_FORMAT = "Alarma: %s";
constexpr const char* STATUS_NO_ALARM = "Sin alarmas";
constexpr const char* OPEN = "abierta";
constexpr const char* CLOSED = "cerrada";
constexpr const char* LOCKED = "bloqueada";
constexpr const char* UNLOCKED = "desbloqueada";
constexpr const char* ON = "encendido";
constexpr const char* OFF = "apagado";
constexpr const char* ACCESS_GRANTED_FORMAT = "Acceso autorizado: %s.";
constexpr const char* ACCESS_DENIED_FORMAT = "Tarjeta rechazada: %s.";
constexpr const char* REMOTE_UNLOCK_FORMAT = "Apertura remota desde %s.";
constexpr const char* BUZZER_SILENCED_FORMAT = "Buzzer silenciado por 5 min desde %s.";
constexpr const char* PROFILE_CHANGED_BY_FORMAT = "Perfil cambiado a %s desde %s.";
constexpr const char* PROFILE_LABEL_FORMAT = "%s (%s a %s °C)";
constexpr const char* BUZZER_RESUMED_FORMAT = "Sonido de alarmas reactivado desde %s.";
constexpr const char* FAN_MODE_FORMAT = "Ventilador %s desde %s.";
constexpr const char* FAN_MODE_EXPIRED = "El ventilador volvió a modo automático.";
constexpr const char* FAN_MODE_AUTO = "en automático";
constexpr const char* FAN_MODE_ON = "encendido por 30 min";
constexpr const char* FAN_MODE_OFF = "apagado por 30 min";
constexpr const char* CALIBRATED_FORMAT = "Sensores de nivel calibrados desde %s. Vacío: arriba %s cm, abajo %s cm.";
constexpr const char* CALIBRATION_FAILED_FORMAT =
    "No se pudo calibrar desde %s: cierre la tapa y espere unos segundos con el termo vacío.";
constexpr const char* NOT_CALIBRATED = "sin cambio";
constexpr const char* STATS_RESET_FORMAT = "Estadísticas reiniciadas desde %s.";
constexpr const char* REBOOT_FORMAT = "Reinicio pedido desde %s.";
constexpr const char* STATUS_FAN_MANUAL_FORMAT = "Ventilador %s (manual)\n";
constexpr const char* SOURCE_APP_FORMAT = "la app (%s)";
constexpr const char* SOURCE_SERIAL = "el puerto serie";
constexpr const char* ITEM_REMOVED_BY_FORMAT = "%s retiró medicamento%s: la ocupación bajó %d %%.";
constexpr const char* ITEM_ADDED_BY_FORMAT = "%s ingresó medicamento%s: la ocupación subió %d %%.";
constexpr const char* ITEM_IN_UPPER = " del compartimento de arriba";
constexpr const char* ITEM_IN_LOWER = " del compartimento de abajo";
constexpr const char* ITEM_INTO_UPPER = " en el compartimento de arriba";
constexpr const char* ITEM_INTO_LOWER = " en el compartimento de abajo";
constexpr const char* UNKNOWN_PERSON = "Alguien sin permiso";
constexpr const char* STATUS_PROFILE_FORMAT = "Perfil: %s\n";
constexpr const char* STATUS_IN_RANGE_FORMAT = "Tiempo en rango: %.1f %%\n";
constexpr const char* ALARM_SENSOR_FAULT = "falla de la sonda interior";
constexpr const char* ALARM_TEMP_HIGH = "temperatura alta";
constexpr const char* ALARM_TEMP_LOW = "temperatura baja";
constexpr const char* ALARM_DOOR_FORCED = "tapa forzada";
constexpr const char* ALARM_DOOR_OPEN_TOO_LONG = "tapa abierta demasiado tiempo";
constexpr const char* ALARM_AMBIENT_HOT = "calor exterior extremo";
constexpr const char* DOOR_FORCED = "Alguien abrió la tapa sin tarjeta.";
constexpr const char* CAPACITY_HIGH_FORMAT = "La caja está casi llena (%s).";
constexpr const char* ALARM_RAISED_FORMAT = "Alarma: %s. Interior %s °C, exterior %s °C, tapa %s.";
constexpr const char* ALARM_CLEARED_FORMAT = "La alarma terminó. Interior %s °C.";
constexpr const char* UNKNOWN_VALUE = "--";
constexpr const char* SAFE_RANGE_REACHED = "El termo entró al rango de %.0f a %.0f °C.";
constexpr const char* SELF_TEST_FORMAT = "Autodiagnóstico al encender: %s componentes OK.";
}

}

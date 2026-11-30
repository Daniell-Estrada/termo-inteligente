TITLE = "Prueba de punta a punta del termo"
PASS = "OK  "
FAIL = "FALLA"
SUMMARY = "{passed}/{total} verificaciones correctas"
MISSING_CREDENTIALS = (
    "Defina E2E_EMAIL y E2E_PASSWORD con un usuario autorizado de Firebase."
)

CURRENT_FRESH = "El ESP32 publica el estado en vivo ({age:.1f} s de antigüedad)"
CURRENT_SCHEMA = "El estado cumple el contrato v3 ({missing})"
ANONYMOUS_DENIED = "Las reglas rechazan la lectura anónima (HTTP {status})"
USER_CAN_READ = "El usuario autorizado puede leer (HTTP {status})"
FOREIGN_UID_DENIED = (
    "Las reglas rechazan un comando a nombre de otro usuario (HTTP {status})"
)
COMMAND_CONFIRMED = "{command}: confirmado por el termo en {latency:.1f} s ({event})"
COMMAND_TIMEOUT = "{command}: el termo no confirmó en {timeout} s"
PROFILE_APPLIED = "El estado en vivo refleja el perfil {profile}"
CARD_EVENT = "Tarjeta {uid}: evento {event}"
CARD_TIMEOUT = "Tarjeta {uid}: no llegó {event}"
DEVICE_OFFLINE = (
    "El termo está fuera de línea: se omiten las pruebas que pasan por la placa."
)
HISTORY_SEQUENCE = "El historial avanza: {count} lecturas recientes, {missing} perdidas"

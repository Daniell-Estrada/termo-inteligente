# Contrato de datos del termo inteligente (esquema v3)

Este documento describe lo que el ESP32 escribe y lee en Firebase Realtime Database. Firmware y app móvil usan las mismas rutas y los mismos nombres de campo.

- **Firmware:** la fuente de verdad está en `firmware/lib/thermo_core/src/contract.h` y `json_serializer.cpp`.
- **Web y app:** las mismas definiciones viven en `packages/contract`.
- **Prueba cruzada:** las pruebas nativas del firmware generan los JSON de ejemplo en `packages/contract/fixtures/`, y las pruebas del paquete TypeScript los validan. Si un lado cambia un campo y el otro no, alguna de las dos falla.

Reglas para cambiar el esquema:

- Agregar un campo no rompe a los clientes.
- Quitar o renombrar uno obliga a subir `SCHEMA_VERSION` y a actualizar este archivo.

Todas las claves, rutas y códigos están en inglés. Los textos que ve el usuario se traducen en cada cliente desde su catálogo en español.

## Rutas

| Ruta | Quién escribe | Frecuencia | Uso |
|---|---|---|---|
| `/thermo/current` | ESP32 (`PUT`) | cada 5 s | Estado en vivo |
| `/thermo/history/{id}` | ESP32 (`POST`) | cada 30 s | Gráficas, % en rango, análisis P2 y P5 |
| `/thermo/events/{id}` | ESP32 (`POST`) | cuando ocurre | Accesos, tapa, alarmas, capacidad, trazabilidad |
| `/thermo/commands/{id}` | App (`push`) | a pedido | Órdenes remotas; el ESP32 las lee cada 2 s y las borra |
| `/thermo/profiles/{id}` | App (`set`) | a pedido | Perfiles de temperatura personalizados (hasta 8) |
| `/users/{uid}` | Administrador | manual | Usuarios autorizados de la app y su nombre visible |

`{id}` es la clave automática de Firebase. Las claves salen ordenadas por tiempo, así que `orderByKey()` con `limitToLast(n)` devuelve las últimas `n` entradas.

## Lectura (`/thermo/current` y `/thermo/history`)

| Campo | Tipo | Unidad | Significado |
|---|---|---|---|
| `v` | entero | | Versión del esquema (3) |
| `ts` | entero | ms UTC | Hora del servidor de Firebase |
| `seq` | entero | | Número de la lectura de historial desde el último reinicio. Los huecos en `seq` son lecturas perdidas (prueba P7) |
| `t_in` | decimal o `null` | °C | Temperatura interna (DS18B20). `null` si la sonda falla |
| `t_out` | decimal o `null` | °C | Temperatura exterior (DHT11) |
| `hum` | entero o `null` | % | Humedad relativa exterior |
| `dew_point` | decimal o `null` | °C | Punto de rocío exterior (fórmula de Magnus) |
| `dist` | decimal o `null` | cm | Distancia del HC-SR04 de arriba (compartimento superior) |
| `dist_lower` | decimal o `null` | cm | Distancia del HC-SR04 de abajo (compartimento inferior, bajo el divisor de palillos) |
| `occupancy` | entero | % | Ocupación de la caja: promedio de los compartimentos que tienen lectura |
| `occupancy_upper` | entero o `null` | % | Ocupación del compartimento superior |
| `occupancy_lower` | entero o `null` | % | Ocupación del compartimento inferior |
| `door_open` | booleano | | Tapa abierta |
| `fan_on` | booleano | | Ventilador encendido |
| `locked` | booleano | | Cerradura bloqueada |
| `alarm` | booleano | | Hay una alarma activa |
| `alarm_reason` | texto | | `OK`, `TEMP_HIGH`, `TEMP_LOW`, `DOOR_FORCED`, `DOOR_OPEN_TOO_LONG`, `SENSOR_FAULT` o `AMBIENT_HOT` (exterior > 35 °C; se apaga por debajo de 33 °C) |
| `sensor_error` | booleano | | El DS18B20 no responde |
| `t_min`, `t_max` | decimal o `null` | °C | Mínima y máxima interna desde el arranque |
| `mkt` | decimal o `null` | °C | Temperatura cinética media (*mean kinetic temperature*) con ΔH/R = 10 000 K |
| `trend` | decimal o `null` | °C/min | Pendiente de la temperatura interna en los últimos ~10 min |
| `eta_min` | entero o `null` | min | Estando en rango, tiempo estimado hasta salir del rango |
| `eta_safe_min` | entero o `null` | min | Estando fuera de rango, tiempo estimado hasta entrar |
| `in_range_pct` | decimal | % | Porcentaje del tiempo con la temperatura dentro del rango del perfil activo |
| `profile` | texto | | Id del perfil activo: `COLD_CHAIN` (refrigerado, 2 a 8 °C), `CONTROLLED_ROOM` (ambiente controlado, 15 a 25 °C) o el id de un perfil personalizado |
| `profile_name` | texto | | Nombre visible del perfil activo |
| `safe_min`, `safe_max` | decimal | °C | Límites del rango seguro del perfil activo |
| `silenced` | booleano | | El buzzer está silenciado |
| `fan_mode` | texto | | `AUTO`, `ON` u `OFF`. El modo manual vuelve solo a `AUTO` a los 30 min |
| `locating` | booleano | | El termo está sonando para que lo encuentren (10 s) |
| `uptime` | entero | s | Tiempo desde el último reinicio del ESP32 |

El termo está **fuera de línea** si el `ts` de `/thermo/current` tiene más de 30 s de antigüedad.

Ejemplo (generado por las pruebas del firmware):

```json
{"v":3,"ts":1795800000000,"seq":7,"t_in":5.12,"t_out":24.0,"hum":61,"dew_point":null,"dist":8.9,
 "dist_lower":12.4,"occupancy":23,"occupancy_upper":30,"occupancy_lower":16,"door_open":false,"fan_on":false,
 "locked":true,"alarm":false,"alarm_reason":"OK","sensor_error":false,"t_min":null,"t_max":null,"mkt":null,
 "trend":null,"eta_min":null,"eta_safe_min":null,"in_range_pct":0.0,"profile":"COLD_CHAIN",
 "profile_name":"Refrigerado","safe_min":2.0,"safe_max":8.0,"silenced":true,"fan_mode":"ON","locating":false,
 "uptime":3605}
```

## Evento (`/thermo/events`)

| Campo | Tipo | Significado |
|---|---|---|
| `v` | entero | Versión del esquema |
| `ts` | entero (ms UTC) | Hora del servidor |
| `type` | texto | Tipo de evento (tabla siguiente) |
| `detail` | texto | Dato adicional; puede venir vacío |

| `type` | `detail` | Cuándo |
|---|---|---|
| `SYSTEM_STARTED` | vacío | Al encender |
| `SELF_TEST` | `pasados/total`, por ejemplo `8/8` | Al terminar el autodiagnóstico de arranque |
| `ACCESS_GRANTED` | titular de la tarjeta | Tarjeta autorizada |
| `ACCESS_DENIED` | UID de la tarjeta | Tarjeta no registrada |
| `REMOTE_UNLOCK` | origen: `Telegram` o `App/<nombre>` | Apertura remota |
| `BUZZER_SILENCED` | origen | Buzzer silenciado 5 min |
| `DOOR_OPENED` | usuario que desbloqueó | Tapa abierta con permiso |
| `DOOR_FORCED` | vacío | Tapa abierta sin permiso |
| `DOOR_CLOSED` | vacío | Tapa cerrada |
| `LOCKED` | titular de la tarjeta que la cerró, o vacío si se bloqueó sola | La cerradura volvió a bloquearse |
| `ALARM_RAISED` | código de `alarm_reason` | La alarma se mantuvo 3 s |
| `ALARM_CLEARED` | código de la alarma que terminó | Volvió a la normalidad. Las alarmas de temperatura interior tienen histéresis de 0,5 °C: con el perfil de 15 a 25 °C, `TEMP_HIGH` se apaga en 24,5 °C y `TEMP_LOW` en 15,5 °C |
| `SAFE_RANGE_REACHED` | vacío | Primera vez que entra al rango tras encender o tras cambiar de perfil |
| `PROFILE_CHANGED` | `<id del perfil> <origen>`, por ejemplo `COLD_CHAIN Telegram` | Se cambió el perfil de temperatura |
| `CAPACITY_HIGH` | porcentaje, por ejemplo `92%` | Ocupación ≥ 90 % |
| `CAPACITY_NORMAL` | porcentaje | Ocupación < 80 % |
| `ITEM_REMOVED` | `<usuario> -<n>% <compartimento>` | Al cerrar la tapa la ocupación del compartimento bajó 10 % o más |
| `ITEM_ADDED` | `<usuario> +<n>% <compartimento>` | Al cerrar la tapa la ocupación del compartimento subió 10 % o más |
| `BUZZER_RESUMED` | origen | Se canceló el silencio del buzzer |
| `FAN_MODE_CHANGED` | `<modo> <origen>`, por ejemplo `ON App/Daniell`. Sin origen cuando el modo manual terminó solo | Cambió el modo del ventilador |
| `SENSORS_CALIBRATED` | `<vacío arriba> <vacío abajo> <origen>` en cm, `?` si ese compartimento no se pudo calibrar | Calibración remota de los sensores de nivel |
| `LOCATE_STARTED` | origen | El termo suena y parpadea 10 s |
| `STATS_RESET` | origen | Mínima, máxima, MKT y tiempo en rango empiezan de nuevo |
| `REBOOT_REQUESTED` | origen | El ESP32 se reinicia 4 s después |

En `ITEM_REMOVED` e `ITEM_ADDED` el compartimento es `UPPER` (arriba) o `LOWER` (abajo); los eventos anteriores al segundo sensor no lo traen. El cambio se calcula cuando hay 5 lecturas nuevas del compartimento después de cerrar la tapa, para que la mano o el movimiento de la tapa no alteren el valor. El usuario es `?` si la tapa se abrió sin permiso. Este dato da trazabilidad de quién retiró o ingresó medicamento.

## Comando (`/thermo/commands`)

| Campo | Tipo | Regla |
|---|---|---|
| `type` | texto | `UNLOCK`, `LOCK`, `SILENCE`, `UNSILENCE`, `USE_COLD_CHAIN`, `USE_CONTROLLED_ROOM`, `USE_PROFILE`, `FAN_AUTO`, `FAN_ON`, `FAN_OFF`, `CALIBRATE`, `LOCATE`, `SELF_TEST`, `RESET_STATS` o `REBOOT` |
| `profile` | objeto | Solo con `USE_PROFILE`: `id` (letras, números o `_`, hasta 15), `name` (1 a 20 caracteres), `min` y `max` en °C entre -10 y 40, con al menos 2 °C de diferencia |
| `uid` | texto | Debe ser el `auth.uid` de quien escribe |
| `by` | texto | Nombre visible; debe coincidir con `/users/{uid}/name` |
| `ts` | entero | `ServerValue.TIMESTAMP` |

El ESP32 ejecuta cada comando, lo borra y publica el evento correspondiente con `App/<by>` como origen. La app sabe que su orden se cumplió cuando ve ese evento:

| Comando | Evento que lo confirma |
|---|---|
| `UNLOCK` / `LOCK` | `REMOTE_UNLOCK` / `LOCKED` |
| `SILENCE` / `UNSILENCE` | `BUZZER_SILENCED` / `BUZZER_RESUMED` |
| `USE_COLD_CHAIN`, `USE_CONTROLLED_ROOM`, `USE_PROFILE` | `PROFILE_CHANGED` con el id del perfil |
| `FAN_AUTO`, `FAN_ON`, `FAN_OFF` | `FAN_MODE_CHANGED` con el modo |
| `CALIBRATE` | `SENSORS_CALIBRATED` |
| `LOCATE` | `LOCATE_STARTED` |
| `SELF_TEST` | `SELF_TEST` |
| `RESET_STATS` | `STATS_RESET` |
| `REBOOT` | `REBOOT_REQUESTED` |

El comando lleva los datos del perfil, así el ESP32 no necesita leer `/thermo/profiles`. Guarda el perfil activo en su memoria y lo recupera al reiniciar, aunque no haya internet. Los umbrales del ventilador de un perfil personalizado se calculan solos: se enciende al 70 % del rango y se apaga al 50 %. `CALIBRATE` solo funciona con la tapa cerrada y el termo vacío; el nuevo vacío también queda guardado en el ESP32.

## Perfil personalizado (`/thermo/profiles`)

| Campo | Tipo | Regla |
|---|---|---|
| `name` | texto | 1 a 20 caracteres |
| `min`, `max` | decimal | °C entre -10 y 40, con `max - min ≥ 2` |
| `by` | texto | Debe coincidir con `/users/{uid}/name` |
| `ts` | entero | `ServerValue.TIMESTAMP` |

La clave es el id del perfil. No puede ser `COLD_CHAIN` ni `CONTROLLED_ROOM`, que son los perfiles predefinidos y no se guardan en la base de datos.

## Campos nulos

Firebase no guarda las claves con valor `null`. Un campo que el firmware publica como `null` (por ejemplo `t_in` cuando falla la sonda) llega a los clientes como **ausente**, y los clientes deben tratar "ausente" igual que `null`. El esquema de `@thermo/contract` ya lo hace con `default(null)`.

El campo `seq` vuelve a empezar en 1 en cada reinicio del ESP32. Para contar lecturas perdidas hay que ordenar por `ts` y tratar una bajada de `seq` como un tramo nuevo, no como pérdida.

## Notas para la app móvil

- **Lectura:** escuchar `/thermo/current` en tiempo real con el SDK de Firebase. No hace falta consultar periódicamente.
- **Acceso:** las reglas solo permiten leer a usuarios autenticados que estén en `/users`. El ESP32 escribe con el secreto de la base de datos.
- **Notificaciones push (FCM):** quedan fuera del alcance (ver `docs/adr/0004-sin-notificaciones-push.md`). Las alertas inmediatas siguen llegando por Telegram.

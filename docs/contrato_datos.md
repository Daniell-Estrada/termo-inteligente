# Contrato de datos del termo inteligente

Este documento describe lo que el ESP32 escribe en Firebase Realtime Database. La página web y la futura app móvil leen de aquí, así que cualquier cambio en el firmware que quite o renombre un campo debe subir `ESQUEMA_DATOS` (constante en `termo_v3_oled.ino`) y actualizar este archivo. Agregar campos nuevos no rompe a los clientes y no obliga a subir la versión.

Versión actual del esquema: **2**.

## Rutas

| Ruta | Método del ESP32 | Frecuencia | Uso |
|---|---|---|---|
| `/termo/actual` | `PUT` (reemplaza) | cada 5 s | Estado en vivo |
| `/termo/historial/{id}` | `POST` (agrega) | cada 30 s | Gráficas y porcentaje de tiempo en rango |
| `/termo/eventos/{id}` | `POST` (agrega) | cuando ocurre | Accesos, aperturas, alarmas y capacidad |

`{id}` es la clave automática de Firebase. Las claves salen ordenadas por tiempo, así que `orderByKey()` con `limitToLast(n)` devuelve las últimas `n` lecturas o eventos.

## Lectura (`/termo/actual` y `/termo/historial`)

| Campo | Tipo | Unidad | Significado |
|---|---|---|---|
| `v` | entero | | Versión del esquema. Desde la versión 2 |
| `ts` | entero | ms desde 1970 (UTC) | Hora del servidor de Firebase. El ESP32 no tiene reloj, así que no hay hora local en el dispositivo |
| `t_int` | decimal | °C | Temperatura interna (DS18B20). Es la variable controlada; el rango seguro es de 2 a 8 °C |
| `t_ext` | decimal | °C | Temperatura exterior (DHT11, lateral izquierdo de la caja) |
| `hum` | entero | % | Humedad relativa exterior (DHT11) |
| `dist` | decimal | cm | Distancia que mide el HC-SR04 #1 (arriba, inclinado 30°) |
| `dist2` | decimal | cm | Distancia que mide el HC-SR04 #2 (horizontal). Desde la versión 2 |
| `ocup` | entero | % | Ocupación de la caja: el mayor de los dos porcentajes |
| `puerta` | 0 / 1 | | 1 = tapa abierta (reed switch) |
| `ventilador` | 0 / 1 | | 1 = ventilador encendido |
| `cerradura` | 0 / 1 | | 1 = bloqueada (servo cerrado) |
| `alarma` | 0 / 1 | | 1 = hay una alarma activa |
| `motivo` | texto | | `OK`, `TEMP ALTA`, `TEMP BAJA`, `PUERTA ABIERTA`, `PUERTA FORZADA` o `FALLA SENSOR` |
| `error_sensor` | 0 / 1 | | 1 = el DS18B20 no responde |
| `uptime` | entero | s | Tiempo desde el último reinicio del ESP32 |

Cómo saber si el termo está fuera de línea: si `ts` de `/termo/actual` tiene más de 15 s de antigüedad, el ESP32 dejó de publicar. La página web usa ese criterio.

Ejemplo:

```json
{
  "v": 2, "ts": 1795800000000,
  "t_int": 5.12, "t_ext": 24.0, "hum": 61,
  "dist": 22.4, "dist2": 17.8, "ocup": 13,
  "puerta": 0, "ventilador": 0, "cerradura": 1,
  "alarma": 0, "motivo": "OK", "error_sensor": 0, "uptime": 3605
}
```

## Evento (`/termo/eventos`)

| Campo | Tipo | Significado |
|---|---|---|
| `ts` | entero (ms UTC) | Hora del servidor |
| `tipo` | texto | Tipo de evento, de la tabla siguiente |
| `detalle` | texto | Dato extra, puede venir vacío |

| `tipo` | `detalle` |
|---|---|
| `SISTEMA_INICIADO` | vacío |
| `ACCESO_OK` | nombre de la tarjeta |
| `ACCESO_DENEGADO` | UID de la tarjeta |
| `ACCESO_REMOTO` | origen (Telegram) |
| `PUERTA_ABIERTA` | usuario que abrió |
| `PUERTA_FORZADA` | vacío (se abrió sin tarjeta) |
| `PUERTA_CERRADA` | vacío |
| `CERRADURA_BLOQUEADA` | vacío |
| `ALARMA` | motivo |
| `ALARMA_FIN` | motivo |
| `CAPACIDAD_ALTA` | porcentaje, por ejemplo `92%` |
| `CAPACIDAD_NORMAL` | porcentaje |

## Notas para la app móvil

- La app debe leer con el SDK oficial de Firebase (Flutter: `firebase_database`; React Native: `@react-native-firebase/database`) y escuchar `/termo/actual` en tiempo real. No hace falta consultar cada cierto tiempo.
- Las reglas de la opción B (`reglas_firebase_opcion_B_sin_secreto.json`) dejan escribir a cualquiera que conozca la URL. Sirven para la demostración del curso, no para una app publicada. Para la app conviene la opción A y activar Firebase Authentication, de modo que solo los usuarios con sesión puedan leer.
- Hoy los comandos remotos (`/estado`, `/abrir`, `/silenciar`) solo llegan por Telegram. Si la app debe abrir la cerradura, la propuesta es una ruta `/termo/comandos` donde la app escribe y el ESP32 lee y borra. Eso todavía no está implementado en el firmware, y las reglas deben permitir escribir ahí solo a usuarios autenticados.
- Las alertas push (FCM) requieren un servidor o una Cloud Function que escuche `/termo/eventos`. El ESP32 no puede enviarlas por sí mismo de forma segura.

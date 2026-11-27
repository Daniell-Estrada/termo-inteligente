# Termo inteligente – Guía para dejar todo funcionando

Contenido de la carpeta:

| Archivo | Para qué sirve |
|---|---|
| `termo_inteligente_iot/termo_inteligente_iot.ino` | Código del ESP32: control, Firebase y Telegram |
| `web/index.html` | Página web (dashboard) que lee Firebase en tiempo real |
| `web/reglas_firebase_opcion_A_con_secreto.json` | Reglas si usan el secreto de la base de datos (más seguro) |
| `web/reglas_firebase_opcion_B_sin_secreto.json` | Reglas si no encuentran el secreto (más rápido) |

Orden recomendado: **1 Firebase → 2 Telegram → 3 ESP32 → 4 Página web → 5 Prueba completa**.

---

## 1. Firebase (unos 10 min)

1. Entren a <https://console.firebase.google.com> con una cuenta de Google y creen un proyecto (por ejemplo `termo-inteligente`). Google Analytics no hace falta.
2. En el menú: **Compilación → Realtime Database → Crear base de datos**. Ubicación: Estados Unidos. Modo: **bloqueado**.
3. Copien la URL que aparece arriba de los datos, por ejemplo `https://termo-inteligente-default-rtdb.firebaseio.com` (sin `/` al final). Va en el ESP32 (`FIREBASE_URL`) y en la página (`DATABASE_URL`).
4. Pestaña **Reglas**: peguen el contenido de una de las dos opciones y den **Publicar**.
   - **Opción A (recomendada):** ⚙️ **Configuración del proyecto → Cuentas de servicio → Secretos de la base de datos → Mostrar**. Copien el secreto en `FIREBASE_AUTH` y usen `reglas_firebase_opcion_A_con_secreto.json`. Solo el ESP32 puede escribir.
   - **Opción B:** si no aparece el secreto, dejen `FIREBASE_AUTH = ""` y usen `reglas_firebase_opcion_B_sin_secreto.json`. Cualquiera que conozca la URL podría escribir datos; sirve para la demostración del curso.

## 2. Bot de Telegram (unos 5 min)

1. En Telegram busquen **@BotFather**, escriban `/newbot`, pongan nombre y usuario (debe terminar en `bot`). Copien el **token** en `BOT_TOKEN`.
2. Para que los tres reciban las alertas: creen un **grupo**, agreguen el bot y, después de cargar el código (paso 3), escriban `/ayuda` en el grupo. El bot responde *"No autorizado. Su chat ID es -100…"*. Copien ese número (con el `-`) en `CHAT_ID` y vuelvan a cargar el código.

## 3. ESP32

1. Arduino IDE → placa **ESP32 Dev Module** (paquete *esp32* de Espressif instalado).
2. Librerías: OneWire, DallasTemperature, LiquidCrystal I2C (Frank de Brabander), ESP32Servo 3.x, DHT sensor library, Adafruit Unified Sensor, MFRC522 (GithubCommunity), UniversalTelegramBot (Brian Lough), ArduinoJson (Benoit Blanchon).
3. Llenen la sección **1. DATOS QUE DEBEN LLENAR** del código: Wi-Fi, token, chat ID, URL y secreto de Firebase.
4. Carguen el código y abran el monitor serie a **115200**. Deben ver:
   - `LCD encontrada en la dirección 0x27` (o 0x3F)
   - `RC522 detectado, versión 0x92` (en clones puede ser otro número; lo importante es que no diga AVISO)
   - `Wi-Fi conectado, IP: …`
   - En Telegram: *"✅ Termo inteligente en línea"*.
5. **Registrar las tarjetas:** pasen la tarjeta y el llavero, copien el `UID leido: …` del monitor serie en `UIDS_AUTORIZADOS` y vuelvan a cargar.
6. **Calibrar la capacidad:** con la caja vacía y la tapa cerrada, miren la columna `dist_cm` del CSV y pongan ese valor en `DIST_VACIA`.

**Wi-Fi:** el ESP32 solo usa redes de **2,4 GHz** y no sirve con redes que piden usuario o página de ingreso (como la de la universidad). Usen el **punto de acceso del celular**.

## 4. Página web

1. Abran `web/index.html` con un editor y peguen la URL de Firebase en `DATABASE_URL`.
2. Ábranla con doble clic en el navegador. Con `index.html?demo=1` se ve un ejemplo con datos inventados, útil para revisar la página sin el ESP32.
3. Para tener un enlace público (por ejemplo para la profesora): súbanla a su repositorio de GitHub y activen **Settings → Pages**, o usen Firebase Hosting.

La página muestra el estado en vivo (cada 5 s), la gráfica del historial (una lectura cada 30 s) con la franja de 2 °C a 8 °C, el **porcentaje de tiempo en rango** (criterio de la prueba P2: ≥ 95 %), los eventos y botones para **descargar el historial y los eventos en CSV** para Excel.

## 5. Prueba completa (lista de chequeo)

| Prueba | Resultado esperado |
|---|---|
| Calentar la sonda con la mano | Ventilador ON a 6 °C; > 8 °C alarma en LCD, buzzer, Telegram y página |
| Meter la sonda en agua con hielo | Ventilador OFF a 4 °C; < 2 °C alarma TEMP BAJA |
| Pasar tarjeta registrada y abrir la tapa | Servo desbloquea, evento en la página, mensaje en Telegram |
| Pasar tarjeta desconocida | Tono grave, "Tarjeta no autorizada" en Telegram |
| Abrir la tapa sin tarjeta | Alarma PUERTA FORZADA |
| Dejar la tapa abierta más de 60 s | Alarma PUERTA ABIERTA |
| `/estado`, `/abrir`, `/silenciar` en Telegram | Responde el estado, desbloquea 10 s, silencia el buzzer 5 min |
| Poner objetos bajo el HC-SR04 | Sube la ocupación; desde 90 % aviso "caja casi llena" |
| Apagar el Wi-Fi del celular | El control sigue funcionando; la página marca "Fuera de línea" |

## Problemas comunes

| Síntoma | Solución |
|---|---|
| Firebase responde código 401 | Secreto mal copiado o reglas equivocadas (paso 1.4) |
| Firebase responde -1 o -11 | Sin Internet en la red; revisen el punto de acceso |
| El bot no responde pero hay Wi-Fi | Cambien `clienteTelegram.setCACert(...)` por `clienteTelegram.setInsecure();` |
| La página dice "Fuera de línea" | El ESP32 no está enviando: miren el monitor serie |
| Temperatura interior 85 °C o "sin lectura" | Falta la resistencia de 4,7 kΩ del DS18B20 o el cable DATA está suelto |
| La tapa sale al revés | `PUERTA_ABIERTA_EN_ALTO = false` |
| El ESP32 se reinicia al mover el servo | El servo debe ir al adaptador de 6 V, con las tierras unidas |

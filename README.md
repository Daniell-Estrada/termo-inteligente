# Termo inteligente para medicamentos termosensibles

Proyecto final de **Automatización y Control de Procesos** y **Fundamentos de IoT** (Universidad de Caldas).

Equipo: Juan Manuel Carmona, Camilo Botero y Daniel Estrada.

Un termo con ESP32 que mantiene medicamentos dentro de su rango de temperatura, controla quién lo abre y avisa en tiempo real. Tiene tres partes:

- **Firmware del ESP32:** mide, controla el ventilador, abre la cerradura con tarjeta y publica todo en Firebase.
- **App móvil:** muestra el estado y el historial, y manda órdenes remotas.
- **Bot de Telegram:** avisa alarmas y accesos, y acepta comandos.

```
 Sensores ─┐                       ┌─► App móvil (Android)
 RFID ─────┼─► ESP32 ─► Firebase ──┤
 Tapa ─────┘     │    Realtime DB  └─► Historial y eventos
                 ├─► Ventilador, cerradura, buzzer, OLED
                 └─► Bot de Telegram
```

## Qué hace

- **Temperatura:** controla el ventilador con histéresis según el perfil activo. Calcula mínima, máxima, tendencia, MKT y el tiempo en rango, y estima cuánto falta para salir del rango.
- **Perfiles:**
  - Refrigerado (2 a 8 °C).
  - Ambiente controlado (15 a 25 °C).
  - Hasta 8 perfiles personalizados, creados desde la app.

  El perfil activo queda guardado en el ESP32 y sigue funcionando sin internet.
- **Acceso:** cerradura con servo y lector RFID. Detecta si la tapa se abrió sin permiso y registra quién la abrió.
- **Ocupación:** un sensor ultrasónico por compartimento. Al cerrar la tapa registra quién ingresó o retiró medicamento y en qué compartimento.
- **Alarmas:** temperatura alta o baja, tapa forzada, tapa abierta demasiado tiempo, falla de sensor y calor exterior extremo. Cada una tiene su propio sonido, se ve en la OLED y llega por Telegram.
- **Control remoto** desde la app, Telegram o la consola serie:
  - Abrir o bloquear la cerradura.
  - Silenciar o reactivar el buzzer.
  - Ventilador en automático, encendido o apagado.
  - Calibrar los sensores de nivel.
  - Localizar el termo.
  - Ejecutar el autodiagnóstico.
  - Reiniciar las estadísticas o el termo.

## Hardware

| Componente | Función | ESP32 |
|---|---|---|
| DS18B20 | Temperatura interior | GPIO 4 |
| DHT11 | Temperatura y humedad exterior | GPIO 15 |
| HC-SR04 (arriba) | Ocupación del compartimento superior | TRIG 32, ECHO 34 |
| HC-SR04 (abajo) | Ocupación del compartimento inferior | TRIG 14, ECHO 35 |
| KY-021 (reed) | Tapa abierta o cerrada | GPIO 27 |
| RC522 | Tarjetas RFID | SS 5, RST 17, SCK 13, MISO 19, MOSI 23 |
| SG90 | Cerradura | GPIO 18 |
| Ventilador | Enfriamiento con el gel | GPIO 26 |
| Buzzer activo | Sonidos y alarmas | GPIO 25 |
| OLED SSD1306 | Pantalla | SDA 21, SCL 22 |

El ECHO de cada HC-SR04 pasa por un divisor de 1 kΩ y 2 kΩ, porque el sensor trabaja a 5 V y el ESP32 a 3,3 V. Los detalles de montaje y calibración están en [`firmware/README.md`](firmware/README.md).

## Estructura del repositorio

| Carpeta | Contenido |
|---|---|
| [`firmware/`](firmware/README.md) | Firmware del ESP32 (PlatformIO, Arduino). La lógica está en `lib/thermo_core`, con pruebas nativas |
| [`apps/mobile/`](apps/mobile/README.md) | App móvil (Expo y React Native), compilada como APK nativo |
| `packages/contract/` | Contrato de datos compartido (`@thermo/contract`): esquemas, lógica común y textos en español |
| `firebase/` | Reglas de Realtime Database y sus pruebas en el emulador |
| [`tools/`](tools/README.md) | Registrador serie para las pruebas P1 a P7, prueba de punta a punta y configuración del bot |
| `docs/` | [Contrato de datos](docs/contrato_datos.md), decisiones de arquitectura (`adr/`) y documentos del curso (`fuentes/`) |
| `data/` | Registros de las pruebas |

## Primeros pasos

Requisitos: Node.js (probado con la versión 26), Python 3, PlatformIO y, para el APK, el SDK de Android con JDK 17.

```bash
npm install
```

### 1. Credenciales

Las credenciales no están en el repositorio. Hay que crearlas a partir de los ejemplos:

- `firmware/include/secrets.example.h` → `firmware/include/secrets.h`: Wi-Fi, Firebase, Telegram y tarjetas autorizadas.
- `apps/mobile/.env.example` → `apps/mobile/.env`: configuración web del proyecto de Firebase.

### 2. Firmware

```bash
cd firmware
pio run -e esp32dev -t upload
pio device monitor
```

El ESP32 usa solo Wi-Fi de 2,4 GHz. Si es el hotspot de un iPhone, hay que activar "Maximizar compatibilidad".

### 3. App móvil

```bash
cd apps/mobile/android
./gradlew :app:createBundleReleaseJsAndAssets --rerun assembleRelease
adb install -r app/build/outputs/apk/release/app-release.apk
```

Sin el archivo `.env`, la app arranca en modo demostración, con datos simulados.

### 4. Reglas de Firebase

```bash
npm run deploy:rules -w firebase
```

### 5. Bot de Telegram

```bash
python3 tools/configure_telegram_bot.py
```

Registra el menú de comandos y la descripción del bot.

## Pruebas

| Parte | Comando | Pruebas |
|---|---|---|
| Firmware | `cd firmware && pio test -e native` | 97 |
| Contrato y app | `npm test` | 25 + 19 |
| Reglas de Firebase | `npm test -w firebase` (usa el emulador) | 12 |
| Herramientas | `python3 -m unittest discover -s tools -p "test_*.py" -t .` | 9 |
| Tipos y estilo | `npm run typecheck && npm run lint` | |

La prueba de punta a punta (`tools/e2e`) recorre el sistema real con la placa conectada: estado en vivo, reglas, comandos y tarjetas. Las instrucciones están en [`tools/README.md`](tools/README.md).

## Decisiones de diseño

- [ADR 0001](docs/adr/0001-codigo-en-ingles-sin-comentarios.md): el código va en inglés y sin comentarios, y los textos de interfaz en español.
- [ADR 0002](docs/adr/0002-arquitectura-firmware.md): arquitectura del firmware.
- [ADR 0003](docs/adr/0003-riesgos-conocidos.md): riesgos conocidos.
- [ADR 0004](docs/adr/0004-sin-notificaciones-push.md): sin notificaciones push; las alertas van por Telegram.
- [ADR 0005](docs/adr/0005-perfiles-de-temperatura.md): perfiles de temperatura.

# Firmware del termo inteligente, versión 3

ESP32 DevKit con 6 sensores (5 variables) y 4 salidas. Esta versión reemplaza la LCD 16x2 por la OLED de 0,96", agrega el segundo HC-SR04 y quita los LEDs.

## Antes de compilar

1. Copie `secrets.example.h` como `secrets.h` y llene la red Wi-Fi, el token del bot, el chat ID, la URL de Firebase y los UID de las tarjetas. `secrets.h` está en `.gitignore`.
2. Librerías: OneWire, DallasTemperature, Adafruit SSD1306, Adafruit GFX, ESP32Servo 3.x, DHT sensor library, Adafruit Unified Sensor, MFRC522, UniversalTelegramBot y ArduinoJson.
3. Placa "ESP32 Dev Module". Desde la terminal:

   ```
   arduino-cli compile --fqbn esp32:esp32:esp32 .
   arduino-cli upload  --fqbn esp32:esp32:esp32 -p /dev/ttyUSB0 .
   ```

## Conexiones

| Componente | Pin del módulo | ESP32 | Notas |
|---|---|---|---|
| DS18B20 (sonda interna) | DATA | GPIO 4 | Resistencia de 4,7 kΩ entre DATA y 3,3 V |
| DHT11 (exterior, lateral izquierdo) | DATA | GPIO 15 | VCC a 3,3 V |
| HC-SR04 #1 (arriba, 30°) | TRIG / ECHO | GPIO 16 / GPIO 34 | ECHO por divisor 1 kΩ (arriba) y 2 kΩ (abajo). VCC a 5 V |
| HC-SR04 #2 (horizontal) | TRIG / ECHO | GPIO 32 / GPIO 33 | Otro divisor 1 kΩ / 2 kΩ. VCC a 5 V |
| Reed KY-021 (tapa) | S / − | GPIO 27 / GND | Usa la resistencia interna del ESP32 |
| RC522 | SDA, SCK, MOSI, MISO, RST | 5, 18, 23, 19, 17 | Solo 3,3 V. IRQ sin conectar |
| OLED SSD1306 | SDA / SCL | GPIO 21 / GPIO 22 | VCC a 3,3 V, dirección 0x3C |
| Buzzer | + / − | GPIO 25 / GND | Si es pasivo, poner `BUZZER_ACTIVO = false` |
| Ventilador | por transistor | GPIO 26 | Diodo 1N4007 en paralelo al ventilador, cátodo al + |
| Servo SG90 | señal | GPIO 13 | Alimentación del adaptador de 5 a 6 V, GND común con el ESP32 |

El ECHO del HC-SR04 sale a 5 V y el ESP32 solo aguanta 3,3 V. Sin el divisor, el pin se puede dañar.

### Sobre el transistor del ventilador

El IRFZ44N que aparece en las compras necesita unos 10 V en la compuerta para conducir bien; con los 3,3 V del ESP32 el ventilador puede girar lento o no arrancar. Si pasa eso, use un 2N2222 (GPIO 26 → 1 kΩ → base, emisor a GND, colector al − del ventilador) o un MOSFET de nivel lógico como el IRLZ44N.

## Calibración de los ultrasónicos

Con la caja vacía y la tapa cerrada, abra el monitor serie a 115200 y lea las columnas `dist1_cm` y `dist2_cm` del CSV. Copie esos valores en `DIST_VACIA` y `DIST2_VACIA`. Los dos sensores se disparan por turnos para que el eco de uno no lo reciba el otro.

## Orden de pruebas sugerido

1. Solo OLED y DS18B20: la pantalla muestra la temperatura interna.
2. DHT11: la segunda línea muestra la temperatura y la humedad de afuera.
3. Reed: la tercera línea cambia entre "cerrada" y "ABIERTA".
4. HC-SR04 #1 y #2: calibrar como se explica arriba.
5. RC522: pasar cada tarjeta, copiar el UID que sale en el monitor serie a `secrets.h`.
6. Servo y ventilador con el adaptador conectado.
7. Wi-Fi, Firebase y Telegram, según `LEEME_configuracion.md`.

El formato de los datos en Firebase está en `../../docs/contrato_datos.md`.

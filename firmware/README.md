# Firmware del termo inteligente

ESP32 DevKit V1, PlatformIO y framework Arduino (core 3.3.8 vía pioarduino). Tiene 6 sensores y 4 salidas, con conexión a Firebase y Telegram.

## Estructura

| Carpeta | Contenido |
|---|---|
| `lib/thermo_core/` | Lógica pura, sin dependencias de Arduino: control con histéresis, alarmas, cerradura, ocupación, estadísticas de temperatura, sonidos, contrato JSON y comandos. Tiene pruebas unitarias en el PC |
| `src/hw/` | Drivers delgados de cada componente |
| `src/ui/` | Pantalla OLED (arranque, panel y avisos), melodías, mensajes de Telegram y **todos los textos en español** (`strings_es.h`) |
| `src/net/` | Wi-Fi, Firebase REST, Telegram y comandos de la app, en una tarea del núcleo 0 |
| `src/app/` | Consola serie (CSV y eventos) y temporizadores |
| `src/main.cpp` | Raíz de composición: crea los objetos y los conecta |
| `src/diagnostics/` | Programa aparte para probar cada componente por el monitor serie |
| `test/` | Pruebas Unity que corren en el PC (`env:native`) |

El código está en inglés y no lleva comentarios. Las decisiones de diseño están en `../docs/adr/`.

## Comandos

```bash
pio test -e native
pio run -e esp32dev -t upload
pio device monitor
pio run -e diagnostics -t upload
pio run -t compiledb
```

En orden: el primero corre las pruebas unitarias en el PC. El segundo compila y sube el firmware del termo. El tercero abre el monitor serie a 115200. El cuarto sube el programa de diagnóstico. El último genera `compile_commands.json` para clangd.

Antes de compilar, copie `include/secrets.example.h` como `include/secrets.h` y llene el Wi-Fi, Telegram, Firebase y las tarjetas autorizadas. Un campo vacío desactiva esa función; por ejemplo, sin Wi-Fi el termo funciona solo en modo local. `secrets.h` no se sube al repositorio.

## Conexiones

| Componente | Pin del módulo | ESP32 | Notas |
|---|---|---|---|
| DS18B20 (sonda interna) | DATA | GPIO 4 | 4,7 kΩ entre DATA y 3,3 V |
| DHT11 (lateral izquierdo, afuera) | DATA | GPIO 15 | VCC a 3,3 V |
| HC-SR04 (arriba, 30°) | TRIG / ECHO | GPIO 32 / GPIO 34 | ECHO por divisor de 1 kΩ (arriba) y 2 kΩ (abajo); VCC a 5 V |
| HC-SR04 (abajo, bajo el divisor de palillos) | TRIG / ECHO | GPIO 14 / GPIO 35 | Mide el compartimento inferior. ECHO por el mismo divisor de 1 kΩ y 2 kΩ. GPIO 35 es solo entrada, por eso no puede ser TRIG |
| Reed KY-021 (tapa) | S / − | GPIO 27 / GND | Pull-up interno |
| RC522 | SDA, SCK, MOSI, MISO, RST | 5, 13, 23, 19, 17 | Solo 3,3 V |
| OLED SSD1306 0,96" | SDA / SCL | GPIO 21 / GPIO 22 | 3,3 V, dirección 0x3C, I2C a 400 kHz |
| Buzzer | + / − | GPIO 25 / GND | Tonos PWM por la API nativa de LEDC, canal 6 (el servo usa otros) |
| Ventilador | por transistor | GPIO 26 | Diodo 1N4007 en paralelo |
| Servo SG90 | señal | GPIO 18 | Adaptador de 5 a 6 V; GND común. 0° = abierta, 150° = cerrada |

## Perfiles de temperatura

| Perfil | Rango seguro | Ventilador | Para qué |
|---|---|---|---|
| `CONTROLLED_ROOM` (por defecto) | 15 a 25 °C | Enciende a 22 °C, apaga a 20 °C (21,5 °C si afuera hace más de 28 °C) | Medicamentos "consérvese por debajo de 25 °C". Es lo que el prototipo logra con el gel y el ventilador |
| `COLD_CHAIN` | 2 a 8 °C | Enciende a 6 °C, apaga a 4 °C (5,5 °C con calor exterior) | Vacunas e insulina. Necesita más capacidad de frío que la del prototipo |

El perfil se cambia sin volver a cargar el firmware y queda guardado en la memoria del ESP32:

- Por serie: `COLD_CHAIN` o `CONTROLLED_ROOM`.
- Por Telegram: `/perfil_2_8` o `/perfil_15_25`.
- Desde la app: comandos `USE_COLD_CHAIN` y `USE_CONTROLLED_ROOM`.

Al cambiarlo se reinician el pre-enfriamiento y las estadísticas (MKT, % en rango, mínima y máxima), porque dependen del rango.

## Qué hace cada componente

- **OLED:**
  - Al encender: animación del logo y autodiagnóstico en vivo de 8 componentes, con barra de progreso.
  - En operación: 5 páginas que rotan cada 4 s:
    - Interior, con termómetro gráfico, flecha de tendencia, ventilador animado y candado.
    - Gráfica de los últimos 10 min.
    - Ambiente y punto de rocío.
    - Calidad: MKT, % en rango, mínima, máxima y autonomía.
    - Conexión.
  - Pantallas animadas para alarma, tapa abierta (con cuenta regresiva), desbloqueo, pre-enfriamiento y cada evento de acceso.
- **Buzzer:**
  - Una melodía distinta para el arranque, el acceso, la tarjeta denegada, la apertura remota, el bloqueo, el rango alcanzado, la alarma resuelta y el retiro o ingreso de medicamento.
  - Cada alarma tiene su propio patrón: sirena para puerta forzada, doble pitido para temperatura alta, tono grave lento para temperatura baja y triple pitido para falla de sensor.
  - Con la tapa abierta más de 30 s da recordatorios cortos.
- **DS18B20:** además de controlar, calcula tendencia, mínima, máxima, % del tiempo en rango, MKT y el tiempo estimado para salir de rango (o para entrar durante el pre-enfriamiento).
- **DHT11:** compensación del ventilador cuando hace calor afuera, punto de rocío y alarma **CALOR EXTERIOR** si pasa de 35 °C (se apaga por debajo de 33 °C). Tiene su propio sonido: dos tonos cada 3 s.
- **HC-SR04 + RC522:** dos sensores, uno por compartimento, leídos por turnos cada 500 ms para que no se crucen los ecos. La ocupación total es el promedio de los dos. Al cerrar la tapa compara la ocupación de cada compartimento con la de antes de abrir. Si cambió 10 % o más, registra quién retiró o ingresó medicamento.
- **Servo:** movimiento suave sin bloquear el programa. Queda sujeto con la puerta cerrada (150°). Hace un pequeño "no" (hacia el tope, sin destrabar) cuando la tarjeta es denegada.
- **Ventilador:** control con histéresis según el perfil (de 20 a 22 °C en ambiente controlado, de 4 a 6 °C en refrigerado). Un pulso de prueba al arrancar.

## Consola serie (115200)

- Salida:
  - `t_s,t_in_c,t_out_c,hum_pct,dist_cm,occupancy_pct,door_open,fan_on,locked,alarm,alarm_reason,safe_min_c,safe_max_c,dist_lower_cm,occupancy_upper_pct,occupancy_lower_pct` cada 2 s.
  - `EVENT,<s>,<TYPE>,<detail>` por cada evento.
  - `LOG,...` para mensajes de diagnóstico.
- Entrada:
  - `SILENCE` silencia el buzzer 5 min.
  - `COLD_CHAIN` o `CONTROLLED_ROOM` cambia el perfil.
  - Cualquier otro texto se trata como el UID de una tarjeta.

## Diagnóstico por componente (`env:diagnostics`)

| Tecla | Prueba |
|---|---|
| `a` | Todas |
| `t` | DS18B20 |
| `h` | DHT11 |
| `o` | OLED |
| `u` | HC-SR04 de arriba |
| `l` | HC-SR04 de abajo |
| `f` | RC522 (espera una tarjeta 10 s) |
| `b` | Buzzer |
| `v` | Ventilador 15 s |
| `s` | Servo |
| `p` | Puerta + reed |
| `r` | Reed 15 s |
| `c` | Cerrar puerta |
| `x` | Abrir puerta |

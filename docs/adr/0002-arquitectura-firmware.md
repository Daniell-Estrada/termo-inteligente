# ADR 0002: arquitectura del firmware

**Estado:** aceptada (27 nov 2026)

## Contexto

El firmware v3 era un solo `.ino` de 760 líneas con unas 50 variables globales, y no se podía probar sin la placa. El proyecto pide buenas prácticas (SOLID, KISS y DRY) y tendrá una app móvil que manda comandos.

## Decisión

1. **PlatformIO con tres entornos:**
   - `esp32dev`: el termo.
   - `diagnostics`: pruebas por componente.
   - `native`: pruebas unitarias en el PC.
   
   La plataforma es pioarduino `55.03.38-1` (Arduino core 3.3.8), la misma versión con la que se validó el hardware.
2. **`thermo_core`** contiene toda la lógica, sin `Arduino.h`. Recibe el tiempo (`nowMs`) como parámetro, así que las pruebas controlan el reloj.
3. **Eventos como eje (DRY y abierto/cerrado):**
   - `ThermoController` publica cada evento una sola vez en un `EventSink`.
   - Varios consumidores reaccionan: consola serie, red (Firebase y Telegram), pantalla, sonido y servo.
   - Agregar un consumidor no cambia el controlador.
4. **Comandos remotos por una interfaz `CommandSource`,** que implementan Telegram y la app. Ambos llegan al mismo `ThermoController::onCommand`.
5. **Dos núcleos:**
   - Núcleo 1: el control (`loop`).
   - Núcleo 0: la red.
   - Se comunican por colas de FreeRTOS (eventos, comandos y logs) y por un estado compartido protegido con mutex.
   - Solo el núcleo 1 escribe en `Serial`; la red manda sus mensajes por una cola de logs.
6. **Interfaces solo donde hacen falta (KISS):** los drivers de hardware son clases concretas. Las abstracciones existen donde hay dos implementaciones (`CommandSource`) o donde una prueba lo necesita (`EventSink`).

## Consecuencias

- 65 pruebas cubren control, alarmas, cerradura, filtros, ocupación, trazabilidad, sonido, estadísticas, JSON y parser de comandos.
- La placa solo es necesaria para validar el hardware.
- El firmware ocupa ~62 % del flash con la tabla de particiones `min_spiffs` (no se usa SPIFFS).

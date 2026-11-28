# ADR 0001: código en inglés, sin comentarios; interfaz en español

**Estado:** aceptada (27 nov 2026)

## Contexto

El proyecto lo mantienen tres personas y tiene dos clientes (firmware y app móvil) que comparten un contrato de datos. Mezclar idiomas en identificadores, claves JSON y rutas hace que el contrato sea difícil de mantener. Además, los comentarios del firmware v3 se desactualizaban: el cierre del servo decía 160° cuando el valor real era 148°.

## Decisión

- **En inglés:**
  - Identificadores, archivos y carpetas.
  - Claves JSON, rutas de Firebase y códigos de eventos y alarmas.
  - Columnas del CSV, commits y ramas.
- **Sin comentarios en el código.** La intención se expresa con:
  - Nombres descriptivos y constantes con la unidad en el nombre (`DOOR_OPEN_MAX_MS`, `SERVO_LOCKED_US`).
  - Funciones cortas.
  - Pruebas que muestran el comportamiento esperado.
- **Lo que ve el usuario va en español,** solo desde catálogos:
  - Firmware: `firmware/src/ui/strings_es.h`.
  - Herramientas: el `text_es.py` de cada una.
  - Web y app: `packages/contract/src/i18n/es.ts`.
- **El "por qué"** de cada decisión vive en estos ADR y en `docs/`.

## Consecuencias

- Un texto se cambia sin tocar la lógica, y la lógica nunca lleva cadenas en español sueltas.
- El monitor serie es una herramienta de desarrollo y por eso escribe en inglés.
- La OLED usa la fuente básica de Adafruit GFX (CP437). Sus textos se escriben sin tildes para que se vean bien.

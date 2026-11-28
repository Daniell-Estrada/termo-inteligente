# Herramientas

## Registrador serie (`tools/serial_logger`)

Guarda el CSV y los eventos que el termo imprime por el monitor serie. Cada prueba queda en su propio juego de archivos. Requiere `pyserial` (`pip install -r tools/requirements.txt`).

```bash
python3 -m tools.serial_logger P2 --minutes 120
python3 -m tools.serial_logger P5
python3 -m tools.serial_logger P1 --reset
```

Se ejecuta desde la carpeta raíz del proyecto. Así funcionan los tres ejemplos:

- **`P2 --minutes 120`:** la prueba P2 se detiene sola a las 2 h.
- **`P5`:** la prueba P5 sigue hasta que se presione Ctrl+C.
- **`--reset`:** reinicia el ESP32 al conectar. Sin esta opción, el termo no se reinicia.

Mientras registra se puede escribir en la terminal:

- `SILENCE` silencia el buzzer.
- `COLD_CHAIN` o `CONTROLLED_ROOM` cambia el perfil.
- Un UID simula el paso de una tarjeta, por ejemplo `D4459509` abre o cierra.

Cada prueba crea tres archivos en `data/`:

| Archivo | Contenido |
|---|---|
| `<prueba>_<fecha>_readings.csv` | `pc_time` (hora del computador) más las columnas del termo, cada 2 s |
| `<prueba>_<fecha>_events.csv` | `pc_time`, `t_s`, `type`, `detail` de cada evento |
| `<prueba>_<fecha>_raw.log` | Todo lo que llegó por el puerto, con la hora, para revisar después |

Al terminar muestra un resumen:

- Duración.
- % del tiempo dentro del rango del perfil activo. Se calcula ponderado por tiempo, igual que la métrica de la prueba P2, y lee el rango de las columnas `safe_min_c` y `safe_max_c` de cada lectura. Con `--min` y `--max` se puede forzar otro rango.
- Temperatura mínima y máxima.
- Conteo de eventos.

### Pruebas

```bash
python3 -m unittest tools.serial_logger.test_parsing
uvx ruff check tools
```

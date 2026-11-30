# ADR 0005: perfiles de temperatura (2–8 °C y 15–25 °C)

**Estado:** aceptada (27 nov 2026)

## Contexto

En la prueba del 27 de noviembre, el gel llevaba unos 40 min dentro de la caja y la temperatura interior bajó solo unos 4 °C respecto al ambiente: de unos 24 °C a unos 20 °C. Con este montaje, el rango de 2–8 °C de la Fase 1 no se alcanza: el pre-enfriamiento nunca termina y, pasada una hora, la alarma de temperatura alta queda sonando sin que la histéresis llegue a probarse.

Además, el DHT11 no tenía alarmas propias: al acercarle un encendedor y un secador, el termo no avisó nada.

## Decisión

1. Dos perfiles farmacéuticos reales, seleccionables sin volver a cargar el firmware y guardados en NVS:
   - `COLD_CHAIN`, de 2 a 8 °C, para vacunas e insulina.
   - `CONTROLLED_ROOM`, de 15 a 25 °C, para medicamentos que se conservan por debajo de 25 °C.
   
   El perfil por defecto es `CONTROLLED_ROOM`, que es el que el prototipo puede sostener.
2. El ventilador usa una histéresis propia en cada perfil: 4–6 °C en uno y 20–22 °C en el otro.
3. Al cambiar de perfil se reinician el pre-enfriamiento y las estadísticas, porque ambos dependen del rango.
4. Las alarmas `TEMP_HIGH` y `TEMP_LOW` tienen una histéresis de 0,5 °C: se activan al cruzar el límite y se apagan solo al volver 0,5 °C dentro del rango. La sonda mide en pasos de 0,0625 °C, y sin esta banda la alarma se prendería y apagaría en el borde, enviando un aviso cada vez.
5. Nueva alarma `AMBIENT_HOT`: se activa si la temperatura exterior pasa de 35 °C y se apaga por debajo de 33 °C. Tiene la prioridad más baja: las alarmas del interior y de la puerta van primero.

## Consecuencias

- Las pruebas P2, P3 y P5 se ejecutan con el perfil de 15–25 °C. El artículo debe explicar que 2–8 °C necesita más capacidad de frío: gel congelado más tiempo, más masa térmica, una caja mejor sellada o una celda Peltier.
- El contrato de datos agrega `profile`, `safe_min` y `safe_max`, que permiten a la web y a la app pintar el rango correcto.
- El CSV serie agrega `safe_min_c` y `safe_max_c`, y el registrador calcula el % en rango con el perfil vigente en cada lectura.

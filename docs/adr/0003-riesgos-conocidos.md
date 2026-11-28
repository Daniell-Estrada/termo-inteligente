# ADR 0003: riesgos conocidos y aceptados

**Estado:** aceptada (27 nov 2026)

| Tema | Decisión | Motivo | Mitigación futura |
|---|---|---|---|
| TLS con Firebase | `WiFiClientSecure::setInsecure()`: el canal va cifrado, pero no se valida el certificado | Los certificados raíz de Google rotan; fijar uno rompe el termo sin aviso | Incluir el *bundle* de certificados raíz del core ESP32 |
| Autenticación del ESP32 | Secreto de la base de datos (*legacy*) | Simple y suficiente para el prototipo; el secreto ignora las reglas | Cuenta de servicio o usuario dedicado con token renovable |
| Mensaje `ledcAttachChannel(): Pin N is already attached` al arrancar | Se ignora | Bug de ESP32Servo 3.2.1 con el core 3.x (solo afecta al servo en el pin 18): `setup()` ya asigna el canal y `attachPin()` lo intenta otra vez. El canal queda bien configurado | Actualizar la librería cuando lo corrijan |
| Buzzer manejado con tonos PWM | `BuzzerDrive::Tone` con la API nativa `ledcAttachChannel`/`ledcWriteTone` en el canal 6 (timer 3) | `ESP32PWM` no lograba configurar el pin 25 con el core 3, y el buzzer quedaba mudo. Con un timer propio, los tonos tampoco cambian los 50 Hz del servo | Si los tonos no se distinguen, usar `BuzzerDrive::Level` en `src/hw/board.h` |
| Servo sujeto con la puerta cerrada | Se mantiene a 150° | El usuario prefiere que corrija si empujan la puerta | Si se calienta, soltarlo unos segundos después de cerrar |

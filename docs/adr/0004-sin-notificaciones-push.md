# ADR 0004: sin notificaciones push en la app (por ahora)

**Estado:** aceptada (27 nov 2026)

## Contexto

Las notificaciones push con FCM necesitan un servidor o una Cloud Function que escuche `/thermo/events`. Las Cloud Functions exigen el plan Blaze de Firebase, que pide una tarjeta de crédito. El ESP32 no puede enviar notificaciones FCM de forma segura por sí mismo.

## Decisión

La app muestra el estado y los eventos en tiempo real mientras está abierta. Las alertas inmediatas siguen llegando por el bot de Telegram, que ya funciona sin costo.

## Consecuencias

Si más adelante se activa el plan Blaze, basta con agregar una función que escuche `ALARM_RAISED` y `DOOR_FORCED` en `/thermo/events` y envíe la notificación. El contrato de datos no cambia.

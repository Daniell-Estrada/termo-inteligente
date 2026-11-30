# App móvil del termo inteligente

Expo SDK 58 con React Native y TypeScript, compilada como APK nativo. Muestra el estado del termo en vivo, la gráfica de temperatura y los eventos. Desde la pestaña Control se abre o bloquea la cerradura, se silencia el buzzer, se maneja el ventilador, se crean y activan perfiles de temperatura y se ejecutan las acciones de mantenimiento.

## Cómo correrla

```bash
npm install
cd apps/mobile
npx expo start --localhost
adb reverse tcp:8081 tcp:8081
```

El primer comando se corre desde la raíz del monorepo; el segundo entra a la carpeta de la app. El tercero inicia Metro, y el cuarto hace que el teléfono Android conectado por adb llegue a ese servidor.

Después, abra Expo Go en el teléfono y entre a `exp://127.0.0.1:8081`.

En un Samsung con carpeta segura, `expo start --android` falla al intentar entrar al segundo usuario. En ese caso se abre a mano:

```bash
adb shell am start --user 0 -a android.intent.action.VIEW -d exp://127.0.0.1:8081 host.exp.exponent
```

## Modo demostración y Firebase

Sin configuración, la app arranca en **modo demostración**, con datos simulados que siguen el mismo contrato que el ESP32. Los comandos también funcionan: el termo simulado responde a los 1,2 s.

Para conectarla al termo real, copie `.env.example` como `.env` y llene los datos del proyecto de Firebase. Las credenciales vienen de la consola: configuración del proyecto, app web. Cada usuario que vaya a usar la app tiene que existir en Firebase Authentication y tener su nombre en `/users/<uid>/name`, porque las reglas de la base de datos lo exigen.

## Instalar la app en el teléfono (APK)

La compilación local necesita el SDK de Android (`ANDROID_HOME`) y JDK 17.

```bash
npx expo prebuild -p android
npm run build:apk
adb install -r android/app/build/outputs/apk/release/app-release.apk
```

El APK no depende de Metro ni del computador. Las variables de `.env` se incrustan al compilar, así que hay que volver a compilar si cambian.

## Estructura

| Carpeta | Contenido |
|---|---|
| `src/app/` | Rutas de Expo Router: solo montan las pantallas |
| `src/screens/` | Pantallas: estado, historial, eventos, control y login |
| `src/components/` | Animación de arranque, medidor, gráfica, tarjetas, controles e íconos SVG |
| `src/hooks/` | Contexto del repositorio, suscripciones en vivo y `useCommand`, que espera la confirmación del termo |
| `src/services/` | `ThermoRepository` (interfaz), con una implementación de Firebase y otra demo |
| `src/theme/` | Colores, tipografía, espaciado, tiempos de animación y geometría de los arcos |

Los modelos y todos los textos en español vienen de `@thermo/contract`, el paquete compartido del contrato de datos.

## Calidad

```bash
npm test
npm run typecheck
npm run lint
```

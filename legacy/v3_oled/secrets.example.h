// Copie este archivo como secrets.h y llene los valores. secrets.h está en .gitignore: nunca lo suba.
#pragma once

const char* WIFI_SSID = "NOMBRE_DE_LA_RED";        // red de 2,4 GHz (el punto de acceso del celular sirve)
const char* WIFI_PASS = "CLAVE_DE_LA_RED";

const char* BOT_TOKEN = "123456789:TOKEN_QUE_DA_BOTFATHER";
const char* CHAT_ID   = "123456789";               // chat o grupo (el de grupo empieza con -)

// URL de la Realtime Database, SIN "/" al final. Ej: https://termo-inteligente-default-rtdb.firebaseio.com
const char* FIREBASE_URL  = "https://NOMBRE-DEL-PROYECTO-default-rtdb.firebaseio.com";
// Secreto de la base de datos (Configuración del proyecto → Cuentas de servicio → Secretos de la base de datos).
// Si lo dejan vacío "", las reglas de Firebase deben permitir escribir en /termo.
const char* FIREBASE_AUTH = "";

// Tarjetas autorizadas: pasar cada tarjeta, copiar el UID que sale en el monitor serie y pegarlo aquí.
const int N_UIDS = 2;
const char* UIDS_AUTORIZADOS[N_UIDS] = {"A1B2C3D4", "11223344"};
const char* NOMBRES[N_UIDS]          = {"Regente", "Enfermeria"};

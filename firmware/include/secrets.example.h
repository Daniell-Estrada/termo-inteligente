#pragma once

#include "card_authorizer.h"

namespace secrets {

constexpr const char* WIFI_SSID = "";
constexpr const char* WIFI_PASSWORD = "";

constexpr const char* TELEGRAM_BOT_TOKEN = "";
constexpr const char* TELEGRAM_CHAT_ID = "";

constexpr const char* FIREBASE_URL = "";
constexpr const char* FIREBASE_SECRET = "";

constexpr thermo::AuthorizedCard AUTHORIZED_CARDS[] = {
    {"A1B2C3D4", "Regente"},
    {"11223344", "Enfermeria"},
};

}

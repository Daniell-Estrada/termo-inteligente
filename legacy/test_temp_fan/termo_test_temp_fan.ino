/*
  Termo inteligente para medicamentos (2 °C a 8 °C) – VERSIÓN COMPLETA
  ESP32 DevKit V1 · Proyecto final Automatización y Control + Fundamentos de IoT

  Control físico + Firebase Realtime Database (base de datos y página web) + bot de Telegram.

  ARQUITECTURA
    Núcleo 1 (loop): sensores, control con histéresis, cerradura, alarmas, LCD y CSV.
    Núcleo 0 (tareaRed): Wi-Fi, Firebase y Telegram. Si Internet falla o está lento,
    el control sigue funcionando igual; los datos se envían cuando vuelve la conexión.

  QUÉ SE GUARDA EN FIREBASE
    /termo/actual      estado en vivo (cada 5 s)            → tarjetas de la página web
    /termo/historial   una lectura cada 30 s                 → gráfica, % en rango, CSV
    /termo/eventos     accesos, aperturas, alarmas, capacidad → tabla de eventos

  CONEXIONES
    DS18B20 (sonda interna) .... DATA → GPIO 4  (+ resistencia 4,7 kΩ entre DATA y 3,3 V)
    DHT11 (ambiente) ........... DATA → GPIO 15 (VCC a 3,3 V)
    HC-SR04 (capacidad) ........ TRIG → GPIO 16, ECHO → GPIO 34 POR DIVISOR (1 kΩ arriba, 2 kΩ abajo), VCC a 5 V
    Reed switch KY-021 (tapa) .. S → GPIO 27, (−) → GND  (se usa la resistencia interna)
    RC522 (3,3 V, ¡no 5 V!) .... SDA/SS → GPIO 5, SCK → 18, MOSI → 23, MISO → 19, RST → 17, IRQ sin conectar
    Ventilador (2N2222) ........ GPIO 26 → 1 kΩ → base; emisor a GND; colector al (−) del ventilador
    Servo SG90 (cerradura) ..... señal → GPIO 13; alimentación desde el adaptador a 6 V
    Buzzer ..................... GPIO 25 (+) y GND (−)
    LED verde / LED rojo ....... GPIO 14 / GPIO 2, cada uno con 220 Ω
    LCD 16x2 I2C ............... SDA → 21, SCL → 22, VCC a 5 V

  LIBRERÍAS (Administrador de bibliotecas del Arduino IDE)
    OneWire, DallasTemperature, LiquidCrystal I2C (Frank de Brabander),
    ESP32Servo (versión 3.x), DHT sensor library + Adafruit Unified Sensor,
    MFRC522 (GithubCommunity), UniversalTelegramBot (Brian Lough), ArduinoJson (Benoit Blanchon)
  Placa: "ESP32 Dev Module". Monitor serie a 115200 baudios.
*/

#include <SPI.h>
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include <DHT.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// =====================================================================
//  1. DATOS QUE DEBEN LLENAR
// =====================================================================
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

// =====================================================================
//  2. AJUSTES DEL MONTAJE (revisar en las pruebas)
// =====================================================================
const bool BUZZER_ACTIVO = true;          // true: suena solo con voltaje; false: pasivo (necesita tono)
const bool PUERTA_ABIERTA_EN_ALTO = true; // con el imán cerca el KY-021 da LOW; si sale al revés, poner false
const bool SERVO_INVERTIDO = false;       // si la cerradura gira al lado contrario, poner true
const bool USAR_COMPENSACION = true;      // con ambiente caliente el ventilador arranca antes
const bool TEST_VENTILADOR = true;    // PRUEBA: fuerza el ventilador encendido (quitar al integrar)

// Capacidad: el HC-SR04 va en la tapa mirando al fondo. MEDIR la caja real.
const float DIST_VACIA = 25.0;   // cm de la tapa al fondo con la caja vacía
const float DIST_LLENA = 5.0;    // cm cuando los medicamentos llegan al tope
const int   OCUP_ALTA  = 90;     // % para avisar que la caja está casi llena

// =====================================================================
//  3. PARÁMETROS DE CONTROL
// =====================================================================
const float T_MIN      = 2.0;    // límite inferior seguro (°C)
const float T_MAX      = 8.0;    // límite superior seguro (°C)
const float T_VENT_ON  = 6.0;    // enciende ventilador (histéresis)
const float T_VENT_OFF = 4.0;    // apaga ventilador
const float TEXT_CALOR = 28.0;   // ambiente caliente para la compensación (°C)
const float T_VENT_ON_CALOR = 5.5;

const unsigned long T_PUERTA_MAX  = 60000;  // tapa abierta máx. 60 s
const unsigned long T_DESBLOQUEO  = 10000;  // tiempo para abrir tras pasar la tarjeta
const unsigned long T_LECTURA     = 1000;   // DS18B20
const unsigned long T_DHT         = 2000;   // DHT11
const unsigned long T_NIVEL       = 1000;   // HC-SR04
const unsigned long T_REGISTRO    = 2000;   // línea CSV por el monitor serie
const unsigned long T_PANTALLA    = 500;
const unsigned long T_MENSAJE     = 2000;
const unsigned long T_ANTIRREBOTE = 80;
const unsigned long T_TARJETA     = 1500;   // evita leer la misma tarjeta varias veces seguidas

const unsigned long T_FB_ACTUAL    = 5000;   // estado en vivo a Firebase
const unsigned long T_FB_HISTORIAL = 30000;  // lectura al historial (protocolo P2: cada 30 s)
const unsigned long T_TELEGRAM     = 2000;   // revisión de comandos de Telegram
const unsigned long T_CONFIRMAR    = 3000;   // una alarma debe durar 3 s para avisar (evita spam)
const unsigned long T_SILENCIO     = 300000; // /silenciar apaga el buzzer 5 min

const int SERVO_BLOQUEADO    = 0;
const int SERVO_DESBLOQUEADO = 90;

// ---------------- Pines ----------------
#define PIN_TEMP_INT    4
#define PIN_DHT         15
#define DHT_TIPO        DHT11
#define PIN_TRIG        16
#define PIN_ECHO        34
#define PIN_PUERTA      27
#define PIN_RFID_SS     5
#define PIN_RFID_RST    17
#define PIN_SERVO       13
#define PIN_VENTILADOR  26
#define PIN_BUZZER      25
#define PIN_LED_OK      14
#define PIN_LED_ALARMA  2

// ---------------- Objetos ----------------
OneWire owInt(PIN_TEMP_INT);
DallasTemperature sensorInt(&owInt);
DHT dht(PIN_DHT, DHT_TIPO);
LiquidCrystal_I2C* lcd = nullptr;
MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);
Servo cerradura;
ESP32PWM buzzerPwm;
WiFiClientSecure clienteTelegram;
WiFiClientSecure clienteFirebase;
UniversalTelegramBot bot(BOT_TOKEN, clienteTelegram);

// ---------------- Comunicación entre núcleos ----------------
struct Mensaje { char texto[220]; };   // para Telegram
struct Evento  { char texto[64]; };    // para Firebase
struct Estado {
  float tInt, tExt, humedad, distancia;
  int ocupacion;
  bool puerta, ventilador, bloqueada, alarma, errorSensor, errorDht;
  char motivo[20];
  char usuario[16];
  unsigned long uptime;
};
QueueHandle_t colaTelegram, colaEventos;
SemaphoreHandle_t mutexEstado;
Estado estadoCompartido;
volatile bool pedirAbrir = false;
volatile unsigned long silenciadoHasta = 0;

// ---------------- Estado del control ----------------
float tInt = 5.0, tExt = 24.0, humedad = 60.0;
float distancia = DIST_VACIA;
int ocupacion = 0;
bool capacidadAlta = false, errorSensor = false, errorDht = false, errorNivel = false;
bool ventiladorOn = false, ventiladorSalida = false;
bool desbloqueada = false, puertaAbierta = false, aperturaAutorizada = false;
bool alarma = false;
String motivoAlarma = "OK";
String ultimoUsuario = "-";
String ultimoUid = "";
int frecuenciaBuzzer = -1;
bool puertaLeida = false, puertaEstable = false;
unsigned long tCambioPuerta = 0, tUltimaTarjeta = 0;
unsigned long tDesbloqueo = 0, tAperturaPuerta = 0, tUltimaLectura = 0, tUltimoRegistro = 0;
unsigned long tUltimaPantalla = 0, tMensaje = 0, tDenegado = 0, tUltimoCompartido = 0;
unsigned long tUltimoDht = 0, tUltimoNivel = 0;

// =====================================================================
//  UTILIDADES
// =====================================================================
String pad16(String s) {
  while (s.length() < 16) s += ' ';
  return s.substring(0, 16);
}

void lcdLineas(String l1, String l2) {
  if (!lcd) return;
  lcd->setCursor(0, 0); lcd->print(pad16(l1));
  lcd->setCursor(0, 1); lcd->print(pad16(l2));
}

void lcdMensaje(String l1, String l2) {
  lcdLineas(l1, l2);
  tMensaje = millis();
}

// Encola un mensaje para Telegram sin bloquear el control
void notificar(String texto) {
  Mensaje m;
  texto.toCharArray(m.texto, sizeof(m.texto));
  xQueueSend(colaTelegram, &m, 0);
}

// Escribe el evento en el monitor serie y lo encola para Firebase
void registrarEvento(String evento) {
  Serial.print("EVENTO,");
  Serial.print(millis() / 1000);
  Serial.print(",");
  Serial.println(evento);
  Evento e;
  evento.toCharArray(e.texto, sizeof(e.texto));
  xQueueSend(colaEventos, &e, 0);
}

void moverServo(int angulo) {
  cerradura.write(SERVO_INVERTIDO ? 180 - angulo : angulo);
}

void bloquear() {
  if (desbloqueada) registrarEvento("CERRADURA_BLOQUEADA");
  moverServo(SERVO_BLOQUEADO);
  desbloqueada = false;
}

void desbloquear() {
  moverServo(SERVO_DESBLOQUEADO);
  desbloqueada = true;
  tDesbloqueo = millis();
}

void procesarUID(String uid) {
  for (int i = 0; i < N_UIDS; i++) {
    if (uid == UIDS_AUTORIZADOS[i]) {
      ultimoUsuario = NOMBRES[i];
      desbloquear();
      registrarEvento("ACCESO_OK:" + ultimoUsuario);
      notificar("🔓 Acceso autorizado: " + ultimoUsuario);
      lcdMensaje("Acceso OK", ultimoUsuario);
      return;
    }
  }
  registrarEvento("ACCESO_DENEGADO:" + uid);
  notificar("⛔ Tarjeta no autorizada: " + uid);
  lcdMensaje("Acceso DENEGADO", uid);
  tDenegado = millis();
}

// Lee una tarjeta del RC522 y devuelve su UID en hexadecimal ("" si no hay tarjeta)
String leerTarjeta() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return "";
  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  return uid;
}

void ponerBuzzer(int frecuencia) {
  if (frecuencia == frecuenciaBuzzer) return;
  if (BUZZER_ACTIVO) digitalWrite(PIN_BUZZER, frecuencia > 0 ? HIGH : LOW);
  else if (frecuencia == 0) buzzerPwm.writeScaled(0.0);
  else buzzerPwm.writeTone(frecuencia);
  frecuenciaBuzzer = frecuencia;
}

// Busca la pantalla en el bus I2C (las más comunes son 0x27 y 0x3F)
void iniciarLcd() {
  Wire.begin(21, 22);
  byte direccion = 0;
  for (byte a = 0x20; a <= 0x3F && direccion == 0; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) direccion = a;
  }
  if (direccion == 0) {
    Serial.println("AVISO: no se encontró la LCD en el bus I2C. Revise SDA=21, SCL=22, VCC y GND.");
    return;
  }
  Serial.print("LCD encontrada en la dirección 0x");
  Serial.println(direccion, HEX);
  lcd = new LiquidCrystal_I2C(direccion, 16, 2);
  lcd->init();
  lcd->backlight();
}

// Copia el estado del control para que la tarea de red lo pueda leer sin riesgo
void publicarEstado() {
  Estado e;
  e.tInt = tInt; e.tExt = tExt; e.humedad = humedad; e.distancia = distancia;
  e.ocupacion = ocupacion;
  e.puerta = puertaAbierta; e.ventilador = ventiladorSalida; e.bloqueada = !desbloqueada;
  e.alarma = alarma; e.errorSensor = errorSensor; e.errorDht = errorDht;
  motivoAlarma.toCharArray(e.motivo, sizeof(e.motivo));
  ultimoUsuario.toCharArray(e.usuario, sizeof(e.usuario));
  e.uptime = millis() / 1000;
  xSemaphoreTake(mutexEstado, portMAX_DELAY);
  estadoCompartido = e;
  xSemaphoreGive(mutexEstado);
}

Estado leerEstado() {
  xSemaphoreTake(mutexEstado, portMAX_DELAY);
  Estado e = estadoCompartido;
  xSemaphoreGive(mutexEstado);
  return e;
}

// =====================================================================
//  FIREBASE (REST)
// =====================================================================
bool firebaseConfigurado() {
  return String(FIREBASE_URL).indexOf("NOMBRE-DEL-PROYECTO") < 0;
}

// metodo: "PUT" reemplaza el nodo; "POST" agrega un registro nuevo con clave automática
bool firebaseEnviar(const char* metodo, const String& ruta, const String& json) {
  String url = String(FIREBASE_URL) + ruta + ".json";
  if (strlen(FIREBASE_AUTH) > 0) url += "?auth=" + String(FIREBASE_AUTH);
  HTTPClient http;
  http.setTimeout(5000);
  if (!http.begin(clienteFirebase, url)) return false;
  http.addHeader("Content-Type", "application/json");
  int codigo = (strcmp(metodo, "PUT") == 0) ? http.PUT(json) : http.POST(json);
  http.end();
  if (codigo != 200) {
    Serial.print("Firebase "); Serial.print(metodo); Serial.print(" "); Serial.print(ruta);
    Serial.print(" -> código "); Serial.println(codigo);
    if (codigo == 401) Serial.println("  (401: revise FIREBASE_AUTH o las reglas de la base de datos)");
  }
  return codigo == 200;
}

// Lectura en JSON. "ts" usa la hora del servidor de Firebase, así el ESP32 no necesita reloj.
String jsonLectura(const Estado& e) {
  char buf[400];
  snprintf(buf, sizeof(buf),
    "{\"ts\":{\".sv\":\"timestamp\"},\"t_int\":%.2f,\"t_ext\":%.1f,\"hum\":%.0f,\"dist\":%.1f,"
    "\"ocup\":%d,\"puerta\":%d,\"ventilador\":%d,\"cerradura\":%d,\"alarma\":%d,"
    "\"motivo\":\"%s\",\"error_sensor\":%d,\"uptime\":%lu}",
    e.tInt, e.tExt, e.humedad, e.distancia, e.ocupacion, e.puerta ? 1 : 0, e.ventilador ? 1 : 0,
    e.bloqueada ? 1 : 0, e.alarma ? 1 : 0, e.motivo, e.errorSensor ? 1 : 0, e.uptime);
  return String(buf);
}

String jsonEvento(const char* texto) {
  // El texto llega como "TIPO:detalle"
  String t = texto;
  int sep = t.indexOf(':');
  String tipo = sep > 0 ? t.substring(0, sep) : t;
  String detalle = sep > 0 ? t.substring(sep + 1) : "";
  detalle.replace("\"", "'");
  return "{\"ts\":{\".sv\":\"timestamp\"},\"tipo\":\"" + tipo + "\",\"detalle\":\"" + detalle + "\"}";
}

// =====================================================================
//  TELEGRAM
// =====================================================================
String textoEstado(const Estado& e) {
  String s = "🌡️ Interior: " + (e.errorSensor ? String("sin lectura") : String(e.tInt, 1) + " °C") + " (rango 2–8 °C)\n";
  s += "🌤️ Ambiente: " + String(e.tExt, 1) + " °C · " + String((int)e.humedad) + " % HR\n";
  s += "📦 Ocupación: " + String(e.ocupacion) + " %\n";
  s += "🚪 Tapa: " + String(e.puerta ? "abierta" : "cerrada") + " · Cerradura: " + (e.bloqueada ? "bloqueada" : "desbloqueada") + "\n";
  s += "🌀 Ventilador: " + String(e.ventilador ? "encendido" : "apagado") + "\n";
  if (e.alarma) s += "⚠️ Alarma: " + String(e.motivo);
  else          s += "✅ Sin alarmas";
  return s;
}

void atenderComandos(int n) {
  for (int i = 0; i < n; i++) {
    String chat = bot.messages[i].chat_id;
    String texto = bot.messages[i].text;
    texto.trim();
    int arroba = texto.indexOf('@');                 // en grupos llega "/estado@NombreBot"
    if (arroba > 0) texto = texto.substring(0, arroba);
    if (chat != CHAT_ID) {
      bot.sendMessage(chat, "No autorizado. Su chat ID es " + chat, "");
      continue;
    }
    if (texto == "/estado") {
      bot.sendMessage(chat, textoEstado(leerEstado()), "");
    } else if (texto == "/abrir") {
      pedirAbrir = true;
      bot.sendMessage(chat, "Desbloqueando la cerradura por 10 s...", "");
    } else if (texto == "/silenciar") {
      silenciadoHasta = millis() + T_SILENCIO;
      bot.sendMessage(chat, "🔕 Buzzer silenciado 5 min. Las alarmas siguen activas en la LCD y los LEDs.", "");
    } else {
      bot.sendMessage(chat, "Termo inteligente 2–8 °C\n"
                            "/estado – temperaturas, humedad, capacidad y tapa\n"
                            "/abrir – desbloquear la cerradura 10 s\n"
                            "/silenciar – apagar el buzzer 5 min\n"
                            "/ayuda – esta lista", "");
    }
  }
}

// =====================================================================
//  TAREA DE RED (núcleo 0): Wi-Fi + Firebase + Telegram
// =====================================================================
void tareaRed(void* parametro) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  clienteTelegram.setCACert(TELEGRAM_CERTIFICATE_ROOT);  // si el bot no responde, cambiar por setInsecure()
  clienteFirebase.setInsecure();                          // conexión cifrada sin validar certificado
  bool conectadoAntes = false, avisoTelegram = false;
  unsigned long tReintento = 0, tTelegram = 0, tActual = 0, tHistorial = 0;
  const bool usarFirebase = firebaseConfigurado();
  const bool usarTelegram = String(BOT_TOKEN).indexOf("TOKEN_QUE_DA") < 0;
  if (!usarTelegram) Serial.println("AVISO: BOT_TOKEN sin configurar; Telegram desactivado.");
  if (!usarFirebase) Serial.println("AVISO: FIREBASE_URL sin configurar; no se enviarán datos a la base de datos.");

  for (;;) {
    if (WiFi.status() != WL_CONNECTED) {
      if (conectadoAntes) { Serial.println("Wi-Fi desconectado, reintentando..."); conectadoAntes = false; }
      if (millis() - tReintento > 10000) {
        tReintento = millis();
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASS);
      }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    if (!conectadoAntes) {
      conectadoAntes = true;
      Serial.print("Wi-Fi conectado, IP: "); Serial.println(WiFi.localIP());
    }
    if (usarTelegram && !avisoTelegram)
      avisoTelegram = bot.sendMessage(CHAT_ID, "✅ Termo inteligente en línea. Escriba /ayuda.", "");

    // a) Mensajes pendientes para Telegram
    Mensaje m;
    while (xQueueReceive(colaTelegram, &m, 0) == pdTRUE) if (usarTelegram) bot.sendMessage(CHAT_ID, String(m.texto), "");

    // b) Eventos pendientes para Firebase
    Evento ev;
    while (usarFirebase && xQueueReceive(colaEventos, &ev, 0) == pdTRUE) firebaseEnviar("POST", "/termo/eventos", jsonEvento(ev.texto));

    // c) Estado en vivo y historial
    if (usarFirebase && millis() - tActual > T_FB_ACTUAL) {
      tActual = millis();
      firebaseEnviar("PUT", "/termo/actual", jsonLectura(leerEstado()));
    }
    if (usarFirebase && millis() - tHistorial > T_FB_HISTORIAL) {
      tHistorial = millis();
      firebaseEnviar("POST", "/termo/historial", jsonLectura(leerEstado()));
    }

    // d) Comandos de Telegram
    if (usarTelegram && millis() - tTelegram > T_TELEGRAM) {
      tTelegram = millis();
      int n = bot.getUpdates(bot.last_message_received + 1);
      while (n) { atenderComandos(n); n = bot.getUpdates(bot.last_message_received + 1); }
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// =====================================================================
//  SETUP
// =====================================================================
void setup() {
  Serial.begin(115200);
  Serial.setTimeout(200);
  delay(300);

  colaTelegram = xQueueCreate(10, sizeof(Mensaje));
  colaEventos  = xQueueCreate(20, sizeof(Evento));
  mutexEstado  = xSemaphoreCreateMutex();

  pinMode(PIN_PUERTA, INPUT_PULLUP);
  pinMode(PIN_VENTILADOR, OUTPUT);
  digitalWrite(PIN_VENTILADOR, LOW);
  pinMode(PIN_LED_OK, OUTPUT);
  pinMode(PIN_LED_ALARMA, OUTPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  digitalWrite(PIN_TRIG, LOW);

  iniciarLcd();
  lcdMensaje("Termo inteligente", "Iniciando...");

  sensorInt.begin();
  if (sensorInt.getDeviceCount() == 0)
    Serial.println("AVISO: no se detecta el DS18B20. Revise DATA en GPIO 4 y la resistencia de 4,7 kOhm.");
  sensorInt.setWaitForConversion(false);
  sensorInt.requestTemperatures();
  dht.begin();

  SPI.begin(18, 19, 23, PIN_RFID_SS);   // SCK, MISO, MOSI, SS
  rfid.PCD_Init();
  byte version = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  if (version == 0x00 || version == 0xFF)
    Serial.println("AVISO: no responde el RC522. Revise el cableado SPI y que esté a 3,3 V.");
  else { Serial.print("RC522 detectado, versión 0x"); Serial.println(version, HEX); }

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  cerradura.setPeriodHertz(50);
  cerradura.attach(PIN_SERVO, 500, 2400);
  moverServo(SERVO_BLOQUEADO);

  if (BUZZER_ACTIVO) { pinMode(PIN_BUZZER, OUTPUT); digitalWrite(PIN_BUZZER, LOW); }
  else { buzzerPwm.attachPin(PIN_BUZZER, 2000, 10); buzzerPwm.writeScaled(0.0); }
  ponerBuzzer(0);

  publicarEstado();
  registrarEvento("SISTEMA_INICIADO");
  xTaskCreatePinnedToCore(tareaRed, "red", 16384, NULL, 1, NULL, 0);

  Serial.println("Sistema iniciado. Pase una tarjeta (el UID aparece abajo) o escriba un UID en el monitor serie.");
  Serial.println("t_s,t_int_C,t_ext_C,hum_pct,dist_cm,ocup_pct,puerta,ventilador_pin,cerradura,alarma,motivo,err_ds,err_dht");
}

// =====================================================================
//  LOOP (núcleo 1): control
// =====================================================================
void loop() {
  unsigned long ahora = millis();

  // 1) Temperatura interna con el DS18B20 (cada 1 s, sin bloquear)
  if (ahora - tUltimaLectura >= T_LECTURA) {
    tUltimaLectura = ahora;
    float li = sensorInt.getTempCByIndex(0);
    errorSensor = (li == DEVICE_DISCONNECTED_C || li == 85.0);  // 85 °C = lectura inválida del DS18B20
    if (!errorSensor) tInt = li;
    sensorInt.requestTemperatures();
  }

  // 1b) Temperatura y humedad del ambiente con el DHT11 (cada 2 s)
  if (ahora - tUltimoDht >= T_DHT) {
    tUltimoDht = ahora;
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    errorDht = isnan(h) || isnan(t);
    if (!errorDht) { humedad = h; tExt = t; }
  }

  // 1c) Capacidad con el HC-SR04 (solo con la tapa cerrada, porque el sensor va en la tapa)
  if (ahora - tUltimoNivel >= T_NIVEL && !puertaAbierta) {
    tUltimoNivel = ahora;
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    unsigned long eco = pulseIn(PIN_ECHO, HIGH, 30000);
    errorNivel = (eco == 0);
    if (!errorNivel) {
      distancia = eco * 0.0343 / 2.0;
      float d = constrain(distancia, DIST_LLENA, DIST_VACIA);
      ocupacion = (int)((DIST_VACIA - d) * 100.0 / (DIST_VACIA - DIST_LLENA));
      if (ocupacion >= OCUP_ALTA && !capacidadAlta) {
        capacidadAlta = true;
        registrarEvento("CAPACIDAD_ALTA:" + String(ocupacion) + "%");
        notificar("📦 La caja está casi llena: " + String(ocupacion) + " %");
      }
      if (ocupacion < OCUP_ALTA - 10 && capacidadAlta) {
        capacidadAlta = false;
        registrarEvento("CAPACIDAD_NORMAL:" + String(ocupacion) + "%");
      }
    }
  }

  // 2) Lector RFID RC522 (y UID escrito en el monitor serie para pruebas)
  String uid = leerTarjeta();
  if (uid.length() > 0) {
    if (uid != ultimoUid || ahora - tUltimaTarjeta > T_TARJETA) {
      Serial.println("UID leido: " + uid);
      procesarUID(uid);
    }
    ultimoUid = uid;
    tUltimaTarjeta = ahora;
  }
  if (Serial.available()) {
    String s = Serial.readStringUntil('\n');
    s.trim();
    s.toUpperCase();
    if (s.length() > 0) procesarUID(s);
  }

  // 2b) Orden /abrir recibida desde Telegram
  if (pedirAbrir) {
    pedirAbrir = false;
    ultimoUsuario = "Telegram";
    desbloquear();
    registrarEvento("ACCESO_REMOTO:Telegram");
    lcdMensaje("Acceso remoto", "Telegram");
  }

  ahora = millis();   // actualizar la hora después de leer la tarjeta

  // 3) Tapa (reed switch) con antirrebote
  bool nivel = digitalRead(PIN_PUERTA);
  bool lecturaPuerta = PUERTA_ABIERTA_EN_ALTO ? (nivel == HIGH) : (nivel == LOW);
  if (lecturaPuerta != puertaLeida) { puertaLeida = lecturaPuerta; tCambioPuerta = ahora; }
  if (ahora - tCambioPuerta > T_ANTIRREBOTE) puertaEstable = puertaLeida;
  bool puerta = puertaEstable;
  if (puerta && !puertaAbierta) {
    puertaAbierta = true;
    tAperturaPuerta = ahora;
    aperturaAutorizada = desbloqueada;
    registrarEvento(aperturaAutorizada ? "PUERTA_ABIERTA:" + ultimoUsuario : "PUERTA_FORZADA");
  } else if (!puerta && puertaAbierta) {
    puertaAbierta = false;
    registrarEvento("PUERTA_CERRADA");
    bloquear();
  }
  if (desbloqueada && !puertaAbierta && ahora - tDesbloqueo > T_DESBLOQUEO) bloquear();

  // 4) Control ON/OFF con histéresis (+ compensación por ambiente caliente)
  float tOn = (USAR_COMPENSACION && !errorDht && tExt > TEXT_CALOR) ? T_VENT_ON_CALOR : T_VENT_ON;
  if (!errorSensor) {
    if (tInt >= tOn)             ventiladorOn = true;
    else if (tInt <= T_VENT_OFF) ventiladorOn = false;
  }
  ventiladorSalida = ventiladorOn && !puertaAbierta;   // con la tapa abierta no se bota el frío
  digitalWrite(PIN_VENTILADOR, (TEST_VENTILADOR || ventiladorSalida) ? HIGH : LOW);   // PRUEBA: forzado

  // 5) Alarmas
  alarma = false;
  motivoAlarma = "OK";
  if (errorSensor)       { alarma = true; motivoAlarma = "FALLA SENSOR"; }
  else if (tInt > T_MAX) { alarma = true; motivoAlarma = "TEMP ALTA"; }
  else if (tInt < T_MIN) { alarma = true; motivoAlarma = "TEMP BAJA"; }
  if (puertaAbierta && !aperturaAutorizada) {
    alarma = true; motivoAlarma = "PUERTA FORZADA";
  } else if (puertaAbierta && ahora - tAperturaPuerta > T_PUERTA_MAX) {
    alarma = true; motivoAlarma = "PUERTA ABIERTA";
  }

  // 5b) Aviso a Telegram y a Firebase cuando la alarma cambia y se mantiene 3 s
  static String motivoCandidato = "OK", motivoNotificado = "OK";
  static unsigned long tCandidato = 0;
  if (motivoAlarma != motivoCandidato) { motivoCandidato = motivoAlarma; tCandidato = ahora; }
  if (motivoCandidato != motivoNotificado && ahora - tCandidato > T_CONFIRMAR) {
    motivoNotificado = motivoCandidato;
    if (motivoNotificado == "OK") {
      registrarEvento("ALARMA_FIN");
      notificar("✅ El termo volvió a la normalidad. Ti = " + String(tInt, 1) + " °C");
    } else {
      registrarEvento("ALARMA:" + motivoNotificado);
      notificar("⚠️ ALARMA: " + motivoNotificado + "\nTi = " + String(tInt, 1) + " °C · Te = " +
                String(tExt, 1) + " °C · Tapa " + (puertaAbierta ? "abierta" : "cerrada"));
    }
  }

  // 6) Buzzer y LEDs
  bool silenciado = (long)(silenciadoHasta - ahora) > 0;
  if (alarma && silenciado)                           ponerBuzzer(0);
  else if (alarma)                                    ponerBuzzer(((ahora / 500) % 2 == 0) ? 2000 : 0);
  else if (tDenegado > 0 && ahora - tDenegado < 600) ponerBuzzer(400);
  else                                                ponerBuzzer(0);
  digitalWrite(PIN_LED_OK, alarma ? LOW : HIGH);
  digitalWrite(PIN_LED_ALARMA, (alarma && (ahora / 250) % 2 == 0) ? HIGH : LOW);

  // 7) Pantalla LCD
  if (ahora - tUltimaPantalla > T_PANTALLA && ahora - tMensaje > T_MENSAJE) {
    tUltimaPantalla = ahora;
    String l1 = "Ti:" + (errorSensor ? String("--.-") : String(tInt, 1)) +
                "C Te:" + (errorDht ? String("--") : String(tExt, 0)) + "C";
    String l2;
    if (alarma) l2 = "!" + motivoAlarma;
    else if (desbloqueada && !puertaAbierta) {
      long restante = ((long)T_DESBLOQUEO - (long)(ahora - tDesbloqueo)) / 1000 + 1;
      if (restante < 0) restante = 0;
      l2 = "Abra puerta: " + String(restante) + "s";
    }
    else if ((ahora / 3000) % 2 == 1)
      l2 = "H:" + String((int)humedad) + "% Ocup:" + String(ocupacion) + "%";
    else l2 = String("P:") + (puertaAbierta ? "ABI" : "CER") +
              " V:" + (ventiladorSalida ? "ON " : "OFF") +
              " " + (desbloqueada ? "ABT" : "BLQ");
    lcdLineas(l1, l2);
  }

  // 8) Estado compartido con la tarea de red (cada 500 ms)
  if (ahora - tUltimoCompartido > 500) {
    tUltimoCompartido = ahora;
    publicarEstado();
  }

  // 9) Registro CSV por el monitor serie
  if (ahora - tUltimoRegistro > T_REGISTRO) {
    tUltimoRegistro = ahora;
    Serial.print(ahora / 1000);             Serial.print(",");
    Serial.print(tInt, 1);                  Serial.print(",");
    Serial.print(tExt, 1);                  Serial.print(",");
    Serial.print(humedad, 0);               Serial.print(",");
    Serial.print(distancia, 1);             Serial.print(",");
    Serial.print(ocupacion);                Serial.print(",");
    Serial.print(puertaAbierta ? 1 : 0);    Serial.print(",");
    Serial.print(digitalRead(PIN_VENTILADOR)); Serial.print(",");   // PRUEBA: pin real
    Serial.print(desbloqueada ? 0 : 1);     Serial.print(",");
    Serial.print(alarma ? 1 : 0);           Serial.print(",");
    Serial.print(motivoAlarma);             Serial.print(",");
    Serial.print(errorSensor ? 1 : 0);      Serial.print(",");
    Serial.println(errorDht ? 1 : 0);
  }

  delay(20);
}

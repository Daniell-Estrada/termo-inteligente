/*
  Pruebas unitarias de componentes del termo inteligente (sin Wi-Fi, sin Firebase).
  Monitor serie a 115200. Cada prueba imprime una línea "RESULTADO,<componente>,OK|FALLA,<detalle>".

  Comandos:
    a  todas las pruebas automáticas (DS18B20, DHT11, OLED, reed, ventilador, servo)
    t  DS18B20          h  DHT11          o  OLED
    r  reed: muestra cada cambio durante 15 s (acerque y aleje el imán)
    b  buzzer: 1 s continuo (activo) y 1 s de tono (pasivo)
    d  diagnóstico crudo del DHT11 (nivel del pin y flancos)
    u  HC-SR04: 5 lecturas de distancia
    f  RC522: verifica el chip y espera una tarjeta 10 s
    v  ventilador: 15 s encendido          s  servo: abre y cierra
    p  puerta: el servo cierra (160°), abre (0°) y cierra; se verifica que el reed cambie
    c  cerrar la puerta (148°, queda sujeta)     x  abrir la puerta (0°, se suelta)

  Pines iguales a termo_v3_oled.ino.
*/
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHT.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <SPI.h>
#include <MFRC522.h>

#define PIN_TEMP_INT    4
#define PIN_DHT         15
#define PIN_PUERTA      27
#define PIN_VENTILADOR  26
#define PIN_SERVO       18
#define PIN_BUZZER      25
#define PIN_TRIG        16
#define PIN_ECHO        34
#define PIN_RFID_SS     5
#define PIN_RFID_RST    17
#define PIN_RFID_SCK    13
#define PIN_RFID_MISO   19
#define PIN_RFID_MOSI   23

// Lógica del montaje: 0° (500 us) = puerta ABIERTA, 160° (2278 us) = puerta CERRADA y bloqueada
const int SERVO_US_BLOQUEADO    = 2144;   // ≈148°
const int SERVO_US_DESBLOQUEADO = 500;

OneWire ow(PIN_TEMP_INT);
DallasTemperature ds(&ow);
DHT dht(PIN_DHT, DHT11);
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
Servo servo;
MFRC522 rfid(PIN_RFID_SS, PIN_RFID_RST);
bool oledOk = false;

void resultado(const char* comp, bool ok, String detalle) {
  Serial.printf("RESULTADO,%s,%s,%s\n", comp, ok ? "OK" : "FALLA", detalle.c_str());
}

void pruebaDs18b20() {
  int n = ds.getDeviceCount();
  if (n == 0) { resultado("DS18B20", false, "no detectado en GPIO 4 (revise DATA y la resistencia de 4,7k)"); return; }
  float suma = 0, mn = 999, mx = -999; int validas = 0;
  for (int i = 0; i < 5; i++) {
    ds.requestTemperatures();
    float t = ds.getTempCByIndex(0);
    if (t != DEVICE_DISCONNECTED_C && t != 85.0) { suma += t; mn = min(mn, t); mx = max(mx, t); validas++; }
  }
  if (validas < 5) { resultado("DS18B20", false, String(validas) + "/5 lecturas validas (85 C = sin resistencia de 4,7k)"); return; }
  float prom = suma / 5;
  bool ok = prom > -10 && prom < 60 && (mx - mn) < 0.5;
  resultado("DS18B20", ok, String(prom, 2) + " C, variacion " + String(mx - mn, 2) + " C");
}

void pruebaDht11() {
  float h = NAN, t = NAN;
  for (int i = 0; i < 3 && (isnan(h) || isnan(t)); i++) { delay(2100); h = dht.readHumidity(); t = dht.readTemperature(); }
  if (isnan(h) || isnan(t)) { resultado("DHT11", false, "sin lectura en GPIO 15 (revise DATA y VCC 3,3 V)"); return; }
  bool ok = t > 0 && t < 50 && h >= 20 && h <= 95;   // rango de medida del DHT11
  resultado("DHT11", ok, String(t, 1) + " C, " + String(h, 0) + " %HR");
}

void pruebaOled() {
  if (!oledOk) { resultado("OLED", false, "no responde en 0x3C/0x3D (SDA 21, SCL 22, VCC 3,3 V)"); return; }
  oled.clearDisplay(); oled.fillRect(0, 0, 128, 64, SSD1306_WHITE); oled.display(); delay(700);
  oled.clearDisplay(); oled.drawRect(0, 0, 128, 64, SSD1306_WHITE);
  oled.setTextColor(SSD1306_WHITE); oled.setTextSize(2); oled.setCursor(10, 14); oled.print("PRUEBA");
  oled.setTextSize(1); oled.setCursor(10, 40); oled.print("OLED OK 128x64"); oled.display();
  resultado("OLED", true, "responde en I2C; confirme a la vista: pantalla blanca y luego 'PRUEBA' con marco");
}

void pruebaReed(unsigned long ms) {
  int ultimo = digitalRead(PIN_PUERTA), cambios = 0;
  Serial.printf("Reed inicial: %s (GPIO 27 = %d). Acerque y aleje el iman...\n", ultimo ? "ALTO" : "BAJO", ultimo);
  unsigned long t0 = millis();
  while (millis() - t0 < ms) {
    int v = digitalRead(PIN_PUERTA);
    if (v != ultimo) { cambios++; Serial.printf("  cambio %d: %s\n", cambios, v ? "ALTO (sin iman)" : "BAJO (iman cerca)"); ultimo = v; delay(50); }
  }
  resultado("REED", cambios >= 2, String(cambios) + " cambios en " + String(ms / 1000) + " s" +
            (cambios == 0 ? " (si nadie movio el iman, repita con 'r')" : ""));
}

void pruebaVentilador() {
  digitalWrite(PIN_VENTILADOR, HIGH); Serial.println("Ventilador ENCENDIDO 15 s...");
  delay(15000);
  digitalWrite(PIN_VENTILADOR, LOW);  Serial.println("Ventilador APAGADO");
  resultado("VENTILADOR", true, "GPIO 26 conmuto; confirme a la vista que giro 15 s y se detuvo");
}

void pruebaServo() {
  servo.attach(PIN_SERVO, 500, 2500);
  for (int us : {SERVO_US_BLOQUEADO, SERVO_US_DESBLOQUEADO, SERVO_US_BLOQUEADO}) {
    int desde = servo.readMicroseconds();
    for (int t = 0; t <= 300; t += 20) {
      float k = (1 - cos(PI * t / 300.0)) / 2;
      servo.writeMicroseconds(desde + (us - desde) * k); delay(20);
    }
    Serial.printf("  servo en %d us\n", us); delay(800);
  }
  servo.detach();
  resultado("SERVO", true, "GPIO 18 envio cerrado-abierto-cerrado; confirme a la vista el recorrido");
}

// Diagnóstico crudo del DHT11 en GPIO 15 (sin librería): nivel en reposo y flancos tras el pulso de inicio
void diagDht() {
  pinMode(PIN_DHT, INPUT_PULLUP); delay(100);
  int reposo = digitalRead(PIN_DHT);
  pinMode(PIN_DHT, OUTPUT); digitalWrite(PIN_DHT, LOW); delay(20);
  pinMode(PIN_DHT, INPUT_PULLUP); delayMicroseconds(40);
  int flancos = 0, ultimo = digitalRead(PIN_DHT); unsigned long t0 = micros();
  while (micros() - t0 < 8000) { int v = digitalRead(PIN_DHT); if (v != ultimo) { flancos++; ultimo = v; } }
  Serial.printf("DIAG DHT11: nivel en reposo=%d (1 = bien con pull-up), flancos tras pulso=%d (un DHT11 sano da ~80+)\n", reposo, flancos);
  resultado("DHT11_RAW", flancos > 20, reposo == 1 && flancos > 20 ? "responde en el pin" :
            (reposo == 0 ? "el pin esta en BAJO: DATA cortocircuitado a GND o VCC/GND invertidos" :
             "no responde: revise VCC a 3V3, GND y DATA al GPIO 15, o sensor dañado"));
}

// HC-SR04: 5 lecturas; pasa si todas tienen eco y varían menos de 2 cm
void pruebaUltrasonico() {
  float mn = 999, mx = -1, suma = 0; int validas = 0;
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_TRIG, LOW); delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10); digitalWrite(PIN_TRIG, LOW);
    unsigned long eco = pulseIn(PIN_ECHO, HIGH, 30000);
    if (eco > 0) { float d = eco * 0.0343 / 2.0; suma += d; mn = min(mn, d); mx = max(mx, d); validas++; }
    Serial.printf("  lectura %d: %s\n", i + 1, eco ? (String(eco * 0.0343 / 2.0, 1) + " cm").c_str() : "sin eco");
    delay(100);
  }
  if (validas == 0) { resultado("HC-SR04", false, "sin eco: revise VCC a 5 V, TRIG->16, ECHO->divisor->34"); return; }
  bool ok = validas == 5 && (mx - mn) < 2.0;
  resultado("HC-SR04", ok, String(validas) + "/5 con eco, promedio " + String(suma / validas, 1) + " cm, variacion " + String(mx - mn, 1) + " cm");
}

// RC522: verifica el chip y espera una tarjeta 10 s
void pruebaRfid() {
  byte v = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  if (v == 0x00 || v == 0xFF) { resultado("RC522", false, "no responde (version 0x" + String(v, HEX) + "): revise 3,3 V, SDA->5, SCK->13, MOSI->23, MISO->19, RST->17"); return; }
  Serial.printf("RC522 version 0x%02X. Acerque una tarjeta (10 s)...\n", v);
  unsigned long t0 = millis();
  while (millis() - t0 < 10000) {
    if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
      String uid;
      for (byte i = 0; i < rfid.uid.size; i++) { if (rfid.uid.uidByte[i] < 0x10) uid += "0"; uid += String(rfid.uid.uidByte[i], HEX); }
      uid.toUpperCase(); rfid.PICC_HaltA();
      resultado("RC522", true, "version 0x" + String(v, HEX) + ", tarjeta UID " + uid);
      return;
    }
    delay(50);
  }
  resultado("RC522", true, "chip responde (version 0x" + String(v, HEX) + "), no se paso tarjeta en 10 s");
}

// Buzzer: 1 s de voltaje continuo (suena si es ACTIVO) y luego 1 s de tono (suena si es PASIVO)
void pruebaBuzzer() {
  Serial.println("Buzzer fase 1: voltaje continuo 1 s (activo)...");
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, HIGH); delay(1000); digitalWrite(PIN_BUZZER, LOW);
  delay(700);
  Serial.println("Buzzer fase 2: tono 2 kHz 1 s (pasivo)...");
  tone(PIN_BUZZER, 2000); delay(1000); noTone(PIN_BUZZER);
  digitalWrite(PIN_BUZZER, LOW);
  resultado("BUZZER", true, "GPIO 25 conmuto. Fase 1 suena = ACTIVO (BUZZER_ACTIVO=true); solo fase 2 = PASIVO (false)");
}

// Mueve el servo con la curva suave y lo deja sujeto (no hace detach)
void servoA(int us) {
  if (!servo.attached()) { servo.attach(PIN_SERVO, 500, 2500); servo.writeMicroseconds(SERVO_US_BLOQUEADO); delay(300); }
  int desde = servo.readMicroseconds();
  for (int t = 0; t <= 300; t += 20) {
    float k = (1 - cos(PI * t / 300.0)) / 2;
    servo.writeMicroseconds(desde + (us - desde) * k); delay(20);
  }
}

// El servo abre la puerta (0° -> 160°) y el reed debe cambiar de estado
void pruebaPuerta() {
  servoA(SERVO_US_BLOQUEADO); delay(800);
  int cerrada = digitalRead(PIN_PUERTA);
  servoA(SERVO_US_DESBLOQUEADO); delay(1200);
  int abierta = digitalRead(PIN_PUERTA);
  servoA(SERVO_US_BLOQUEADO); delay(1200);
  int cerrada2 = digitalRead(PIN_PUERTA);
  servo.detach();
  bool ok = (cerrada != abierta) && (cerrada == cerrada2);
  resultado("PUERTA+REED", ok, String("cerrada=") + cerrada + " abierta=" + abierta + " cerrada otra vez=" + cerrada2 +
            (ok ? (cerrada == 0 ? " (iman cerca = BAJO: PUERTA_ABIERTA_EN_ALTO = true)" : " (al reves: PUERTA_ABIERTA_EN_ALTO = false)")
                : " (el reed no cambio: revise S->27, posicion del iman o si la puerta abre)"));
}

void setup() {
  Serial.begin(115200); delay(300);
  pinMode(PIN_PUERTA, INPUT_PULLUP);
  pinMode(PIN_VENTILADOR, OUTPUT); digitalWrite(PIN_VENTILADOR, LOW);
  pinMode(PIN_TRIG, OUTPUT); digitalWrite(PIN_TRIG, LOW); pinMode(PIN_ECHO, INPUT);
  SPI.begin(PIN_RFID_SCK, PIN_RFID_MISO, PIN_RFID_MOSI, PIN_RFID_SS); rfid.PCD_Init();
  Wire.begin(21, 22);
  for (byte a : {0x3C, 0x3D}) {
    if (oledOk) break;
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0 && oled.begin(SSD1306_SWITCHCAPVCC, a)) oledOk = true;
  }
  ds.begin(); dht.begin();
  Serial.println("LISTO. Comandos: a t h o r v s p b c x d u f");
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  switch (c) {
    case 'a': Serial.println("== Pruebas automaticas ==");
              pruebaDs18b20(); pruebaDht11(); pruebaOled(); pruebaUltrasonico(); pruebaRfid(); pruebaBuzzer(); pruebaVentilador(); pruebaPuerta(); servoA(SERVO_US_BLOQUEADO);
              Serial.println("== Fin =="); break;
    case 't': pruebaDs18b20(); break;
    case 'h': pruebaDht11(); break;
    case 'o': pruebaOled(); break;
    case 'r': pruebaReed(15000); break;
    case 'v': pruebaVentilador(); break;
    case 's': pruebaServo(); break;
    case 'p': pruebaPuerta(); break;
    case 'b': pruebaBuzzer(); break;
    case 'd': diagDht(); break;
    case 'u': pruebaUltrasonico(); break;
    case 'f': pruebaRfid(); break;
    case 'c': servoA(SERVO_US_BLOQUEADO); Serial.println("Puerta CERRADA (148 grados, servo sujeto)"); break;
    case 'x': servoA(SERVO_US_DESBLOQUEADO); delay(300); servo.detach(); Serial.println("Puerta ABIERTA (0 grados, servo suelto)"); break;
  }
}

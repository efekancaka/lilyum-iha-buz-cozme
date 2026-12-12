#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <ESP32Servo.h>

#define DHTPIN          4
#define DHTTYPE         DHT11

#define OLED_SDA        8
#define OLED_SCL        9
#define SCREEN_WIDTH    128
#define SCREEN_HEIGHT   64

#define SERVO_PIN       14
#define HEATER_LED_PIN  15
#define LED_HUM_PIN     16
#define LED_TEMP_PIN    17
#define BUZZER_PIN      18

#define BTN_HUM_PIN     6
#define BTN_TEMP_PIN    7

const char* ssid     = "Lilium Telemetri";
const char* password = "12345678";

WebServer server(80);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
DHT dht(DHTPIN, DHTTYPE);
Servo heaterServo;

const float NEM_ESIGI       = 70.0;
const float SICAKLIK_ESIGI  = 5.0;

const int SERVO_ACIK_ACI    = 10;
const int SERVO_TEMAS_ACI   = 0;

float sicaklik = 20.0;
float nem      = 40.0;

bool testNemKilitli      = false;
bool testSicaklikKilitli = false;
bool sonBtnHumDurum      = HIGH;
bool sonBtnTempDurum     = HIGH;

bool isiticiAktif        = false;
String sistemMesaji      = "SISTEM HAZIR";

unsigned long sonGuncellemeZamani = 0;

void kisaBip(int tekrar, int sureMs) {
  for (int i = 0; i < tekrar; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(sureMs);
    digitalWrite(BUZZER_PIN, LOW);
    if (i < tekrar - 1) {
      delay(80);
    }
  }
}

void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="tr">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <meta http-equiv="refresh" content="1">
  <title>Lilium Telemetri</title>
  <style>
    body { font-family: Arial, sans-serif; background-color: #0b1120; color: #f8fafc; text-align: center; margin: 0; padding: 16px; }
    h1 { color: #38bdf8; font-size: 22px; margin-bottom: 4px; letter-spacing: 1px; }
    .sub { color: #94a3b8; font-size: 13px; margin-bottom: 18px; }
    .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; max-width: 480px; margin: auto; }
    .card { background: #1e293b; padding: 16px; border-radius: 12px; border: 1px solid #334155; }
    .full { grid-column: span 2; }
    .val { font-size: 30px; font-weight: bold; margin: 8px 0; color: #38bdf8; }
    .label { font-size: 12px; color: #cbd5e1; text-transform: uppercase; letter-spacing: 0.5px; }
    .status-on { color: #ef4444; font-weight: bold; font-size: 18px; margin-top: 6px; }
    .status-off { color: #22c55e; font-weight: bold; font-size: 18px; margin-top: 6px; }
    .badge { display: inline-block; padding: 4px 10px; border-radius: 6px; font-size: 13px; font-weight: bold; margin-top: 6px; }
    .badge-test { background: #f59e0b; color: #000; }
    .badge-real { background: #334155; color: #e2e8f0; }
  </style>
</head>
<body>
  <h1>LILIUM TELEMETRİ</h1>
  <div class="sub">İHA Kanat Buzlanma Önleme (Anti-Icing) Yer İstasyonu</div>
  <div class="grid">
    <div class="card">
      <div class="label">Kanat Sıcaklığı</div>
      <div class="val">)rawliteral" + String(sicaklik, 1) + R"rawliteral( °C</div>
    </div>
    <div class="card">
      <div class="label">Bağıl Nem</div>
      <div class="val">)rawliteral" + String(nem, 0) + R"rawliteral( %</div>
    </div>
    <div class="card full">
      <div class="label">Sistem & Isıtıcı Durumu</div>
      <div class=")rawliteral" + String(isiticiAktif ? "status-on" : "status-off") + R"rawliteral(">)rawliteral" + sistemMesaji + R"rawliteral(</div>
    </div>
    <div class="card">
      <div class="label">Servo Mekanik Anahtar</div>
      <div class="val" style="font-size:18px;">)rawliteral" + String(isiticiAktif ? "TEMAS (35°)" : "AÇIK (0°)") + R"rawliteral(</div>
    </div>
    <div class="card">
      <div class="label">Veri Kaynağı</div>
      <div><span class="badge )rawliteral" + String((testNemKilitli || testSicaklikKilitli) ? "badge-test" : "badge-real") + R"rawliteral(">)rawliteral" + String((testNemKilitli || testSicaklikKilitli) ? "TEST MODU" : "CANLI SENSÖR") + R"rawliteral(</span></div>
    </div>
  </div>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", html);
}

void oledGuncelle() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("LILIUM ANTI-ICING");
  if (testNemKilitli || testSicaklikKilitli) {
    display.setCursor(104, 0);
    display.print("[T]");
  }
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  display.setCursor(0, 16);
  display.print("Sicaklik: ");
  display.print(sicaklik, 1);
  display.println(" C");

  display.setCursor(0, 28);
  display.print("Nem     : %");
  display.println(nem, 0);

  display.drawLine(0, 40, 128, 40, SSD1306_WHITE);

  display.setCursor(0, 46);
  display.println(sistemMesaji);

  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println("\n=== LILIUM IHA ANTI-ICING SISTEMI BASLATILIYOR ===");

  pinMode(HEATER_LED_PIN, OUTPUT);
  pinMode(LED_HUM_PIN, OUTPUT);
  pinMode(LED_TEMP_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(BTN_HUM_PIN, INPUT_PULLUP);
  pinMode(BTN_TEMP_PIN, INPUT_PULLUP);

  digitalWrite(HEATER_LED_PIN, LOW);
  digitalWrite(LED_HUM_PIN, LOW);
  digitalWrite(LED_TEMP_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  dht.begin();
  heaterServo.attach(SERVO_PIN);
  heaterServo.write(SERVO_ACIK_ACI);

  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("[UYARI] OLED ekran bulunamadi! SDA=8, SCL=9 kontrol edin.");
  } else {
    Serial.println("[OK] OLED ekran aktif.");
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 26);
  display.println("Lilium Baslatiliyor...");
  display.display();

  WiFi.softAP(ssid, password);
  Serial.print("[OK] Wi-Fi Agi: ");
  Serial.println(ssid);
  Serial.print("[OK] Telemetri Adresi: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.begin();

  kisaBip(1, 120);
}

void loop() {
  server.handleClient();

  bool suAnBtnHum = digitalRead(BTN_HUM_PIN);
  if (sonBtnHumDurum == HIGH && suAnBtnHum == LOW) {
    testNemKilitli = !testNemKilitli;
    digitalWrite(LED_HUM_PIN, testNemKilitli ? HIGH : LOW);
    kisaBip(1, 40);
    Serial.println(testNemKilitli ? ">> NEM TEST KILITLI (%80)" : ">> NEM TEST KAPALI");
    delay(50);
  }
  sonBtnHumDurum = suAnBtnHum;

  bool suAnBtnTemp = digitalRead(BTN_TEMP_PIN);
  if (sonBtnTempDurum == HIGH && suAnBtnTemp == LOW) {
    testSicaklikKilitli = !testSicaklikKilitli;
    digitalWrite(LED_TEMP_PIN, testSicaklikKilitli ? HIGH : LOW);
    kisaBip(1, 40);
    Serial.println(testSicaklikKilitli ? ">> SICAKLIK TEST KILITLI (0 C)" : ">> SICAKLIK TEST KAPALI");
    delay(50);
  }
  sonBtnTempDurum = suAnBtnTemp;

  float okunanTemp = dht.readTemperature();
  float okunanHum  = dht.readHumidity();

  if (testSicaklikKilitli) {
    sicaklik = 0.0;
  } else if (!isnan(okunanTemp)) {
    sicaklik = okunanTemp;
  }

  if (testNemKilitli) {
    nem = 80.0;
  } else if (!isnan(okunanHum)) {
    nem = okunanHum;
  }

  if (nem >= NEM_ESIGI && sicaklik < SICAKLIK_ESIGI) {
    if (!isiticiAktif) {
      isiticiAktif = true;
      heaterServo.write(SERVO_TEMAS_ACI);
      digitalWrite(HEATER_LED_PIN, HIGH);
      kisaBip(2, 120);
      Serial.println("!!! BUZLANMA RISKI -> SERVO TEMAS ETTI, ISITICI AKTIF !!!");
    }
    sistemMesaji = "ISITICI AKTIF!";
  }
  else if (sicaklik >= SICAKLIK_ESIGI && isiticiAktif) {
    isiticiAktif = false;
    heaterServo.write(SERVO_ACIK_ACI);
    digitalWrite(HEATER_LED_PIN, LOW);
    kisaBip(1, 200);
    sistemMesaji = "ISITMA TAMAMLANDI";
    Serial.println("--- SICAKLIK GUVENLI -> SERVO AYRILDI, ISITICI KAPALI ---");
  }
  else if (!isiticiAktif) {
    digitalWrite(HEATER_LED_PIN, LOW);
    if (sicaklik < SICAKLIK_ESIGI && nem < NEM_ESIGI) {
      sistemMesaji = "KURU HAVA-ISITMA YOK";
    } else {
      sistemMesaji = "NORMAL DURUM";
    }
  }

  if (millis() - sonGuncellemeZamani >= 500) {
    sonGuncellemeZamani = millis();
    oledGuncelle();

    Serial.print("Sicaklik: "); Serial.print(sicaklik, 1);
    Serial.print(" C | Nem: %"); Serial.print(nem, 0);
    Serial.print(" | Isitici: "); Serial.print(isiticiAktif ? "AKTIF" : "KAPALI");
    Serial.print(" | Servo: "); Serial.print(isiticiAktif ? "35 deg" : "0 deg");
    Serial.print(" | Durum: "); Serial.println(sistemMesaji);
  }

  delay(20);
}

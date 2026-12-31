// =========================================================
// 1. TEMPEL 3 BARIS TOKEN DARI BLYNK DI SINI (WAJIB PALING ATAS)
// =========================================================
#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smart Warehouse"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <SPI.h>
#include <SD.h>

// =========================================================
// 2. KONFIGURASI WIFI (Wajib 2.4 GHz — Hotspot HP aman!)
// =========================================================
char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

// =========================================================
// 3. DEFINISI PIN HARDWARE
// =========================================================
#define DHTPIN    4
#define DHTTYPE   DHT11
#define POT_PIN   34
#define RELAY_PIN 26
#define SD_CS_PIN 5

const bool RELAY_ACTIVE_LOW = true;

// =========================================================
// 4. AMBANG BATAS (THRESHOLD)
// Sesuaikan ke 70.0 & 32.0 saat demo di ruangan ber-AC (standar modul)
// =========================================================
const float HUMIDITY_THRESHOLD = 70.0;
const float TEMP_THRESHOLD     = 32.0;
const int   GAS_THRESHOLD      = 3000;

DHT dht(DHTPIN, DHTTYPE);

// Non-blocking timers pakai millis()
unsigned long lastTelemetryMillis = 0;
unsigned long lastLogMillis       = 0;
const unsigned long TELEMETRY_INTERVAL = 2000; // Kirim Blynk tiap 2 detik
const unsigned long LOG_INTERVAL       = 5000; // Catat JSON ke SD tiap 5 detik

bool  sdReady     = false;
float currentTemp = 0.0;
float currentHum  = 0.0;
int   currentGas  = 0;
bool  fanStatus   = false;
bool  dhtValid    = false;

void setFan(bool state) {
  fanStatus = state;
  if (RELAY_ACTIVE_LOW) {
    digitalWrite(RELAY_PIN, state ? LOW : HIGH);
  } else {
    digitalWrite(RELAY_PIN, state ? HIGH : LOW);
  }
}

void readSensorsAndControl() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  currentGas = analogRead(POT_PIN);

  if (!isnan(h) && !isnan(t)) {
    currentHum = h;
    currentTemp = t;
    dhtValid = true;
  } else {
    dhtValid = false;
    Serial.println("[WARN] Gagal membaca sensor DHT11!");
  }

  // Logika Hibrida OR (||)
  bool highHum  = dhtValid && (currentHum > HUMIDITY_THRESHOLD);
  bool highTemp = dhtValid && (currentTemp > TEMP_THRESHOLD);
  bool highGas  = (currentGas > GAS_THRESHOLD);

  setFan(highHum || highTemp || highGas);
}

void logToSDCard() {
  // Kemas data ke format JSON sintaktik (Konsep Interoperabilitas)
  String jsonPayload = "{";
  jsonPayload += "\"uptime_ms\":" + String(millis()) + ",";
  jsonPayload += "\"suhu_c\":" + String(currentTemp, 1) + ",";
  jsonPayload += "\"kelembapan_persen\":" + String(currentHum, 1) + ",";
  jsonPayload += "\"gas_adc\":" + String(currentGas) + ",";
  jsonPayload += "\"status_kipas\":\"" + String(fanStatus ? "ON" : "OFF") + "\"";
  jsonPayload += "}";

  Serial.println("[JSON] " + jsonPayload);

  if (!sdReady) {
    Serial.println("[SD] Skip simpan (Micro SD belum terdeteksi).");
    return;
  }

  File logFile = SD.open("/warehouse_log.txt", FILE_APPEND);
  if (logFile) {
    logFile.println(jsonPayload);
    logFile.close();
    Serial.println("[SD] OK -> Tersimpan ke /warehouse_log.txt");
  } else {
    Serial.println("[SD ERROR] Gagal membuka /warehouse_log.txt");
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  digitalWrite(RELAY_PIN, HIGH); // Kipas mati saat awal menyala
  pinMode(RELAY_PIN, OUTPUT);

  dht.begin();

  Serial.println("\n=== SMART WAREHOUSE SYSTEM (FINAL) ===");

  // Inisialisasi SPI & Micro SD Card
  if (SD.begin(SD_CS_PIN)) {
    sdReady = true;
    Serial.println("[SD] Micro SD Card TERDETEKSI dan siap digunakan!");
  } else {
    sdReady = false;
    Serial.println("[SD WARN] Micro SD gagal terdeteksi! Cek kabel CS/SCK/MOSI/MISO & format FAT32.");
  }

  // Hubungkan ke WiFi & Blynk
  Serial.println("[NET] Menghubungkan ke WiFi & Blynk...");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

void loop() {
  Blynk.run();

  unsigned long now = millis();

  // 1. Update Sensor, Kontrol Kipas, & Kirim ke Blynk tiap 2 detik
  if (now - lastTelemetryMillis >= TELEMETRY_INTERVAL) {
    lastTelemetryMillis = now;

    readSensorsAndControl();

    if (dhtValid) {
      Blynk.virtualWrite(V0, currentTemp);
      Blynk.virtualWrite(V1, currentHum);
    }
    Blynk.virtualWrite(V2, currentGas);
    Blynk.virtualWrite(V3, fanStatus ? 1 : 0);

    Serial.printf("[BLYNK] Suhu: %.1f C | Lembap: %.1f %% | Gas: %d | Kipas: %s\n",
                  currentTemp, currentHum, currentGas, fanStatus ? "ON" : "OFF");
  }

  // 2. Catat Log JSON Offline ke Micro SD Card tiap 5 detik
  if (now - lastLogMillis >= LOG_INTERVAL) {
    lastLogMillis = now;
    logToSDCard();
  }
}
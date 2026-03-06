#include <EEPROM.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "GravityTDS.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h> // Pastikan library ini sudah terinstall

// --- KONFIGURASI SENSOR ---
#define TdsSensorPin 35
#define PhSensorPin 34
#define TurbiditySensorPin 32 // TAMBAHAN: Saya asumsikan Turbidity di Pin 32. Sesuaikan jika beda.

// --- KONFIGURASI WIFI ---
const char* ssid = "DISESUAIKAN";       // Ganti dengan Nama WiFi Anda
const char* password = "DISESUAIKAN"; // Ganti dengan Password WiFi Anda

// --- KONFIGURASI SERVER PYTHON ---
// Gunakan IP komputer Anda yang tadi terdeteksi
const char* serverUrl = "http://192.168.100.12:5001/sensor-data"; 

// --- EEPROM & LCD ---
#define EEPROM_SIZE 64
int eeAddress = 0;
LiquidCrystal_I2C lcd(0x27, 20, 4);

// --- SENSOR OBJECTS ---
GravityTDS gravityTds;
float calibrationValue = 1.42; 
float tdsValue = 0;
float phValue = 0;
float turbidityValue = 0; // Variabel untuk Turbidity
float voltage = 0;
float temperature = 25.0; // Suhu dummy

// --- OBJEK WIFI ---
HTTPClient http;
WiFiClient client;

void setup() {
  Serial.begin(115200);

  // 1. INISIALISASI WIFI
  WiFi.begin(ssid, password);
  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Terhubung!");
  Serial.print("IP Address ESP32: ");
  Serial.println(WiFi.localIP());

  // 2. INISIALISASI EEPROM & TDS
  if (!EEPROM.begin(EEPROM_SIZE)) {
    Serial.println("EEPROM init gagal");
    while (1);
  }
  EEPROM.get(eeAddress, calibrationValue);
  if (isnan(calibrationValue) || calibrationValue == 0) calibrationValue = 1.42;

  // 3. INISIALISASI LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("System Starting...");
  
  // 4. INISIALISASI TDS
  gravityTds.setPin(TdsSensorPin);
  gravityTds.setAref(3.3);
  gravityTds.setAdcRange(4096);
  gravityTds.begin();

  // 5. INISIALISASI PIN TURBIDITY (Opsional, tergantung sensor)
  pinMode(TurbiditySensorPin, INPUT);

  delay(2000);
  lcd.clear();
}

void loop() {
  // --- BACA SENSOR TDS ---
  gravityTds.setTemperature(temperature);
  gravityTds.update();
  tdsValue = gravityTds.getTdsValue() * calibrationValue;

  // --- BACA SENSOR pH ---
  int adcValue = analogRead(PhSensorPin);
  voltage = (adcValue / 4095.0) * 3.3;
  phValue = 7 + ((2.52 - voltage) / 0.18); 

  // --- BACA SENSOR TURBIDITY (SIMULASI/PENGUKURAN SEDERHANA) ---
  // Catatan: Rumus Turbidity perlu disesuaikan dengan datasheet sensor Anda
  int turbidityAdc = analogRead(TurbiditySensorPin);
  // Ini adalah rumus contoh umum untuk sensor turbidity analog:
  // turbidityValue = map(turbidityAdc, 0, 4095, 0, 100); // 0 - 100 NTU (Hanya contoh)
  // Untuk sementara saya pakai rumus sederhana agar program jalan:
  turbidityValue = (4095 - turbidityAdc) / 40.95; // Konversi kasar ke NTU

  // --- TAMPILKAN KE SERIAL MONITOR (DEBUGGING) ---
  Serial.print("pH: ");
  Serial.print(phValue, 2);
  Serial.print(" | TDS: ");
  Serial.print(tdsValue, 0);
  Serial.print(" | Turbidity: ");
  Serial.print(turbidityValue, 1);
  Serial.print(" ppm");

  // --- TAMPILKAN KE LCD LOCAL ---
  lcd.setCursor(0, 1);
  lcd.print("pH  : ");
  lcd.print(phValue, 2);
  lcd.print("   ");
  
  lcd.setCursor(0, 2);
  lcd.print("TDS : ");
  lcd.print(tdsValue, 0);
  lcd.print(" ppm ");

  lcd.setCursor(0, 3);
  lcd.print("Turb: ");
  lcd.print(turbidityValue, 1);
  lcd.print(" NTU ");

  // --- KIRIM DATA KE PYTHON (FLASK) ---
  if (WiFi.status() == WL_CONNECTED) {
    
    // 1. Buat Dokumen JSON
    StaticJsonDocument<200> doc;
    doc["ph"] = phValue;
    doc["tds"] = tdsValue;
    doc["turbidity"] = turbidityValue;

    // 2. Serialize (Ubah jadi String JSON)
    String jsonString;
    serializeJson(doc, jsonString);

    // 3. Kirim HTTP POST
    http.begin(client, serverUrl);
    http.addHeader("Content-Type", "application/json");

    int httpResponseCode = http.POST(jsonString);

    // 4. Cek Respon dari Server
    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.println(" | Server: " + response);
      
      // Opsional: Tampilkan status di LCD baris atas jika ingin
      // lcd.setCursor(0, 0);
      // lcd.print(response.substring(0, 19)); 
    } else {
      Serial.print("Error kirim: ");
      Serial.println(httpResponseCode);
      lcd.setCursor(0, 0);
      lcd.print("Gagal Kirim Data");
    }
    
    http.end();
  } else {
    Serial.println("WiFi Terputus!");
    lcd.setCursor(0, 0);
    lcd.print("WiFi Terputus!  ");
  }

  delay(2000); // Kirim data setiap 2 detik
}
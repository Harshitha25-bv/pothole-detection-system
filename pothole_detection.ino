#include <Wire.h>
#include <MPU6050.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <WiFi.h>
#include "ThingSpeak.h"

// ================= SENSOR SETUP =================
MPU6050 mpu;
TinyGPSPlus gps;
HardwareSerial GPS(2);  // RX=16, TX=17

// ================= WiFi CONFIG =================
// NOTE: Replace with your own credentials
const char* ssid     = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// ================= ThingSpeak CONFIG =================
// NOTE: Replace with your own API details
WiFiClient client;
unsigned long channelNumber = 000000;
const char* writeAPIKey = "YOUR_API_KEY";

// ================= THRESHOLDS =================
const int16_t THRESH_X = 8000;
const int16_t THRESH_Y = 2000;
const int16_t THRESH_Z = 3000;

// ================= TIMING =================
unsigned long lastUpdate = 0;
const unsigned long updateInterval = 20000;  // 20 seconds

// ================= GPS DATA =================
double latitude = 0.0;
double longitude = 0.0;

// ================= WIFI CONNECT =================
void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Connecting to WiFi...");
  WiFi.begin(ssid, password);

  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500);
    Serial.print(".");
    retry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
  } else {
    Serial.println("\nWiFi Connection Failed!");
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);

  // Initialize I2C (MPU6050)
  Wire.begin(21, 22);

  // Initialize GPS
  GPS.begin(9600, SERIAL_8N1, 16, 17);

  // Initialize MPU6050
  mpu.initialize();
  if (mpu.testConnection()) {
    Serial.println("MPU6050 Connected");
  } else {
    Serial.println("MPU6050 Connection Failed");
  }

  connectWiFi();
  ThingSpeak.begin(client);

  Serial.println("System Initialized - Waiting for GPS...");
}

// ================= MAIN LOOP =================
void loop() {
  connectWiFi();  // Maintain WiFi

  // -------- GPS UPDATE --------
  while (GPS.available()) {
    gps.encode(GPS.read());
  }

  if (gps.location.isUpdated()) {
    latitude = gps.location.lat();
    longitude = gps.location.lng();
  }

  // -------- MPU6050 READ --------
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);

  // -------- THRESHOLD CHECK --------
  bool thresholdCrossed =
    abs(ax) > THRESH_X ||
    abs(ay) > THRESH_Y ||
    abs(az) > THRESH_Z;

  // -------- SEND DATA --------
  if (thresholdCrossed && millis() - lastUpdate >= updateInterval) {

    ThingSpeak.setField(1, ax);
    ThingSpeak.setField(2, ay);
    ThingSpeak.setField(3, az);
    ThingSpeak.setField(4, (float)latitude);
    ThingSpeak.setField(5, (float)longitude);

    int response = ThingSpeak.writeFields(channelNumber, writeAPIKey);

    if (response == 200) {
      Serial.println("Data sent successfully");
    } else {
      Serial.print("Error code: ");
      Serial.println(response);
    }

    lastUpdate = millis();
  }

  delay(500);
}

#include <ESP8266WiFi.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include <time.h>

// WiFi
#define WIFI_SSID "Shan"
#define WIFI_PASSWORD "12345678"

// Firebase
#define API_KEY "AIzaSyCGrQqtf-UpPP1FLEuA370DwCjm9EWoQ9o"
#define DATABASE_URL "https://smart-thermo-5edb2-default-rtdb.firebaseio.com/"
#define USER_EMAIL "smartthermowing.149@gmail.com"
#define USER_PASSWORD "Thermowing.lil@149"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

const int analogPin = A0;
const int tmp36PowerPin = D1;
const int micPowerPin = D2;
const int vibrationPin = D5;

void setup() {

  Serial.begin(115200);

  pinMode(vibrationPin, INPUT);
  pinMode(tmp36PowerPin, OUTPUT);
  pinMode(micPowerPin, OUTPUT);

  digitalWrite(tmp36PowerPin, LOW);
  digitalWrite(micPowerPin, LOW);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  // NTP time
  configTime(19800, 0, "pool.ntp.org", "time.nist.gov");
}

void loop() {

  if (Firebase.ready()) {

    sendSensorData();
    delay(2000);

  }
}

void sendSensorData() {

  digitalWrite(tmp36PowerPin, HIGH);
  delay(50);
  int tmpADC = analogRead(A0);
  digitalWrite(tmp36PowerPin, LOW);

  float voltage = tmpADC * (3.3 / 1023.0);
  float temperatureC = (voltage - 0.5) * 100.0 + 77;

  int vibrationState = digitalRead(vibrationPin);

  digitalWrite(micPowerPin, HIGH);
  delay(50);
  int micADC = analogRead(A0);
  digitalWrite(micPowerPin, LOW);

  // TIME
  time_t now = time(nullptr);
  struct tm *timeinfo = localtime(&now);

  char timeString[10];

  sprintf(timeString,"%02d:%02d:%02d",
          timeinfo->tm_hour,
          timeinfo->tm_min,
          timeinfo->tm_sec);

  Serial.println("----Sensor Data----");
  Serial.println(temperatureC);
  Serial.println(micADC);
  Serial.println(vibrationState);
  Serial.println(timeString);

  // JSON
  FirebaseJson json;

  json.set("Temperature", temperatureC);
  json.set("Sound", micADC);
  json.set("Vibration", vibrationState);
  json.set("Time", timeString);

  // Live values
  Firebase.RTDB.setFloat(&fbdo,"/SensorsLive/Temperature",temperatureC);
  Firebase.RTDB.setInt(&fbdo,"/SensorsLive/Sound",micADC);
  Firebase.RTDB.setInt(&fbdo,"/SensorsLive/Vibration",vibrationState);
  Firebase.RTDB.setString(&fbdo,"/SensorsLive/Time",timeString);

  // History log
  Firebase.RTDB.pushJSON(&fbdo,"/SensorsHistory",&json);

}
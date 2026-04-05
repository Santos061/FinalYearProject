#include <WiFi.h>
#include <TinyGPS++.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// WIFI
#define WIFI_SSID "IPV4"
#define WIFI_PASSWORD "sikharice@15"

// FIREBASE
#define API_KEY "AIzaSyB84TnPT7b0uF0rlgrtFmVzJGtoiTqKErY"
#define DATABASE_URL "https://gps-track-1c803-default-rtdb.asia-southeast1.firebasedatabase.app"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

TinyGPSPlus gps;
HardwareSerial gpsSerial(2);

unsigned long lastSend = 0;

void setup() {

  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }

  Serial.println("\nWiFi Connected");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.token_status_callback = tokenStatusCallback;

  // Anonymous sign-up (no email/password needed for testing)
  Serial.print("Signing up anonymously... ");
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("OK");
  } else {
    Serial.print("FAILED: ");
    Serial.println(config.signer.signupError.message().c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("Waiting for Firebase to be ready...");
  unsigned long timeout = millis();
  while (!Firebase.ready()) {
    Serial.print(".");
    delay(300);
    if (millis() - timeout > 15000) {
      Serial.println("\nFirebase timeout! Check credentials/network.");
      break;
    }
  }
  if (Firebase.ready()) Serial.println("\nFirebase Ready!");
}

void loop() {

  while (gpsSerial.available())
    gps.encode(gpsSerial.read());

  if (millis() - lastSend > 3000) {

    if (!Firebase.ready()) {
      Serial.println("Firebase not ready, skipping...");
      lastSend = millis();
      return;
    }

    if (gps.location.isValid()) {
      // CONSTRUCT THE URL STRING (fixed: added /maps?q=)
      String googleMapUrl = "https://www.google.com/maps?q=" +
                             String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);

      // SEND TO FIREBASE (with error logging)
      if (Firebase.RTDB.setString(&fbdo, "/gps/map_link", googleMapUrl))
        Serial.println("map_link sent OK");
      else
        Serial.println("map_link FAILED: " + fbdo.errorReason());

      if (Firebase.RTDB.setFloat(&fbdo, "/gps/lat", gps.location.lat()))
        Serial.println("lat sent OK");
      else
        Serial.println("lat FAILED: " + fbdo.errorReason());

      if (Firebase.RTDB.setFloat(&fbdo, "/gps/lon", gps.location.lng()))
        Serial.println("lon sent OK");
      else
        Serial.println("lon FAILED: " + fbdo.errorReason());

      if (Firebase.RTDB.setFloat(&fbdo, "/gps/alt", gps.altitude.meters()))
        Serial.println("alt sent OK");
      else
        Serial.println("alt FAILED: " + fbdo.errorReason());

      // Clickable Google Maps link in Serial Monitor
      Serial.print("Google Maps Link: ");
      Serial.println(googleMapUrl);
    }
    else {
      Serial.println("Waiting for GPS signal-if antenna fetch signal");
    }

    lastSend = millis();
  }
}
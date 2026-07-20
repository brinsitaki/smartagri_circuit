#include <WiFi.h>
#include <HTTPClient.h>
#include "base64.h"
#include "time.h"

#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include <Arduino.h>
#include "DHT.h"
//#include <ESP_Mail_Client.h>

// =====================
// WiFi Credentials
// =====================
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"

// =====================
// Firebase Configuration
// =====================
#define API_KEY "YOUR_FIREBASE_API_KEY"
#define FIREBASE_PROJECT_ID "YOUR_FIREBASE_PROJECT_ID"
#define USER_EMAIL "YOUR_FIREBASE_EMAIL"
#define USER_PASSWORD "YOUR_FIREBASE_PASSWORD"

/*
// =====================
// Gmail SMTP
// =====================
#define AUTHOR_EMAIL "YOUR_GMAIL_ADDRESS"
#define AUTHOR_PASSWORD "YOUR_GMAIL_APP_PASSWORD"
#define RECIPIENT_EMAIL "RECIPIENT_EMAIL"
*/

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// NTP time settings
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 3600;
const int daylightOffset_sec = 0;

// DHT11 configuration
#define DHTPIN 15
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Broche ADC
const int pinHum = 34;
// Valeurs de calibration (A AJUSTER)
int valeurSec = 1500;      // À mesurer quand le capteur est à l'air
int valeurMouille = 2800;  // À mesurer dans un sol bien mouillé

// Generate timestamp for Firestore document ID
String getFormattedTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to obtain time");
    return "000000000000";
  }
  char timeString[13];
  strftime(timeString, sizeof(timeString), "%Y%m%d%H%M", &timeinfo);
  return timeString;
}

// Firestore update function (compatible with older library)
void updateFirebaseData(float humidity, float temperature , float soilHumidity) {
  String documentPath = "data/" + getFormattedTime();

  String jsonContent =
    "{\"fields\": {"
    "\"humidity\": {\"doubleValue\": " + String(humidity, 2) + "},"
    "\"temperature\": {\"doubleValue\": " + String(temperature, 2) + "},"
    "\"soilHumidity\": {\"doubleValue\": " + String(soilHumidity, 2) + "}"
    "}}";

  Serial.print("Writing to Firestore... ");

  
  if (Firebase.Firestore.patchDocument(&fbdo, FIREBASE_PROJECT_ID, "", documentPath.c_str(),
                                       jsonContent.c_str(), "humidity,temperature,soilHumidity")) {
    Serial.printf("Success!\n%s\n\n", fbdo.payload().c_str());
  } else {
    Serial.println(fbdo.errorReason());
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  WiFi.begin(WIFI_SSID,  WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi ...");
  }
  Serial.println("Connected to WiFi");

  Serial.printf("Firebase Client v%s\n\n", FIREBASE_CLIENT_VERSION);

  // Firebase API key
  config.api_key = API_KEY;

  // Firebase Auth credentials
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  // Token callback
  config.token_status_callback = tokenStatusCallback;

  // Start Firebase (old library compatible)
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  // Start NTP time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);








  /*
  // Configurer SMTP
  ESP_Mail_Session session;
  session.server.host_name = SMTP_HOST;
  session.server.port = SMTP_PORT;
  session.login.email = AUTHOR_EMAIL;
  session.login.password = AUTHOR_PASSWORD;
  session.login.user_domain = "";

  smtp.debug(1); // Active le debug
  smtp.connect(&session);

  // Envoyer un email de test
  sendTestEmail();
  */
}

void loop() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT11!");
    return;
  }

  Serial.printf("Humidity: %.2f %% | Temperature: %.2f °C\n", h, t);

  // Lecture de l'ADC du ESP32 (0–4095)
  int valeurBrute = analogRead(pinHum);

  // Conversion en pourcentage
  int humidite = map(valeurBrute, valeurSec, valeurMouille, 0, 100);
  humidite = constrain(humidite, 0, 100);

  // Affichage
  Serial.print("Brut : ");
  Serial.print(valeurBrute);
  Serial.print("  |  Humidité : ");
  Serial.print(humidite);
  Serial.println("%");

  updateFirebaseData(h, t ,humidite);

  delay(60000);
}


/*
void sendTestEmail() {
  SMTP_Message message;
  message.sender.name = "ESP32 Test 2";
  message.sender.email = AUTHOR_EMAIL;
  message.subject = "Test 2 Email ESP32";
   message.addRecipient("Brinsi", RECIPIENT_EMAIL);
  message.text.content = "Hello! This is a test email from ESP32 via SMTP.";

  if (!MailClient.sendMail(&smtp, &message)) {
    Serial.println("Erreur lors de l'envoi: " + smtp.errorReason());
  } else {
    Serial.println("Email envoyé avec succès!");
  }
}
*/

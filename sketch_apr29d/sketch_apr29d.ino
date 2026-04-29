#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <FirebaseESP8266.h>
#include <DHT.h>

// 🔐 WiFi
#define WIFI_SSID     "CHETHAS"
#define WIFI_PASSWORD "chethas1234"

// 🔥 Firebase
#define FIREBASE_HOST "industry-eb3a1-default-rtdb.firebaseio.com"
#define FIREBASE_AUTH "your_database_secret_here"  // ⚠️ Replace with DB Secret (NOT firebaseapp.com)

// 🌡️ DHT Sensors
#define DHTTYPE DHT11
#define DHTPIN1 D4
#define DHTPIN2 D5

DHT dht1(DHTPIN1, DHTTYPE);
DHT dht2(DHTPIN2, DHTTYPE);

// 🔔 Buzzer
#define BUZZER D6

// 🔥 Firebase Objects (NEW API)
FirebaseData   firebaseData;
FirebaseConfig config;
FirebaseAuth   auth;

// ⏱️ Buzzer timing
unsigned long previousMillis = 0;
bool buzzerState = false;

const long ON_TIME  = 5000;   // 5 sec ON
const long OFF_TIME = 10000;  // 10 sec OFF

// ─────────────────────────────────────────────
// 🔔 Buzzer Control Function
// ─────────────────────────────────────────────
void handleBuzzer(float avgTemp) {
  unsigned long currentMillis = millis();

  if (avgTemp > 35) {
    if (buzzerState == true && currentMillis - previousMillis >= ON_TIME) {
      buzzerState = false;
      previousMillis = currentMillis;
      digitalWrite(BUZZER, LOW);
    } 
    else if (buzzerState == false && currentMillis - previousMillis >= OFF_TIME) {
      buzzerState = true;
      previousMillis = currentMillis;
      digitalWrite(BUZZER, HIGH);
    }
  } else {
    // Temperature normal — buzzer off
    digitalWrite(BUZZER, LOW);
    buzzerState = false;
    previousMillis = currentMillis;
  }
}

// ─────────────────────────────────────────────
// ⚙️ Setup
// ─────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  delay(200);

  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  dht1.begin();
  dht2.begin();

  // 📶 WiFi Connect
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // 🔥 Firebase Connect — NEW API ✅
  config.host                       = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  firebaseData.setResponseSize(4096);

  Serial.println("Firebase Initialized!");
}

// ─────────────────────────────────────────────
// 🔁 Loop
// ─────────────────────────────────────────────
void loop() {

  float t1 = dht1.readTemperature();
  float h1 = dht1.readHumidity();
  float t2 = dht2.readTemperature();

  // 🛡️ Sensor validation
  if (isnan(t1) || isnan(t2) || isnan(h1)) {
    Serial.println("⚠️ Sensor Error! Check DHT wiring.");
    delay(2000);
    return;
  }

  float avgTemp = (t1 + t2) / 2.0;

  // 🔔 Handle buzzer logic
  handleBuzzer(avgTemp);

  // 📊 Print to Serial Monitor
  Serial.println("------ DATA ------");
  Serial.print("Temp1:    "); Serial.print(t1);   Serial.println(" °C");
  Serial.print("Temp2:    "); Serial.print(t2);   Serial.println(" °C");
  Serial.print("AvgTemp:  "); Serial.print(avgTemp); Serial.println(" °C");
  Serial.print("Humidity: "); Serial.print(h1);   Serial.println(" %");
  Serial.print("Buzzer:   "); Serial.println(buzzerState ? "ON" : "OFF");
  Serial.println("------------------");

  // 📡 Send to Firebase
  if (!Firebase.setFloat(firebaseData, "/Sensor/Temp1", t1))
    Serial.println("Temp1 Error: " + firebaseData.errorReason());

  if (!Firebase.setFloat(firebaseData, "/Sensor/Temp2", t2))
    Serial.println("Temp2 Error: " + firebaseData.errorReason());

  if (!Firebase.setFloat(firebaseData, "/Sensor/AvgTemp", avgTemp))
    Serial.println("AvgTemp Error: " + firebaseData.errorReason());

  if (!Firebase.setFloat(firebaseData, "/Sensor/Humidity", h1))
    Serial.println("Humidity Error: " + firebaseData.errorReason());

  if (!Firebase.setBool(firebaseData, "/Sensor/Buzzer", buzzerState))
    Serial.println("Buzzer Error: " + firebaseData.errorReason());

  delay(3000);
}
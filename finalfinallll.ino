#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

// -------- WIFI CREDENTIALS --------
const char* ssid = "Galaxy A51344E"; 
const char* password = "devanandhu";

// -------- THINGSPEAK --------
String apiKey = "AD66DFNBZO5DKMJP";
const char* server = "http://api.thingspeak.com/update";
unsigned long channelID = 3262011;

// -------- PIN DEFINITIONS --------
#define DHTPIN 4
#define DHTTYPE DHT11

#define GAS_PIN 35
#define VIB_PIN 34
#define FLAME_PIN 26
#define BUZZER_PIN 27

#define RED_LED 14
#define GREEN_LED 13

#define RELAY_PIN 23

DHT dht(DHTPIN, DHTTYPE);

// -------- THRESHOLD --------
float tempThreshold = 35.0;

// -------- BUZZER FUNCTION --------
void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(200);
    digitalWrite(BUZZER_PIN, LOW);
    delay(200);
  }
}

void setup() {
  Serial.begin(9600);
  dht.begin();

  pinMode(FLAME_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Fan OFF initially

  // -------- WIFI CONNECT --------
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");
}

void loop() {

  // -------- SENSOR READ --------
  float temperature = dht.readTemperature();
  float humidity    = dht.readHumidity();
  int gasValue = analogRead(GAS_PIN);

  int vibrationCount = 0;
  unsigned long startTime = millis();

  while (millis() - startTime < 1000) {
    if (analogRead(VIB_PIN) > 1000) {
      vibrationCount++;
      delay(10);
    }
  }

  int flameValue = digitalRead(FLAME_PIN);

  // -------- DISPLAY --------
  Serial.println("------------- SENSOR VALUES -------------");

  Serial.print("Temperature: "); Serial.print(temperature); Serial.println(" °C");
  Serial.print("Humidity   : "); Serial.print(humidity); Serial.println(" %");
  Serial.print("Gas Value  : "); Serial.println(gasValue);
  Serial.print("Vibration  : "); Serial.println(vibrationCount);
  Serial.print("Flame      : ");
  Serial.println(flameValue == 0 ? "DETECTED" : "NOT DETECTED");

  bool danger = false;

  // -------- CONDITIONS --------
  if (temperature > 35) {
    Serial.println("⚠️ High Temperature Detected!");
    beep(1);
    danger = true;
  }

  if (gasValue > 1000) {
    Serial.println("⚠️ High Gas Value Detected!");
    beep(2);
    danger = true;
  }

  if (vibrationCount > 25) {
    Serial.println("⚠️ High Vibration Detected!");
    beep(3);
    danger = true;
  }

  if (flameValue == 0) {
    Serial.println("🔥 Flame Detected!");
    beep(4);
    danger = true;
  }

  // -------- LED BLINK --------
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, LOW);

  if (danger) {
    Serial.println("🔴 DANGER");

    digitalWrite(RED_LED, HIGH);
    delay(300);
    digitalWrite(RED_LED, LOW);
    delay(300);

  } else {
    Serial.println("🟢 SAFE");

    digitalWrite(GREEN_LED, HIGH);
    delay(300);
    digitalWrite(GREEN_LED, LOW);
    delay(300);
  }

  // -------- FAN CONTROL --------
  if (temperature > tempThreshold || flameValue == 0 || gasValue > 1000) {
    Serial.println("🌀 FAN ON");
    digitalWrite(RELAY_PIN, HIGH);   // Relay ON (Active LOW)
  } else {
    Serial.println("🛑 FAN OFF");
    digitalWrite(RELAY_PIN, LOW);  // Relay OFF
  }


  

  // -------- SEND TO THINGSPEAK --------
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    String url = server;
    url += "?api_key=" + apiKey;
    url += "&field1=" + String(temperature);
    url += "&field2=" + String(humidity);
    url += "&field3=" + String(gasValue);
    url += "&field4=" + String(vibrationCount);
    url += "&field5=" + String(flameValue);

    http.begin(url);
    int httpResponseCode = http.GET();

    Serial.print("ThingSpeak Response: ");
    Serial.println(httpResponseCode);

    http.end();
  }

  Serial.println("----------------------------------\n");

  delay(15000); // ThingSpeak delay
}
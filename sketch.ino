
#define BLYNK_TEMPLATE_ID "TMPL2YO6TiTpv"
#define BLYNK_TEMPLATE_NAME "Smart Flood Detection"
#define BLYNK_AUTH_TOKEN "XljVd0ugMevkfaW4VjLpdIX3GDTIDglS"

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// WiFi
char ssid[] = "Wokwi-GUEST";
char pass[] = "";

// Sensor pins
#define TRIG_PIN 5
#define ECHO_PIN 18
#define RAIN_PIN 34
#define ONE_WIRE_BUS 4

// Temperature sensor
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

BlynkTimer timer;

// Read water distance
float readWaterDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return 400.0;
  }

  float distance = duration * 0.0343 / 2.0;

  return constrain(distance, 0.0, 400.0);
}

// Read rain intensity
int readRainIntensity() {
  int sensorValue = analogRead(RAIN_PIN);

  int rainIntensity = map(sensorValue, 0, 4095, 0, 100);

  return constrain(rainIntensity, 0, 100);
}

// Read temperature
float readTemperature() {
  sensors.requestTemperatures();
  return sensors.getTempCByIndex(0);
}

// Determine flood status
String detectFlood(float distance, int rain) {

  if (distance <= 30) {
    return "DANGER";
  }
  else if (distance <= 100 || rain >= 40) {
    return "WARNING";
  }
  else {
    return "NORMAL";
  }
}

// Send sensor data and flood status
void sendSensorData() {

  float distance = readWaterDistance();
  int rain = readRainIntensity();
  float temperature = readTemperature();

  String status = detectFlood(distance, rain);

  Serial.println("----- Sensor Readings -----");

  Serial.print("Water Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  Serial.print("Rain Intensity: ");
  Serial.print(rain);
  Serial.println(" %");

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");

  Serial.print("Flood Status: ");
  Serial.println(status);

  if (Blynk.connected()) {

    Blynk.virtualWrite(V0, distance);
    Blynk.virtualWrite(V1, rain);

    if (temperature != DEVICE_DISCONNECTED_C) {
      Blynk.virtualWrite(V2, temperature);
    }

    Blynk.virtualWrite(V3, status);
    static String previousStatus = "";

   if (status == "DANGER" && previousStatus != "DANGER") {
    Blynk.logEvent("flood_alert", "Flood danger detected!");
}

previousStatus = status;

    Serial.println("Data sent to Blynk!");
  }

  Serial.println("---------------------------");
}

void setup() {

  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RAIN_PIN, INPUT);

  sensors.begin();

  // Connect to WiFi
  WiFi.begin(ssid, pass);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");

  // Connect to Blynk
  Blynk.config(BLYNK_AUTH_TOKEN);

  if (Blynk.connect()) {
    Serial.println("Blynk Connected!");
  }

  timer.setInterval(2000L, sendSensorData);
}

void loop() {

  if (!Blynk.connected()) {
    Blynk.connect(1000);
  }

  Blynk.run();
  timer.run();
}

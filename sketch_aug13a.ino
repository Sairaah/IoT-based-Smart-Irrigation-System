#define BLYNK_VERSION 103020
#define BLYNK_TEMPLATE_ID "TMPL6eOQRh5Jf"
#define BLYNK_TEMPLATE_NAME "automated farming"
#define BLYNK_AUTH_TOKEN "ictUkJ1UBEP-X5PJ_9iLV3Nsqr0I4tjM"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// WiFi & Blynk Credentials
char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "Dibika";
char pass[] = "tiee3178";

// LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Sensor Pins
#define TRIG_PIN 5
#define ECHO_PIN 18
#define SOIL_PIN 32
#define DHTPIN 4
#define DHTTYPE DHT11
#define BUZZER_PIN 19
#define RELAY1_PIN 23  // Relay for water pump

#define RELAY_ACTIVE_LOW true  // change false if your relay is Active HIGH

// Thresholds
#define MOISTURE_THRESHOLD 2000
#define TEMP_THRESHOLD 15
#define HUMIDITY_THRESHOLD 30
#define DISTANCE_THRESHOLD 7  // distance in cm for tank LOW

// Alert cooldown (ms)
#define ALERT_INTERVAL 60000  // 1 minute

// Blynk Virtual Pins
#define VPIN_SOIL V1
#define VPIN_TEMP V2
#define VPIN_HUMIDITY V3
#define VPIN_DISTANCE V4
#define VPIN_TANK_STATUS V5
#define VPIN_PUMP_STATUS V6
#define VPIN_PUMP_CONTROL V7  // button widget in Blynk

DHT dht(DHTPIN, DHTTYPE);

// Variables
long duration;
int distance;
unsigned long previousMillis = 0;
const long interval = 2000;
unsigned long lastBeepTime = 0;

// Alert timers
unsigned long lastSoilAlert = 0;
unsigned long lastTempAlert = 0;
unsigned long lastHumidityAlert = 0;

bool manualPumpState = false;  

// Compatibility layer for events
void sendEvent(const char* eventName, const char* msg) {
  #if defined(BLYNK_NEW_LIBRARY)
      Blynk.logEvent(eventName, msg);
  #else
      Blynk.notify(msg);
  #endif
}

// --- Blynk Manual Pump Control ---
BLYNK_WRITE(VPIN_PUMP_CONTROL) {
  manualPumpState = param.asInt();
  Serial.print("Blynk Switch: ");
  Serial.println(manualPumpState ? "ON" : "OFF");
}

// --- Setup ---
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RELAY1_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(RELAY1_PIN, RELAY_ACTIVE_LOW ? HIGH : LOW); // pump OFF initially

  dht.begin();
  lcd.init();
  lcd.backlight();

  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.println("Connecting to WiFi...");
  }
  Serial.println("WiFi Connected");
  Blynk.begin(auth, ssid, pass);
}

// --- Main Loop ---
void loop() {
  Blynk.run();

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    // --- Ultrasonic Sensor ---
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout
    if(duration == 0) distance = -1; // no echo
    else distance = duration * 0.034 / 2;
    Serial.print("Distance: "); Serial.println(distance);

    // --- Soil Moisture ---
    int rawMoisture = analogRead(SOIL_PIN);
    int moisturePercent = map(rawMoisture, 5000, 0, 0, 100);
    moisturePercent = constrain(moisturePercent, 0, 100);
    Serial.print("Soil Moisture Raw: "); Serial.print(rawMoisture);
    Serial.print("  Percent: "); Serial.println(moisturePercent);

    // --- DHT Sensor ---
    float temp = dht.readTemperature();
    float humidity = dht.readHumidity();
    if (isnan(temp) || isnan(humidity)) Serial.println("DHT11 Error - Check wiring!");
    else {
      Serial.print("Temp: "); Serial.print(temp);
      Serial.print(" °C  Humidity: "); Serial.println(humidity);
    }

    // --- LCD Display ---
    lcd.setCursor(0, 0);
    lcd.print("M:"); lcd.print(moisturePercent);
    lcd.print("% T:"); lcd.print(temp);

    lcd.setCursor(0, 1);
    lcd.print("H:"); lcd.print(humidity);
    lcd.print("% D:"); lcd.print(distance); lcd.print("cm ");

    // --- Tank Status ---
    String tankStatus = (distance > DISTANCE_THRESHOLD || distance == -1) ? "LOW" : "OK";

    // --- Send data to Blynk ---
    Blynk.virtualWrite(VPIN_SOIL, moisturePercent);
    Blynk.virtualWrite(VPIN_TEMP, temp);
    Blynk.virtualWrite(VPIN_HUMIDITY, humidity);
    Blynk.virtualWrite(VPIN_DISTANCE, distance);
    Blynk.virtualWrite(VPIN_TANK_STATUS, tankStatus);

    // --- Alerts with cooldown ---
    if(rawMoisture < MOISTURE_THRESHOLD && millis() - lastSoilAlert >= ALERT_INTERVAL) {
      sendEvent("low_moisture_alert", "Soil is too dry!");
      lastSoilAlert = millis();
    }

    if(temp < TEMP_THRESHOLD && millis() - lastTempAlert >= ALERT_INTERVAL) {
      sendEvent("low_temp_alert", "Temperature too low!");
      lastTempAlert = millis();
    }

    if(humidity < HUMIDITY_THRESHOLD && millis() - lastHumidityAlert >= ALERT_INTERVAL) {
      sendEvent("low_humidity_alert", "Humidity too low!");
      lastHumidityAlert = millis();
    }

       // --- Buzzer Control ---
if (distance >= 7) {
  digitalWrite(BUZZER_PIN, HIGH);   // buzzer ON
} else {
  digitalWrite(BUZZER_PIN, LOW);    // buzzer OFF
}


    // --- Pump Control ---
    bool pumpState = manualPumpState; // manual priority

    if (!manualPumpState && rawMoisture < MOISTURE_THRESHOLD && distance <= DISTANCE_THRESHOLD) {
      pumpState = true;
      Serial.println("Pump ON automatically due to low soil moisture");
    }

    // Apply pump state to relay
    if(RELAY_ACTIVE_LOW) digitalWrite(RELAY1_PIN, pumpState ? LOW : HIGH);
    else digitalWrite(RELAY1_PIN, pumpState ? HIGH : LOW);

    // Update Blynk switch & pump status
    Blynk.virtualWrite(VPIN_PUMP_STATUS, pumpState ? "Pump ON" : "Pump OFF");
    Blynk.virtualWrite(VPIN_PUMP_CONTROL, pumpState ? 1 : 0);
  }
}

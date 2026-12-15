#include <WiFiNINA.h>
#include "arduino_secrets.h"
#include <Wire.h>
#include <Adafruit_SCD30.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <Adafruit_NeoPixel.h>

Adafruit_NeoPixel strip(8, 5, NEO_GRB + NEO_KHZ800);

Adafruit_SCD30 scd30;
DHT dht(2, DHT22);
Adafruit_SSD1306 screen(128, 64, &Wire, -1, 100000, 100000);
bool screenReady = false;
bool sensorReady = false;
float co2 = NAN;
int pm25 = -1;
unsigned long lastPM = 0;
unsigned long lastRefresh = 0;
const int encoderA = 3;
const int encoderB = 4;
const bool reverseKnob = false;
volatile bool sleepMode = false;
bool displayedSleepMode = false;
void onKnobChange() {
  static unsigned long lastEdge = 0;
  unsigned long now = micros();
  if (now - lastEdge < 3000) return;
  lastEdge = now;
  // Read channel A on the falling edge of B to determine the rotation direction.
  sleepMode = (digitalRead(encoderA) == HIGH) != reverseKnob;
}
const int studyOpenPPM = 900;
const int sleepOpenPPM = 1000;
const int coldWeatherOpenPPM = 2000;
const float outdoorPMLimit = 15;
float outdoorPM = NAN;
float outdoorTemp = NAN;
float outdoorRH = NAN;
float temperature = NAN;
float humidity = NAN;
unsigned long lastCO2 = 0;

void printValue(float value, int decimals) {
  if (isnan(value)) screen.print("--");
  else screen.print(value, decimals);
}

float vaporPressure(float t, float rh) {
  return 6.112f * expf(17.62f * t / (243.12f + t)) * rh / 100.f;
}

void drawAdvice(bool sleep, bool validCO2) {
  bool highCO2 = validCO2 && co2 >= (sleep ? sleepOpenPPM : studyOpenPPM);
  bool warm = temperature > (sleep ? 25.f : 24.f);
  bool damp = humidity >= 65.f;
  bool dirtyOutside = outdoorPM > outdoorPMLimit && (pm25 < 0 || outdoorPM > pm25);
  bool helpsCooling = warm && outdoorTemp <= temperature - 2.f;
  // Compare vapour pressure because indoor and outdoor temperatures may differ.
  bool helpsDrying = damp && vaporPressure(temperature, humidity) -
    vaporPressure(outdoorTemp, outdoorRH) >= 2.f;
  bool cleaner = pm25 > outdoorPMLimit && outdoorPM <= outdoorPMLimit;
  bool coolRoom = temperature < (sleep ? 16.f : 20.f);
  bool helpsWarming = coolRoom && outdoorTemp >= temperature + 2.f;
  bool coldOutside = outdoorTemp < 10.f && outdoorTemp < temperature;
  // Very high CO2 can override the cold weather restriction for brief ventilation.
  bool coldBlocksOpening = coldOutside && !(validCO2 && co2 >= coldWeatherOpenPPM);
  bool hotOutside = warm && outdoorTemp >= temperature + 2.f;
  // Open only if the required readings are valid, no condition blocks it and ventilation helps.
  bool open = validCO2 && !isnan(outdoorPM) && !isnan(outdoorTemp) &&
    !isnan(temperature) && !dirtyOutside && !coldBlocksOpening && !hotOutside &&
    (highCO2 || helpsWarming || helpsCooling || cleaner || helpsDrying);

  strip.fill(open ? strip.Color(0, 24, 0) : strip.Color(24, 0, 0));
  strip.show();
  if (!screenReady) return;
  const char* prefix = open ? "TIP: OPEN " : "TIP: CLOSE ";
  const char* reasons[2];
  int count = 0;
  auto add = [&](bool applies, const char* label) {
    if (applies && count < 2) reasons[count++] = label;
  };

  if (open && coldOutside) {
    add(true, "BRIEFLY CO2+");
  } else if (open) {
    add(highCO2, "CO2+");
    add(helpsWarming, "COLD");
    add(helpsCooling, "HOT");
    add(cleaner, "PM2.5+");
    add(helpsDrying, "DAMP");
  } else if (dirtyOutside || coldBlocksOpening || hotOutside) {
    add(dirtyOutside, "PM+");
    add(coldBlocksOpening, "COLD");
    add(hotOutside, "HOT");
  } else if (isnan(outdoorPM) || isnan(outdoorTemp)) {
    add(isnan(outdoorPM), "PM?");
    add(isnan(outdoorTemp), "T?");
  } else {
    add(!validCO2, "CO2?");
    add(isnan(temperature), "T?");
    add(validCO2 && !highCO2, "CO2 OK");
  }
  char line[40];
  snprintf(line, sizeof(line), "%s%s%s%s", prefix, reasons[0],
           count > 1 ? "/" : "", count > 1 ? reasons[1] : "");
  int normalWidth = 6 * strlen(line);
  int x = 0;
  for (const char* c = line; *c; ++c) {
    if (*c == ' ') {
      x += normalWidth <= 128 ? 6 : 3;
    } else {
      screen.drawChar(x, 48, *c, SSD1306_WHITE, SSD1306_WHITE, 1);
      x += normalWidth <= 128 ? 6 : 5;
    }
  }
}
void drawDashboard(bool sleep) {
  bool validCO2 = !isnan(co2) && co2 > 0 && millis() - lastCO2 < 30000;
  if (!screenReady) {
    drawAdvice(sleep, validCO2);
    return;
  }

  screen.clearDisplay();
  screen.setTextSize(1);
  screen.setCursor(0, 0);
  screen.print(sleep ? "MODE: SLEEP" : "MODE: STUDY");
  if (isnan(outdoorPM)) screen.print("  OUT N/A");
  screen.setCursor(0, 14);
  screen.print("CO2 ");
  printValue(validCO2 ? co2 : NAN, 0);
  screen.print("  PM2.5 ");
  if (pm25 >= 0) screen.print(pm25);
  else screen.print("--");
  screen.setCursor(0, 28);
  screen.print("T ");
  printValue(temperature, 1);
  screen.print(" C   RH ");
  printValue(humidity, 0);
  screen.print("%");

  screen.setTextSize(1);
  screen.setCursor(0, 48);
  drawAdvice(sleep, validCO2);
  screen.display();
}
void readPM() {
  while (Serial1.available() >= 32) {
    if (Serial1.read() != 0x42 || Serial1.peek() != 0x4D) continue;
    uint8_t frame[32] = {0x42};
    Serial1.readBytes((char *)frame + 1, 31);
    if (frame[2] != 0 || frame[3] != 28) continue;
    unsigned int sum = 0;
    for (int i = 0; i < 30; i++) sum += frame[i];
    if (sum != (frame[30] * 256u + frame[31])) continue;
    pm25 = frame[12] * 256 + frame[13];
    lastPM = millis();
  }
}

uint8_t findScreen() {
  for (uint8_t address = 0x3C; address <= 0x3D; ++address) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {
      return address;
    }
  }
  return 0;
}

void showMessage(const char *message) {
  if (!screenReady) return;
  screen.clearDisplay();
  screen.setTextColor(SSD1306_WHITE);
  screen.setTextSize(1);
  screen.setCursor(0, 0);
  screen.println(message);
  screen.display();
}

String fetchCurrent(const char* host, const char* path) {
  WiFiSSLClient client;
  Serial.println(host);
  if (!client.connect(host, 443)) {
    Serial.println("HTTPS connection failed");
    return "";
  }
  client.print("GET ");
  client.print(path);
  client.print(" HTTP/1.0\r\nHost: ");
  client.print(host);
  client.print("\r\nConnection: close\r\n\r\n");
  String response;
  unsigned long start = millis();
  while (millis() - start < 8000 && response.length() < 4096) {
    readPM();
    if (client.available()) response += (char)client.read();
    else if (!client.connected()) break;
  }
  client.stop();
  int endLine = response.indexOf("\r\n");
  if (endLine < 0) return "";
  String status = response.substring(0, endLine);
  Serial.println(status);
  if (status.indexOf(" 200 ") < 0) return "";
  int key = response.indexOf("\"current\"");
  if (key < 0) return "";
  int first = response.indexOf('{', key);
  int last = response.indexOf('}', first + 1);
  if (first < 0 || last < 0) return "";
  return response.substring(first, last + 1);
}

float currentNumber(const String& object, const char* name) {
  int key = object.indexOf(String("\"") + name + "\"");
  int colon = key < 0 ? -1 : object.indexOf(':', key);
  if (colon < 0) return NAN;
  const char* start = object.c_str() + colon + 1;
  char* end;
  float value = strtod(start, &end);
  return end != start && isfinite(value) ? value : NAN;
}
void updateOutdoor() {
  static bool attempted = false;
  static unsigned long lastAttempt = 0;
  static unsigned long interval = 0;
  static String air, weather;
  if (!attempted || millis() - lastAttempt >= interval) {
    attempted = true;
    if (WiFi.status() != WL_CONNECTED) WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
    if (WiFi.status() == WL_CONNECTED) {
      air = fetchCurrent("air-quality-api.open-meteo.com",
        "/v1/air-quality?latitude=51.52&longitude=-0.13&current=pm2_5");
      weather = fetchCurrent("api.open-meteo.com",
        "/v1/forecast?latitude=51.52&longitude=-0.13&current=temperature_2m,relative_humidity_2m");
    } else {
      Serial.println("WiFi connection failed");
      air = "";
      weather = "";
    }
    outdoorPM = currentNumber(air, "pm2_5");
    if (outdoorPM < 0) outdoorPM = NAN;
    outdoorTemp = currentNumber(weather, "temperature_2m");
    outdoorRH = currentNumber(weather, "relative_humidity_2m");
    if (outdoorRH < 0 || outdoorRH > 100) outdoorRH = NAN;
    lastAttempt = millis();
    // Poll every 10 minutes, or retry in 1 minute if either response is empty.
    interval = air.length() && weather.length() ? 600000UL : 60000UL;
  }
  Serial.print("Outdoor PM2.5: ");
  Serial.println(air.length() ? air.c_str() : "N/A");
  Serial.print("Outdoor weather: ");
  Serial.println(weather.length() ? weather.c_str() : "N/A");
}

void setup() {
  strip.begin();
  strip.clear();
  strip.show();
  Serial.begin(115200);
  Serial1.begin(9600);
  pinMode(encoderA, INPUT_PULLUP);
  pinMode(encoderB, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(encoderB), onKnobChange, FALLING);
  dht.begin();
  Wire.begin();
  Wire.setClock(100000);
  delay(300);
  uint8_t address = findScreen();
  if (address != 0) {
    screenReady = screen.begin(SSD1306_SWITCHCAPVCC, address, false, false);
  }
  sensorReady = scd30.begin();
  showMessage(sensorReady ? "Waiting for CO2..." : "SCD30 not found");
}

void loop() {
  readPM();
  bool sleep = sleepMode;
  if (sleep != displayedSleepMode) {
    displayedSleepMode = sleep;
    Serial.println(sleep ? "Mode: SLEEP" : "Mode: STUDY");
    drawDashboard(sleep);
  }
  unsigned long now = millis();
  if (now - lastRefresh < 2500) return;
  lastRefresh = now;
  readPM();
  now = millis();
  if (now - lastPM > 10000) pm25 = -1;
  Serial.print("PM2.5: ");
  if (pm25 < 0) Serial.println("no data");
  else {
    Serial.print(pm25);
    Serial.println(" ug/m3");
  }
  if (sensorReady && scd30.dataReady()) {
    co2 = scd30.read() ? scd30.CO2 : NAN;
    lastCO2 = millis();
  }
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();
  bool dhtOK = !isnan(temperature) && !isnan(humidity);

  if (!isnan(co2)) {
    Serial.print("CO2: ");
    Serial.print(co2, 0);
    Serial.println(" ppm");
  } else {
    Serial.println("CO2 unavailable");
  }
  if (dhtOK) {
    Serial.print("Temperature: ");
    Serial.print(temperature, 1);
    Serial.print(" C   Humidity: ");
    Serial.print(humidity, 1);
    Serial.println(" %");
  } else {
    Serial.println("DHT22 read failed");
  }
  if (!screenReady) {
    Serial.println("OLED unavailable at 0x3C/0x3D");
  }
  drawDashboard(sleepMode);
  updateOutdoor();
}
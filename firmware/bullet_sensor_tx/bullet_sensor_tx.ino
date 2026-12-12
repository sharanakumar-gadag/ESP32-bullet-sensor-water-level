/*
  Water Tank Level Monitoring - Bullet Sensor Version (TX)
  Board : ESP32 DevKit V1 (30-pin)
  Parts : 5 bullet sensors (4 level sensors + 1 ground sensor),
          4 x 100k SMD pull-down resistors, 1.3" SH1106 I2C OLED,
          LoRa Ra-02 (SX1278, 433 MHz), HW-688 buck converter (12V -> 5V)

  Why 4 resistors for 5 sensors?
    The 5th bullet sensor is connected to GND (reference/common probe),
    so it does not need a GPIO pin or a pull-down resistor.
    Only the 4 level sensors are read by the ESP32.

  Libraries (Arduino Library Manager):
    - LoRa              by Sandeep Mistry
    - Adafruit GFX Library
    - Adafruit SH110X

  ---------------- PIN CONNECTIONS ----------------
  Bullet sensors (signal -> ESP32, each with 100k pull-down to GND)
    Sensor 1 (lowest)  --> D25
    Sensor 2           --> D33
    Sensor 3           --> D34   (input only)
    Sensor 4 (highest) --> D32
    Sensor 5           --> GND   (ground sensor, not read by code)

  LoRa Ra-02      ESP32
    GND      -->  GND
    3V3      -->  3V3
    RST      -->  D14
    DIO0     -->  D26
    NSS      -->  D5
    MOSI     -->  D23
    MISO     -->  D19
    SCK      -->  D18

  OLED (SH1106, I2C)   ESP32
    VCC      -->  3V3
    GND      -->  GND
    SCL/SCK  -->  D22
    SDA      -->  D21

  Buck converter (HW-688)
    5V  --> ESP32 5V/VIN
    GND --> GND
  -------------------------------------------------
*/

#include <SPI.h>
#include <Wire.h>
#include <LoRa.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// ---------- LoRa ----------
#define LORA_SS    5
#define LORA_RST   14
#define LORA_DIO0  26
#define LORA_FREQ  433E6      // 433 MHz (SX1278)
#define LORA_SYNC  0xF3       // must match the receiver

// ---------- OLED ----------
#define OLED_ADDR  0x3C
#define SCREEN_W   128
#define SCREEN_H   64
Adafruit_SH1106G display(SCREEN_W, SCREEN_H, &Wire, -1);

// ---------- Sensors ----------
// Order = lowest level to highest level. Change the pins if your
// sensors are wired in a different order.
const uint8_t NUM_SENSORS = 4;
const uint8_t SENSOR_PINS[NUM_SENSORS] = {25, 33, 34, 32};

// Level of the pin when water touches the sensor.
// Change to LOW if your sensor behaves the opposite way.
#define SENSOR_ACTIVE_STATE HIGH

bool sensorState[NUM_SENSORS];
bool loraOk = false;
uint32_t packetCount = 0;

unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL_MS = 2000;

// Read each sensor 5 times and take the majority (removes ripple/noise)
bool readStable(uint8_t pin) {
  uint8_t hits = 0;
  for (uint8_t i = 0; i < 5; i++) {
    if (digitalRead(pin) == SENSOR_ACTIVE_STATE) hits++;
    delay(2);
  }
  return hits >= 3;
}

void readSensors() {
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    sensorState[i] = readStable(SENSOR_PINS[i]);
  }
}

uint8_t levelCount() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    if (sensorState[i]) n++;
  }
  return n;
}

uint8_t levelPercent() {
  return levelCount() * 100 / NUM_SENSORS;   // 0, 25, 50, 75, 100
}

void drawDisplay() {
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Water Tank Level");

  display.setTextSize(2);
  display.setCursor(0, 14);
  display.print(levelPercent());
  display.print("%");

  display.setTextSize(1);
  display.setCursor(80, 18);
  display.print(loraOk ? "LoRa:OK" : "LoRa:ERR");
  display.setCursor(80, 28);
  display.print("TX#");
  display.print(packetCount);

  // Sensor boxes: filled = water detected
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    int x = 4 + i * 30;
    if (sensorState[i]) display.fillRect(x, 38, 24, 12, SH110X_WHITE);
    else                display.drawRect(x, 38, 24, 12, SH110X_WHITE);
    display.setCursor(x + 9, 54);
    display.print(i + 1);
  }

  display.display();
}

void sendLoRa() {
  // Example payload: "WL,3,1110"  -> 3 sensors wet, S1..S4 states
  String payload = "WL,";
  payload += String(levelCount());
  payload += ",";
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    payload += sensorState[i] ? '1' : '0';
  }

  LoRa.beginPacket();
  LoRa.print(payload);
  LoRa.endPacket();

  packetCount++;
  Serial.print("Sent: ");
  Serial.println(payload);
}

void setup() {
  Serial.begin(115200);
  delay(500);

  // External 100k pull-downs are on the PCB; GPIO34 has no internal pull anyway
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    pinMode(SENSOR_PINS[i], INPUT);
  }

  // OLED (SDA = 21, SCL = 22)
  Wire.begin(21, 22);
  if (!display.begin(OLED_ADDR, true)) {
    Serial.println("OLED not found!");
  }
  display.clearDisplay();
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Starting...");
  display.display();

  // LoRa on default VSPI (SCK 18, MISO 19, MOSI 23)
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  loraOk = LoRa.begin(LORA_FREQ);
  if (loraOk) {
    LoRa.setSyncWord(LORA_SYNC);
    Serial.println("LoRa init OK");
  } else {
    Serial.println("LoRa init failed! Check wiring.");
  }

  readSensors();
  drawDisplay();
}

void loop() {
  readSensors();

  if (millis() - lastSend >= SEND_INTERVAL_MS) {
    lastSend = millis();
    if (loraOk) sendLoRa();
    drawDisplay();
  }
}

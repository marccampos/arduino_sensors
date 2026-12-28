
#include <Wire.h>
#include <DHT.h>
#include <BH1750.h>
#include <SoftwareSerial.h>

const byte SWITCH_PIN = A1;
const byte CLOCK_PIN = 10;
const byte RESET_PIN = 11;
const byte WE_PIN = 12;
const byte OE_PIN = 13;

const byte DATA_PINS[8] = {
  2, 3, 4, 5, 6, 7, 8, 9
};

DHT dht(A0, DHT11);
BH1750 lightMeter;
SoftwareSerial nextion(A2, A3);

struct Measurement {
  byte temperature;
  byte humidity;
  uint16_t lux;
};

Measurement sensorData = {0, 0, 0};
Measurement memoryData = {0, 0, 0};

bool validDHT = false;
bool validLight = false;
bool lightInitialized = false;

const unsigned long DHT_INTERVAL = 2500;
const unsigned long LIGHT_INTERVAL = 200;
const unsigned long WRITE_INTERVAL = 100;
const unsigned long READ_INTERVAL = 200;
const unsigned long DISPLAY_INTERVAL = 500;

unsigned long lastDHT = 0;
unsigned long lastLight = 0;
unsigned long lastMemory = 0;
unsigned long lastDisplay = 0;

void clockCounter() {
  digitalWrite(CLOCK_PIN, HIGH);
  delayMicroseconds(1);
  digitalWrite(CLOCK_PIN, LOW);
}

void resetCounter() {
  digitalWrite(RESET_PIN, LOW);
  clockCounter();
  digitalWrite(RESET_PIN, HIGH);
}

void dataBusInput() {
  for (byte i = 0; i < 8; i++) {
    pinMode(DATA_PINS[i], INPUT);
    digitalWrite(DATA_PINS[i], LOW);
  }
}

void dataBusOutput(byte value) {
  for (byte i = 0; i < 8; i++) {
    digitalWrite(DATA_PINS[i], bitRead(value, i));
    pinMode(DATA_PINS[i], OUTPUT);
  }
}

byte readDataBus() {
  byte value = 0;

  for (byte i = 0; i < 8; i++) {
    if (digitalRead(DATA_PINS[i])) {
      bitSet(value, i);
    }
  }

  return value;
}

void writeSRAM(byte value) {
  digitalWrite(OE_PIN, HIGH);
  digitalWrite(WE_PIN, HIGH);

  dataBusOutput(value);
  delayMicroseconds(1);

  digitalWrite(WE_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(WE_PIN, HIGH);

  dataBusInput();
  clockCounter();
}

byte readSRAM() {
  digitalWrite(WE_PIN, HIGH);
  dataBusInput();

  digitalWrite(OE_PIN, LOW);
  delayMicroseconds(2);

  byte value = readDataBus();

  digitalWrite(OE_PIN, HIGH);
  clockCounter();

  return value;
}


void writeRecord(const Measurement &data) {
  writeSRAM(data.temperature);
  writeSRAM(data.humidity);
  writeSRAM(lowByte(data.lux));
  writeSRAM(highByte(data.lux));
}

Measurement readRecord() {
  Measurement data;

  data.temperature = readSRAM();
  data.humidity = readSRAM();

  byte low = readSRAM();
  byte high = readSRAM();

  data.lux = word(high, low);

  return data;
}
 
 // SENSORES

void updateSensors(unsigned long now) {

  if (now - lastDHT >= DHT_INTERVAL) {
    lastDHT = now;

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (!isnan(t) && !isnan(h) &&
        t >= 0 && t <= 50 &&
        h >= 0 && h <= 100) {

      sensorData.temperature = (byte)(t + 0.5f);
      sensorData.humidity = (byte)(h + 0.5f);

      validDHT = true;
    }
  }

  if (lightInitialized &&
      now - lastLight >= LIGHT_INTERVAL) {

    lastLight = now;

    float lux = lightMeter.readLightLevel();

    if (!isnan(lux) && lux >= 0) {
      if (lux > 65535.0f) {
        lux = 65535.0f;
      }

      sensorData.lux = (uint16_t)(lux + 0.5f);
      validLight = true;
    }
  }
}

// PANTALLA NEXTION

void endCommand() {
  nextion.write(0xFF);
  nextion.write(0xFF);
  nextion.write(0xFF);
}

void setText(const char* name, uint16_t value) {
  nextion.print(name);
  nextion.print(F(".txt=\""));
  nextion.print(value);
  nextion.print('"');
  endCommand();
}

void addGraphPoint(byte id, byte value) {
  nextion.print(F("add "));
  nextion.print(id);
  nextion.print(F(",0,"));
  nextion.print(value);
  endCommand();
}

byte scaleGraph(uint16_t value, uint16_t maximum) {
  if (value >= maximum) return 59;

  return (uint32_t)value * 59UL / maximum;
}

void updateDisplay(const Measurement &data) {

  setText("t0", data.temperature);
  setText("t1", data.humidity);
  setText("t2", data.lux);

  addGraphPoint(4, scaleGraph(data.temperature, 50));
  addGraphPoint(5, scaleGraph(data.humidity, 100));
  addGraphPoint(6, scaleGraph(data.lux, 2000));
}



void setup() {

  // SRAM inactive
  digitalWrite(WE_PIN, HIGH);
  digitalWrite(OE_PIN, HIGH);
  pinMode(WE_PIN, OUTPUT);
  pinMode(OE_PIN, OUTPUT);

  dataBusInput();

  // Counters
  digitalWrite(CLOCK_PIN, LOW);
  digitalWrite(RESET_PIN, HIGH);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(RESET_PIN, OUTPUT);

  resetCounter();

  // Switch
  pinMode(SWITCH_PIN, INPUT_PULLUP);

  // Nextion
  nextion.begin(9600);

  // Sensores
  dht.begin();
  Wire.begin();

  lightInitialized =
    lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);

  unsigned long now = millis();

  lastDHT = now;
  lastLight = now;
  lastMemory = now;
  lastDisplay = now;
}


void loop() {

  unsigned long now = millis();

  if (digitalRead(SWITCH_PIN) == HIGH) {

    // Modo SENSOR
    updateSensors(now);

    if (validDHT && validLight) {

      if (now - lastMemory >= WRITE_INTERVAL) {
        lastMemory += WRITE_INTERVAL;
        writeRecord(sensorData);
      }

      if (now - lastDisplay >= DISPLAY_INTERVAL) {
        lastDisplay = now;
        updateDisplay(sensorData);
      }

    } else {
      lastMemory = now;
    }

  } else {

    // Modo Memoria 
    if (now - lastMemory >= READ_INTERVAL) {
      lastMemory += READ_INTERVAL;

      memoryData = readRecord();

  
      if (now - lastDisplay >= DISPLAY_INTERVAL) {
        lastDisplay = now;
        updateDisplay(memoryData);
      }
    }
  }
}


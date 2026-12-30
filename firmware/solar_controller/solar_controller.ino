/*
 * Solar MPPT Power & Telemetry Controller (Arduino Uno R3)
 *
 * Pinout (matches wiring.md):
 *   A4 / A5 -> Adafruit INA219 (#904) I2C (0x40)
 *   A0      -> 10k -> bq24074 (#4755) LIPO header pin (3.0V-4.2V battery voltage; 10k prevents phantom-powering)
 *   D2      -> bq24074 PGOOD (INPUT_PULLUP, LOW = solar/DC input present)
 *   D3      -> bq24074 CHG   (INPUT_PULLUP, LOW = battery charging)
 *   D4      -> 220R -> IRLZ44NPBF Gate (with 10k pull-down to GND)
 *   D6      -> 10k/20k voltage divider (5V -> 3.33V) -> Raspberry Pi GPIO 15 (RX)
 *
 * Dependencies (install via Arduino Library Manager):
 *   - Adafruit INA219
 */

#include <Wire.h>
#include <SoftwareSerial.h>
#include <Adafruit_INA219.h>

// --- Pin Definitions ---
constexpr uint8_t PIN_PGOOD       = 2;
constexpr uint8_t PIN_CHG         = 3;
constexpr uint8_t PIN_LOAD_MOSFET = 4;
constexpr uint8_t PIN_PI_RX_NC    = 5;  // Unused (TX-only to Pi)
constexpr uint8_t PIN_PI_TX       = 6;
constexpr uint8_t PIN_LIPO_ADC    = A0;

// --- Load-Shedding Hysteresis Thresholds (Volts) ---
constexpr float LIPO_RESTORE_V = 3.80f;  // LOAD_SHED -> LOAD_ON
constexpr float LIPO_SHED_V    = 3.50f;  // LOAD_ON   -> LOAD_SHED

// --- Timing & ADC Calibration ---
constexpr unsigned long SAMPLE_INTERVAL_MS = 2000UL;
constexpr float ADC_VREF = 5.00f;        // Measure Uno 5V pin with multimeter to fine-tune
constexpr uint8_t ADC_SAMPLES = 10;

Adafruit_INA219 ina219;
SoftwareSerial piSerial(PIN_PI_RX_NC, PIN_PI_TX);

bool ina219Ready = false;
bool loadEnabled = false;  // Always boot safely in LOAD_SHED (D4 = LOW)
unsigned long lastSampleMs = 0;

float readLipoVoltage() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < ADC_SAMPLES; i++) {
    sum += analogRead(PIN_LIPO_ADC);
    delay(2);
  }
  float avgCounts = static_cast<float>(sum) / ADC_SAMPLES;
  return avgCounts * (ADC_VREF / 1023.0f);
}

void updateLoadState(float lipoV) {
  if (!loadEnabled && lipoV >= LIPO_RESTORE_V) {
    loadEnabled = true;
    digitalWrite(PIN_LOAD_MOSFET, HIGH);
  } else if (loadEnabled && lipoV <= LIPO_SHED_V) {
    loadEnabled = false;
    digitalWrite(PIN_LOAD_MOSFET, LOW);
  }
}

void emitTelemetry(Stream &out, float busV, float currentMa, float powerMw,
                   float lipoV, bool solarGood, bool charging, bool loadOn) {
  out.print(F("{\"bus_v\":"));
  out.print(busV, 2);
  out.print(F(",\"current_ma\":"));
  out.print(currentMa, 1);
  out.print(F(",\"power_mw\":"));
  out.print(powerMw, 1);
  out.print(F(",\"lipo_v\":"));
  out.print(lipoV, 2);
  out.print(F(",\"solar_good\":"));
  out.print(solarGood ? F("true") : F("false"));
  out.print(F(",\"charging\":"));
  out.print(charging ? F("true") : F("false"));
  out.print(F(",\"load_on\":"));
  out.print(loadOn ? F("true") : F("false"));
  out.println(F("}"));
}

void setup() {
  // Force MOSFET OFF immediately on boot
  pinMode(PIN_LOAD_MOSFET, OUTPUT);
  digitalWrite(PIN_LOAD_MOSFET, LOW);

  // Open-drain active-LOW status pins from bq24074
  pinMode(PIN_PGOOD, INPUT_PULLUP);
  pinMode(PIN_CHG, INPUT_PULLUP);

  Serial.begin(115200);
  piSerial.begin(9600);

  ina219Ready = ina219.begin();
  if (!ina219Ready) {
    Serial.println(F("{\"error\":\"INA219 not found at 0x40 — check A4/A5/VCC/GND\"}"));
  }
}

void loop() {
  unsigned long now = millis();
  if (now - lastSampleMs < SAMPLE_INTERVAL_MS) {
    return;
  }
  lastSampleMs = now;

  float lipoV     = readLipoVoltage();
  bool solarGood  = (digitalRead(PIN_PGOOD) == LOW);
  bool charging   = (digitalRead(PIN_CHG) == LOW);

  updateLoadState(lipoV);

  float busV      = 0.0f;
  float currentMa = 0.0f;
  float powerMw   = 0.0f;

  if (ina219Ready) {
    busV      = ina219.getBusVoltage_V();
    currentMa = ina219.getCurrent_mA();
    powerMw   = ina219.getPower_mW();
  }

  emitTelemetry(Serial,   busV, currentMa, powerMw, lipoV, solarGood, charging, loadEnabled);
  emitTelemetry(piSerial, busV, currentMa, powerMw, lipoV, solarGood, charging, loadEnabled);
}

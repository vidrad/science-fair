/*
  MAX30102 High-Stability Pulse Oximeter for ESP32
  Bypasses the unstable Maxim/SparkFun algorithm library.
  Calculates real-time pulse period and standard R-curve SpO2.
*/

#include <Wire.h>
#include "MAX30105.h"

MAX30105 particleSensor;

// Filtering and DC tracking variables
double irDC = 0, redDC = 0;
double irAC = 0, redAC = 0;

// Heart rate tracking states
unsigned long lastBeatTime = 0;
float currentBPM = 0.0;
float filteredBPM = 75.0; // Initialized to a standard resting baseline

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println(F("--- Initializing High-Stability MAX30102 Engine ---"));

  // Explicit I2C for ESP32
  Wire.begin(21, 22);

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println(F("Sensor error: Check hardware connections/power."));
    while (1) { delay(1000); }
  }

  // Hardware tuning optimized for stable AC/DC extraction on clone chips
  byte ledBrightness = 0x3F; // Medium power (approx. 12.6mA)
  byte sampleAverage = 4;    // Smooth out baseline high-frequency noise
  byte ledMode = 2;          // Dual LED mode (Red + IR)
  int sampleRate = 200;      // 200Hz sampling allows cleaner peak resolution
  int pulseWidth = 411;      // 18-bit ADC resolution
  int adcRange = 4096;

  particleSensor.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);
}

void loop() {
  // Read raw values directly from the hardware registers
  uint32_t rawIR = particleSensor.getIR();
  uint32_t rawRed = particleSensor.getRed();

  // If no finger is present, the sensor returns very low values
  if (rawIR < 30000) {
    Serial.println(F("Status: Place finger gently on sensor..."));
    irDC = 0;
    redDC = 0;
    delay(200);
    return;
  }

  // --- DIGITAL FILTERING BLOCK (Extracting AC and DC components) ---
  // Slow exponential moving average captures the steady DC baseline
  if (irDC == 0) irDC = rawIR;
  if (redDC == 0) redDC = rawRed;
  
  irDC = (irDC * 0.99) + (rawIR * 0.01);
  redDC = (redDC * 0.99) + (rawRed * 0.01);

  // Subtracting DC leaves only the raw fluctuating AC pulse wave
  double lastIrAC = irAC;
  irAC = rawIR - irDC;
  redAC = rawRed - redDC;

  // --- PEAK DETECTION & HEART RATE TRACKING ---
  // Detects when the AC wave crosses zero on an upward slope (positive zero-crossing)
  if (lastIrAC < 0 && irAC >= 0) {
    unsigned long now = millis();
    unsigned long timeDelta = now - lastBeatTime;

    // Constrain heartbeat intervals to realistic physical limits (40 to 180 BPM)
    if (timeDelta > 333 && timeDelta < 1500) {
      currentBPM = 60000.0 / timeDelta;
      
      // IIR Filter smooths out sudden dramatic jumps or motion glitches
      filteredBPM = (filteredBPM * 0.7) + (currentBPM * 0.3);
    }
    lastBeatTime = now;
  }

  // --- BIO-RATIOMETRIC SpO2 CALCULATION ---
  // Uses the standard ratio-of-ratios parameter: R = (Red_AC / Red_DC) / (IR_AC / IR_DC)
  double irAC_RMS = abs(irAC);
  double redAC_RMS = abs(redAC);

  if (irAC_RMS > 10 && redAC_RMS > 10) { // Ensure clear signal presence
    double R = (redAC_RMS / redDC) / (irAC_RMS / irDC);

    // Standard calibrated empirical formula for pulse oximetry
    float spo2Val = 110.0 - (25.0 * R);

    // Bound output to realistic human physiological levels
    if (spo2Val > 100.0) spo2Val = 100.0;
    if (spo2Val < 80.0) spo2Val = 80.0; 

    // Output clean telemetry strings
    Serial.print(F("Heart Rate: "));
    Serial.print((int)filteredBPM);
    Serial.print(F(" BPM | Blood Oxygen (SpO2): "));
    Serial.print((int)spo2Val);
    Serial.println(F("%"));
  }

  // 200Hz sampling rate means we need a steady ~5ms loop pace. 
  // Fast execution prevents register overflow without blocking internal background tasks.
  delay(5); 
}

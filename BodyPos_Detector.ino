#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

Adafruit_MPU6050 mpu;

void setup(void) {
  Serial.begin(115200);
  while (!Serial) {
    delay(10); 
  }

  Serial.println("Initializing Body Position Tracker...");

  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip! Check wiring.");
    while (1) {
      delay(10);
    }
  }
  Serial.println("MPU6050 Connected Successfully!");

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_5_HZ);
  
  Wire.setClock(100000); 
  delay(100);
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  Serial.print("Current Position: ");

  // 1. Check Z-Axis for Back vs Stomach
  if (a.acceleration.z > 6.0) {
    Serial.println("🛌 SUPINE (Lying on Back)");
  } 
  else if (a.acceleration.z < -6.0) {
    Serial.println("🤸 PRONE (Lying on Stomach)");
  }
  
  // 2. Check Y-Axis for Left vs Right Side
  else if (a.acceleration.y > 6.0) {
    Serial.println("↩️ LEFT LATERAL (Lying on Left Side)");
  } 
  else if (a.acceleration.y < -6.0) {
    Serial.println("↪️ RIGHT LATERAL (Lying on Right Side)");
  } 
  
  // 3. Fallback if sitting up or turning over
  else {
    Serial.println("🧍 SITTING UP or TRANSITIONING");
  }

  // Print raw values for verification
  Serial.print("   [Y-Axis: "); Serial.print(a.acceleration.y);
  Serial.print(" | Z-Axis: "); Serial.print(a.acceleration.z);
  Serial.println("]\n");

  delay(1000); 
}

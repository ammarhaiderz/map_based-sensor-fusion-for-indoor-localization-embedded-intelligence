#include "Arduino_BMI270_BMM150.h"

// Calibration variables
float min_x = 1000, max_x = -1000;
float min_y = 1000, max_y = -1000;
float min_z = 1000, max_z = -1000;



void setup() {
  Serial.begin(115200);
  while (!Serial);
  
  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU!");
    while (1);
  }
  Serial.println("Magnetometer Calibration");
  Serial.println("Rotate the device in 3D for 30 seconds...");
}

void loop() {
  float mx, my, mz;
  
  if (IMU.magneticFieldAvailable()) {
    IMU.readMagneticField(mx, my, mz);
    
    // Update min/max values
    min_x = min(min_x, mx); max_x = max(max_x, mx);
    min_y = min(min_y, my); max_y = max(max_y, my);
    min_z = min(min_z, mz); max_z = max(max_z, mz);
    
    // Print calibration progress
    Serial.print("Progress: ");
    Serial.print((millis()/30000.0)*100, 0);
    Serial.println("%");
    
    // End calibration after 30 seconds
    if (millis() > 30000) {
      Serial.println("\nCalibration Complete!");
      Serial.print("Offsets X: "); Serial.print((max_x + min_x)/2);
      Serial.print(" Y: "); Serial.print((max_y + min_y)/2);
      Serial.print(" Z: "); Serial.println((max_z + min_z)/2);
      Serial.print("Scaling X: "); Serial.print((max_x - min_x)/2);
      Serial.print(" Y: "); Serial.print((max_y - min_y)/2);
      Serial.print(" Z: "); Serial.println((max_z - min_z)/2);
      while(1); // Stop execution
    }
  }
  delay(100);
}
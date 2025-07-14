#include <Arduino_BMI270_BMM150.h>

const int NUM_SAMPLES = 200;

// Bias storage
float acc_x_bias = 0;
float acc_y_bias = 0;
float acc_z_bias = 0;

float gyro_x_bias = 0;
float gyro_y_bias = 0;
float gyro_z_bias = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("Starting IMU bias calibration...");
  delay(1000);

  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU!");
    while (1);
  }

  float acc_x, acc_y, acc_z;
  float gyro_x, gyro_y, gyro_z;

  for (int i = 0; i < NUM_SAMPLES; i++) {
    if (IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {
      IMU.readAcceleration(acc_x, acc_y, acc_z);
      IMU.readGyroscope(gyro_x, gyro_y, gyro_z);

      acc_x_bias += acc_x;
      acc_y_bias += acc_y;
      acc_z_bias += acc_z;

      gyro_x_bias += gyro_x;
      gyro_y_bias += gyro_y;
      gyro_z_bias += gyro_z;

      delay(5);  // slight pause between samples
    }
  }

  // Average values
  acc_x_bias /= NUM_SAMPLES;
  acc_y_bias /= NUM_SAMPLES;
  acc_z_bias /= NUM_SAMPLES;

  gyro_x_bias /= NUM_SAMPLES;
  gyro_y_bias /= NUM_SAMPLES;
  gyro_z_bias /= NUM_SAMPLES;

  // Output results
  Serial.println("=== Bias Values (average of 200 samples) ===");
  Serial.println("Accelerometer Bias (in g):");
  Serial.print("X: "); Serial.println(acc_x_bias, 6);
  Serial.print("Y: "); Serial.println(acc_y_bias, 6);
  Serial.print("Z: "); Serial.println(acc_z_bias, 6);

  Serial.println("\nGyroscope Bias (in deg/s):");
  Serial.print("X: "); Serial.println(gyro_x_bias, 6);
  Serial.print("Y: "); Serial.println(gyro_y_bias, 6);
  Serial.print("Z: "); Serial.println(gyro_z_bias, 6);

  Serial.println("\nPlace these values in your main program to subtract bias from readings.");
}

void loop() {
  // Done. No loop code needed.
}

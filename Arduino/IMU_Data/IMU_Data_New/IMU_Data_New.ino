#include <Arduino_BMI270_BMM150.h>
#include <ArduinoBLE.h>

// BLE service and characteristic
BLEService imuService("12345678-1234-5678-1234-56789abcdef0");
BLECharacteristic imuChar("12345678-1234-5678-1234-56789abcdef1",
                          BLERead | BLENotify,
                          sizeof(float) * 11);  // 11 floats: seq, time, 9 sensor values

const unsigned long samplingInterval = 1;  // 20 ms = 50 Hz
unsigned long lastSampleTime = 0;
unsigned long sequenceNumber = 0;

// Separate sensor update timestamps
unsigned long lastIMUTime = 0;
unsigned long lastMagTime = 0;

// Latest sensor values
float ax = 0, ay = 0, az = 0;
float gx = 0, gy = 0, gz = 0;
float mx = 0, my = 0, mz = 0;

// For monitoring actual sampling rate
unsigned long sampleCount = 0;
unsigned long rateTimer = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial);

  if (!IMU.begin()) {
    Serial.println("IMU initialization failed!");
    while (1);
  }

  if (!BLE.begin()) {
    Serial.println("BLE initialization failed!");
    while (1);
  }

  BLE.setLocalName("ZolaIMU");
  BLE.setAdvertisedService(imuService);
  imuService.addCharacteristic(imuChar);
  BLE.addService(imuService);
  BLE.setConnectionInterval(6, 12);  // 7.5ms–15ms interval
  BLE.advertise();

  Serial.println("BLE IMU is advertising...");
}

void loop() {
  BLEDevice central = BLE.central();

  if (central) {
    Serial.print("Connected to: ");
    Serial.println(central.address());

    lastSampleTime = rateTimer = millis();
    sampleCount = 0;

    while (central.connected()) {
      unsigned long now = millis();

      // Read accel + gyro together
      if ((now - lastIMUTime >= samplingInterval) &&
          IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {
        IMU.readAcceleration(ax, ay, az);
        IMU.readGyroscope(gx, gy, gz);
        lastIMUTime = now;
      }

      // Read magnetometer separately
      if ((now - lastMagTime >= samplingInterval) && IMU.magneticFieldAvailable()) {
        IMU.readMagneticField(mx, my, mz);
        lastMagTime = now;
      }

      // Send combined packet at fixed interval
      if (now - lastSampleTime >= samplingInterval) {
        lastSampleTime = now;

        float packet[11] = {
          (float)sequenceNumber++,
          (float)now,
          ax, ay, az,
          gx, gy, gz,
          mx, my, mz
        };

        imuChar.writeValue((uint8_t*)packet, sizeof(packet));

        sampleCount++;

        if (now - rateTimer >= 1000) {
          Serial.print("Actual Sampling Rate: ");
          Serial.print(sampleCount);
          Serial.println(" Hz");
          sampleCount = 0;
          rateTimer = now;
        }
      }
    }

    Serial.println("Central disconnected.");
  }
}

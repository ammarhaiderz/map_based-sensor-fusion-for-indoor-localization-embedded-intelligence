#include <Arduino_BMI270_BMM150.h>
#include <ArduinoBLE.h>

// BLE service and characteristic
BLEService imuService("12345678-1234-5678-1234-56789abcdef0");
BLECharacteristic imuChar("12345678-1234-5678-1234-56789abcdef1",
                          BLERead | BLENotify,
                          sizeof(float) * 11);  // 11 floats: seq, time, 9 sensor values

const unsigned long samplingInterval = 20;  // 20 ms = 50 Hz
unsigned long lastSampleTime = 0;
unsigned long sequenceNumber = 0;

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
  BLE.setConnectionInterval(6, 12);
  BLE.advertise();

  Serial.println("BLE IMU is advertising...");
}

void loop() {
  BLEDevice central = BLE.central();

  if (central) {
    Serial.print("Connected to: ");
    Serial.println(central.address());

    lastSampleTime = millis();
    rateTimer = millis();
    sampleCount = 0;

    while (central.connected()) {
      unsigned long currentMillis = millis();
      if (currentMillis - lastSampleTime >= samplingInterval) {
        lastSampleTime = currentMillis;

        float ax, ay, az, gx, gy, gz, mx, my, mz;

        if (IMU.accelerationAvailable() && IMU.gyroscopeAvailable() && IMU.magneticFieldAvailable()) {
          IMU.readAcceleration(ax, ay, az);
          IMU.readGyroscope(gx, gy, gz);
          IMU.readMagneticField(mx, my, mz);

          // Prepare binary packet
          float packet[11] = {
            (float)sequenceNumber++,
            (float)currentMillis,
            ax, ay, az,
            gx, gy, gz,
            mx, my, mz
          };

          imuChar.writeValue((uint8_t*)packet, sizeof(packet));

          sampleCount++;

          // Every 1000 ms, print current rate
          if (currentMillis - rateTimer >= 1000) {
            Serial.print("Actual Sampling Rate: ");
            Serial.print(sampleCount);
            Serial.println(" Hz");
            sampleCount = 0;
            rateTimer = currentMillis;
          }
        }
      }
    }

    Serial.println("Central disconnected.");
  }
}

#include <Arduino_BMI270_BMM150.h>
#include <ArduinoBLE.h>

// BLE UUIDs
#define BLE_UUID_IMU_SERVICE  "12345678-1234-5678-1234-56789abcdef0"
#define BLE_UUID_IMU_CHAR     "12345678-1234-5678-1234-56789abcdef1"

// BLE setup
BLEService imuService(BLE_UUID_IMU_SERVICE);

struct __attribute__((packed)) IMUPacket {
  uint32_t seq;
  uint32_t time_ms;
  float ax, ay, az;
  float gx, gy, gz;
};

IMUPacket imuPacket;
BLECharacteristic imuChar(BLE_UUID_IMU_CHAR, BLERead | BLENotify, sizeof(IMUPacket));

const unsigned long samplingInterval = 20;  // 50 Hz
unsigned long lastSampleTime = 0;
unsigned long sequenceNumber = 0;

#define BLE_LED LED_BUILTIN

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(BLE_LED, OUTPUT);
  digitalWrite(BLE_LED, LOW);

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
  BLE.setEventHandler(BLEConnected, onConnect);
  BLE.setEventHandler(BLEDisconnected, onDisconnect);
  BLE.advertise();

  imuChar.writeValue((uint8_t*)&imuPacket, sizeof(IMUPacket));

  Serial.println("BLE IMU is advertising...");
}

void loop() {
  BLE.poll();

  BLEDevice central = BLE.central();
  if (central && central.connected()) {
    unsigned long currentMillis = millis();
    if (currentMillis - lastSampleTime >= samplingInterval) {
      lastSampleTime = currentMillis;

      if (IMU.accelerationAvailable() && IMU.gyroscopeAvailable()) {
        float ax, ay, az, gx, gy, gz;
        IMU.readAcceleration(ax, ay, az);
        IMU.readGyroscope(gx, gy, gz);

        // Fill struct
        imuPacket.seq = sequenceNumber++;
        imuPacket.time_ms = currentMillis;
        imuPacket.ax = ax;
        imuPacket.ay = ay;
        imuPacket.az = az;
        imuPacket.gx = gx;
        imuPacket.gy = gy;
        imuPacket.gz = gz;

        imuChar.writeValue((uint8_t*)&imuPacket, sizeof(IMUPacket));

        // Debug print (optional)
        Serial.print("Seq: "); Serial.print(imuPacket.seq);
        Serial.print(" Time: "); Serial.print(imuPacket.time_ms);
        Serial.print(" Acc: "); Serial.print(ax, 2); Serial.print(", "); Serial.print(ay, 2); Serial.print(", "); Serial.print(az, 2);
        Serial.print(" Gyro: "); Serial.print(gx, 2); Serial.print(", "); Serial.print(gy, 2); Serial.print(", "); Serial.println(gz, 2);
      }
    }
  }
}

void onConnect(BLEDevice central) {
  digitalWrite(BLE_LED, HIGH);
  Serial.print("Connected to central: ");
  Serial.println(central.address());
}

void onDisconnect(BLEDevice central) {
  digitalWrite(BLE_LED, LOW);
  Serial.print("Disconnected from central: ");
  Serial.println(central.address());
}
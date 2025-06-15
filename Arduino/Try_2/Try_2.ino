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
  float mx, my, mz;
};

IMUPacket imuPacket;
BLECharacteristic imuChar(BLE_UUID_IMU_CHAR, BLERead | BLENotify, sizeof(IMUPacket));

const unsigned long samplingInterval = 20;  // 50 Hz
unsigned long lastSampleTime = 0;
unsigned long sequenceNumber = 0;

unsigned long lastAccelTime = 0;
unsigned long lastGyroTime = 0;
unsigned long lastMagTime = 0;

#define BLE_LED LED_BUILTIN

void setup() {
  pinMode(BLE_LED, OUTPUT);
  digitalWrite(BLE_LED, LOW);

  IMU.begin();
  BLE.begin();

  BLE.setLocalName("ZolaIMU");
  BLE.setAdvertisedService(imuService);
  imuService.addCharacteristic(imuChar);
  BLE.addService(imuService);
  BLE.setEventHandler(BLEConnected, onConnect);
  BLE.setEventHandler(BLEDisconnected, onDisconnect);
  BLE.advertise();

  memset(&imuPacket, 0, sizeof(imuPacket));
  imuChar.writeValue((uint8_t*)&imuPacket, sizeof(IMUPacket));
}

void loop() {
  BLE.poll();

  BLEDevice central = BLE.central();
  if (central && central.connected()) {
    unsigned long now = millis();

    // Temporary variables for sensor reads
    float ax, ay, az, gx, gy, gz, mx, my, mz;

    if (IMU.accelerationAvailable() && (now - lastAccelTime >= samplingInterval)) {
      IMU.readAcceleration(ax, ay, az);
      imuPacket.ax = ax;
      imuPacket.ay = ay;
      imuPacket.az = az;
      lastAccelTime = now;
    }

    if (IMU.gyroscopeAvailable() && (now - lastGyroTime >= samplingInterval)) {
      IMU.readGyroscope(gx, gy, gz);
      imuPacket.gx = gx;
      imuPacket.gy = gy;
      imuPacket.gz = gz;
      lastGyroTime = now;
    }

    if (IMU.magneticFieldAvailable() && (now - lastMagTime >= samplingInterval)) {
      IMU.readMagneticField(mx, my, mz);
      imuPacket.mx = mx;
      imuPacket.my = my;
      imuPacket.mz = mz;
      lastMagTime = now;
    }

    if (now - lastSampleTime >= samplingInterval) {
      lastSampleTime = now;
      imuPacket.seq = sequenceNumber++;
      imuPacket.time_ms = now;
      imuChar.writeValue((uint8_t*)&imuPacket, sizeof(IMUPacket));
    }
  }
}

void onConnect(BLEDevice central) {
  digitalWrite(BLE_LED, HIGH);
}

void onDisconnect(BLEDevice central) {
  digitalWrite(BLE_LED, LOW);
}

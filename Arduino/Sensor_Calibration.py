import asyncio
import csv
import struct
from bleak import BleakScanner, BleakClient
from datetime import datetime
import json
import os

CHAR_UUID = "12345678-1234-5678-1234-56789abcdef1"
CALIB_FILE = "sensor_calibration.json"

class CalibrationCollector:
    def __init__(self):
        self.acc_data = []
        self.gyro_data = []
        self.mag_data = []
        self.active_sensor = None
        self.collection_start = None
        
    def notification_handler(self, sender, data):
        try:
            if len(data) == 44:
                values = struct.unpack('<I I f f f f f f f f f', data)
                sensor_values = values[2:11]
                
                if self.active_sensor == "acc":
                    self.acc_data.append(sensor_values[0:3])
                elif self.active_sensor == "gyro":
                    self.gyro_data.append(sensor_values[3:6])
                elif self.active_sensor == "mag":
                    self.mag_data.append(sensor_values[6:9])
                    
                elapsed = datetime.now() - self.collection_start
                print(f"\rCollecting {self.active_sensor} data: {elapsed.seconds}s/{30}s", end="")
        except Exception as e:
            print(f"\nError: {e}")

    async def collect_data(self, client, sensor_type, duration=30):
        self.active_sensor = sensor_type
        self.collection_start = datetime.now()
        print(f"\n=== Collecting {sensor_type.upper()} calibration data ===")
        print(f"Start moving device as instructed...")
        
        # Clear previous data
        if sensor_type == "acc":
            self.acc_data = []
        elif sensor_type == "gyro":
            self.gyro_data = []
        elif sensor_type == "mag":
            self.mag_data = []
        
        # Wait for collection period
        await asyncio.sleep(duration)
        print(f"\nCollected {len(getattr(self, f'{sensor_type}_data'))} samples")
        
    def save_calibration_data(self):
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        filename = f"calibration_data_{timestamp}.json"
        
        calib_data = {
            "acc": self.acc_data,
            "gyro": self.gyro_data,
            "mag": self.mag_data,
            "timestamp": timestamp
        }
        
        with open(filename, 'w') as f:
            json.dump(calib_data, f)
        
        print(f"Calibration data saved to {filename}")
        return filename

async def main():
    collector = CalibrationCollector()
    
    print("Sensor Calibration Data Collection")
    print("="*50)
    
    # Scan for devices
    print("Scanning for BLE devices...")
    devices = await BleakScanner.discover(timeout=5)
    
    if not devices:
        print("No BLE devices found.")
        return
    
    for i, d in enumerate(devices):
        print(f"[{i}] {d.name or 'Unknown'} - {d.address}")
    
    try:
        idx = int(input("Select device index: "))
        address = devices[idx].address
    except:
        print("Invalid selection.")
        return
    
    async with BleakClient(address) as client:
        # Start notifications
        await client.start_notify(CHAR_UUID, collector.notification_handler)
        
        try:
            # Accelerometer calibration
            input("\nPress Enter to start ACCELEROMETER calibration (30s)...")
            await collector.collect_data(client, "acc")
            
            # Gyroscope calibration
            input("\nPress Enter to start GYROSCOPE calibration (30s)...")
            await collector.collect_data(client, "gyro")
            
            # Magnetometer calibration
            input("\nPress Enter to start MAGNETOMETER calibration (30s)...")
            await collector.collect_data(client, "mag")
            
            # Save collected data
            data_file = collector.save_calibration_data()
            print("\nCalibration data collection complete!")
            print(f"Use this file in your notebook: {data_file}")
            
        finally:
            await client.stop_notify(CHAR_UUID)

if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\nCalibration cancelled by user")
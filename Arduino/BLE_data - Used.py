import asyncio
from bleak import BleakScanner, BleakClient
from datetime import datetime
import csv
import struct

CHAR_UUID = "12345678-1234-5678-1234-56789abcdef1"

# Prepare CSV logging
filename = f"imu_log_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv"
csv_file = open(filename, mode='w', newline='')
csv_writer = csv.writer(csv_file)

# Header: PC timestamp + 11 float fields
csv_writer.writerow([
    "timestamp_pc", "seq", "arduino_timestamp",
    "accX", "accY", "accZ",
    "gyroX", "gyroY", "gyroZ",
    "magX", "magY", "magZ"
])

def handle_notification(sender, data):
    try:
        if len(data) != 44:
            print(f"Unexpected data size: {len(data)} bytes")
            return

        # Unpack 11 floats from 44 bytes
        values = struct.unpack('<11f', data)  # Little-endian float
        seq = int(values[0])
        arduino_ts = int(values[1])
        sensor_values = [round(v, 5) for v in values[2:]]

        # Write to CSV
        csv_writer.writerow([datetime.now().isoformat(), seq, arduino_ts] + sensor_values)

        print(f"#{seq} [{arduino_ts} ms] -> acc: {sensor_values[0:3]}, gyro: {sensor_values[3:6]}, mag: {sensor_values[6:9]}")
    except Exception as e:
        print(f"Decode error: {e}")

async def main():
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
        print("Connected. Listening for data...")
        await client.start_notify(CHAR_UUID, handle_notification)
        await asyncio.sleep(120)
        await client.stop_notify(CHAR_UUID)
        print(f"Saved to {filename}")
        csv_file.close()

try:
    asyncio.run(main())
except KeyboardInterrupt:
    print("Stopped by user.")
    csv_file.close()

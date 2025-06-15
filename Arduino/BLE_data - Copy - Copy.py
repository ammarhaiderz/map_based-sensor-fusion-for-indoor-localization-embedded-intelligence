import asyncio
from bleak import BleakScanner, BleakClient
from datetime import datetime
import csv
import struct

CHAR_UUID = "12345678-1234-5678-1234-56789abcdef1"

filename = f"imu_log_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv"
csv_file = open(filename, mode='w', newline='')
csv_writer = csv.writer(csv_file)
csv_writer.writerow([
    "timestamp_pc", "seq", "arduino_timestamp",
    "accX", "accY", "accZ",
    "gyroX", "gyroY", "gyroZ"
])

def handle_notification(sender, data):
    try:
        # 2 unsigned ints (seq, timestamp) + 6 floats = 32 bytes
        if len(data) == 32:
            seq, timestamp, ax, ay, az, gx, gy, gz = struct.unpack('<II6f', data)
            row = [datetime.now().isoformat(), seq, timestamp, ax, ay, az, gx, gy, gz]
            csv_writer.writerow(row)
            print(f"#{seq} [{timestamp} ms] -> acc=({ax:.2f}, {ay:.2f}, {az:.2f}) gyro=({gx:.2f}, {gy:.2f}, {gz:.2f})")
        else:
            print(f"Unexpected packet length: {len(data)} bytes")
    except Exception as e:
        print(f"Binary decode error: {e}")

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
        await asyncio.sleep(30)  # Adjust as needed
        await client.stop_notify(CHAR_UUID)
        print(f"Saved to {filename}")
        csv_file.close()

try:
    asyncio.run(main())
except KeyboardInterrupt:
    print("Stopped.")
    csv_file.close()

import asyncio
from bleak import BleakScanner, BleakClient
from datetime import datetime
import csv
import struct

CHAR_UUID = "12345678-1234-5678-1234-56789abcdef1"
PACKET_SIZE = 44  # 2 uint32 + 9 floats

filename = f"imu_log_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv"
csv_file = open(filename, mode='w', newline='')
csv_writer = csv.writer(csv_file)
csv_writer.writerow([
    "timestamp_pc", "seq", "arduino_timestamp",
    "accX", "accY", "accZ",
    "gyroX", "gyroY", "gyroZ",
    "magX", "magY", "magZ"
])

write_buffer = []

def handle_notification(sender, data):
    try:
        if len(data) != PACKET_SIZE:
            return  # Skip malformed packet
        unpacked = struct.unpack('<II9f', data)
        seq = unpacked[0]
        arduino_ts = unpacked[1]
        sensor_values = unpacked[2:]
        row = [datetime.now().isoformat(), seq, arduino_ts] + list(sensor_values)
        write_buffer.append(row)
    except Exception as e:
        print(f"Decode error: {e}")

async def flush_to_csv(interval=1.0):
    while True:
        if write_buffer:
            csv_writer.writerows(write_buffer)
            write_buffer.clear()
        await asyncio.sleep(interval)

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
        writer_task = asyncio.create_task(flush_to_csv())
        await asyncio.sleep(30)  # Duration of capture
        await client.stop_notify(CHAR_UUID)
        writer_task.cancel()
        if write_buffer:
            csv_writer.writerows(write_buffer)
        csv_file.close()
        print(f"Saved to {filename}")

try:
    asyncio.run(main())
except KeyboardInterrupt:
    print("Stopped by user.")
    if write_buffer:
        csv_writer.writerows(write_buffer)
    csv_file.close()

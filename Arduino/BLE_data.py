import asyncio
from bleak import BleakScanner, BleakClient
from datetime import datetime
import csv

CHAR_UUID = "12345678-1234-5678-1234-56789abcdef1"

filename = f"imu_log_{datetime.now().strftime('%Y%m%d_%H%M%S')}.csv"
csv_file = open(filename, mode='w', newline='')
csv_writer = csv.writer(csv_file)
csv_writer.writerow(["timestamp_pc", "seq", "arduino_timestamp", "accX", "accY", "accZ", "gyroX", "gyroY", "gyroZ"])

def handle_notification(sender, data):
    try:
        decoded = data.decode().strip()
        values = decoded.split(",")
        if len(values) == 8:
            seq = int(values[0])
            arduino_ts = int(values[1])
            floats = [float(x) for x in values[2:]]
            csv_writer.writerow([datetime.now().isoformat(), seq, arduino_ts] + floats)
            print(f"#{seq} [{arduino_ts} ms] -> {floats}")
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
        await asyncio.sleep(30)
        await client.stop_notify(CHAR_UUID)
        print(f"Saved to {filename}")
        csv_file.close()

try:
    asyncio.run(main())
except KeyboardInterrupt:
    print("Stopped.")
    csv_file.close()


# initial strcture of the code was assisted by ChatGPT
import asyncio
from bleak import BleakClient

# The ACTUAL Bluetooth MAC address we just found
MAC_ADDRESS = "C8:F0:9E:53:28:8E"
UART_TX_CHAR_UUID = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

async def test_mac_connection():
    print(f"Attempting direct connection to MAC: {MAC_ADDRESS} while paired to Windows...")
    
    try:
        async with BleakClient(MAC_ADDRESS, timeout=10.0) as client:
            print("\n>>> SUCCESS: Connected to ESP32! <<<")
            
            print("\n--- DISCOVERED SERVICES & CHARACTERISTICS ---")
            services = await client.get_services()
            uart_found = False
            
            for service in services:
                print(f"[Service] {service.uuid}")
                for char in service.characteristics:
                    print(f"  ├── [Characteristic] {char.uuid}")
                    if char.uuid.lower() == UART_TX_CHAR_UUID.lower():
                        uart_found = True
                        
            print("\n---------------------------------------------")
            if uart_found:
                print("RESULT: We bypassed the Windows lock! UART is ready.")
            else:
                print("RESULT: Windows hid the UART characteristic.")

    except Exception as e:
        print(f"\n>>> CONNECTION FAILED: {e}")
        print("RESULT: Windows is strictly blocking Python from sharing this device.")

if __name__ == "__main__":
    asyncio.run(test_mac_connection())
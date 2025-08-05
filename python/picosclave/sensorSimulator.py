#!/usr/bin/env python
import time
import random
import struct
from picoslave.picoslave import PicoSlave

# Create a PicoSlave instance
picoslave = PicoSlave()

# Configure the interface:
picoslave.config(iface=0, slave_address=0x16)

# Define the memory address for storing the data (0x10).
TEMP_MEM_ADDR = 0x10

print("Starting periodic integer updates...")

while True:
    # Example: always write 255 (just as a demo).
    temperature_int = random.randint(15, 37)
    #temperature_int = 255

    # Pack that integer as a 16-bit (signed) little-endian
    # If you prefer unsigned, use "<H" instead of "<h", 
    # but be consistent when reading on the micro:bit side.
    temp_bytes = struct.pack("<h", temperature_int)

    # Write the 2 bytes to the memory address 0x10.
    picoslave.write(iface=0, mem_addr=TEMP_MEM_ADDR, data=temp_bytes)
    
    # Print for debugging
    print(f"Wrote integer {temperature_int} as bytes: {temp_bytes.hex()}")

    time.sleep(1)

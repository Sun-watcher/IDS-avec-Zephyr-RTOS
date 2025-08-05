#!/usr/bin/env python
import time
import random
import struct
from picoslave.picoslave import PicoSlave

picoslave = PicoSlave()
picoslave.config(iface=0, slave_address=0x16)

# We'll store data at address 0x10 just like before
TEMP_MEM_ADDR = 0x10

print("Starting periodic temperature (as integer) updates...")

while True:
    # Generate a temperature in the range [20.0, 30.0)
    temperature = random.uniform(20.0, 30.0)
    # Multiply by 100 and round
    temperature_int = int(round(temperature * 100))

    # Convert that 16-bit int to bytes, little-endian
    # "<h" means 16-bit signed integer
    temp_bytes = struct.pack("<h", temperature_int)

    # Write those 2 bytes to memory address 0x10
    picoslave.write(iface=0, mem_addr=TEMP_MEM_ADDR, data=temp_bytes)

    print("Wrote temperature: {:.2f} °C as integer {} (bytes: {})"
          .format(temperature, temperature_int, temp_bytes.hex()))

    time.sleep(1)

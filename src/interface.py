import pyrnt

print("GPIO backend:", pyrnt.backend)

# BCM GPIO numbers (not header pin numbers): change them to match your wiring
# printer = pyrnt.Printer(device_id=4, pin_atn=24, pin_clk=25, pin_data=28, pin_reset=29)

# printer.connect()
# printer.run_debug(5000000)
# printer.disconnect()

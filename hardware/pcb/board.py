"""Generator monitor board for the shared solar case. x and y are the case's own (middle of the base = 0, 0)."""
from boardkit import Board, run
# The left part of the tray stays free for the cable's wires, which come up through the tray there
b = Board("generator_monitor", "Generator monitor board", version="0.1", date="2026-12-26",
          outline=[(9.2, -20), (34, -20, 4.5), (34, 20, 4.5), (-17.9, 20), (-17.9, -8), (9.2, -8, 0)],
          notes=["Pins as in generator_monitor.ino: D0 battery voltage, D6 probe, D7 HIGH feeds the probe.",
                 "B+ and G come from the fused leads: a 1 A fuse and 100k are in EACH lead, at the starter battery.",
                 "Never connect the battery without them. The XIAO has to be the Sense version."])
# The radio boards' pins keep clear of the tray's two steel screw heads at (31, 15.5) and (31, -15.5): don't move them outward
b.core(xiao=(20.3, 9.6), wio=(20.3, -9.0), rot=-90, d0="SENSE", d6="PROBE", d7="PROBE_ON")
b.battery(plug=(-15.3, 14.0), fet=(13.9, 10.4), res=(14.1, 6.4))
b.solar(panel=(-7.8, 13.9), switch=(0.6, 13.9), zener=(16.7, -6.4), schottky=(20.3, -6.4), zener_rot=90, schottky_rot=90)
B = "Cable to the junction box"
# Four pins, so that it can't be mixed up with the panel's or the heat switch's plug
b.jst("J4", "XH", 4, "CABLE", {1: "LEAD_P", 2: "PROBE_V", 3: "PROBE_OUT", 4: "GND"}, (-10.6, 4.6), 0, {1: "B+", 2: "V", 3: "D", 4: "G"}, B)
V = "Voltage of the starter battery: 14.33 V make 1 V"
b.res("R2", "15k", {1: "LEAD_P", 2: "GND"}, (4.6, 5.6), 0, block=V)
b.add("D3", "Diode:1N4148W", "Diode_SMD:D_SOD-123", "1N4148W", {1: "LEAD_P", 2: "GND"}, (-14.6, -2.2), 90, "1N4148W", "Diode, SOD-123, against swapped battery leads", V)
b.res("R3", "22k", {1: "LEAD_P", 2: "SENSE"}, (4.6, 2.9), 0, block=V)
b.cap("C3", "100nF", {1: "SENSE", 2: "GND"}, (4.6, 0.2), 0, "0805", "X7R 50 V", V)
T = "Temperature probe (DS18B20)"
# Right at the plug, before any resistor: takes static and the spikes that the engine's wiring puts on the cable
b.add("U3", "Power_Protection:USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", "USBLC6-2SC6", {1: "PROBE_OUT", 2: "GND", 3: None, 4: None, 5: "PROBE_V", 6: "PROBE_OUT"}, (-9.4, -3.8), 0, "USBLC6-2SC6", "Protection against static and surges, SOT-23-6", T)
b.res("R4", "4.7k", {1: "PROBE_ON", 2: "PROBE"}, (4.6, -2.8), 0, block=T)
b.res("R5", "100", {1: "PROBE", 2: "PROBE_OUT"}, (-0.2, -1.8), 0, block=T)
b.res("R6", "47", {1: "PROBE_ON", 2: "PROBE_V"}, (4.6, -5.9), 0, "1206", T)
b.cap("C4", "100nF", {1: "PROBE_V", 2: "GND"}, (-3.4, -5.4), 0, "0805", "X7R 16 V", T)
b.radio_caps(c10u=(28.5, -6.0), c100n=(24.6, -9.2), rot10=90)
run(b)

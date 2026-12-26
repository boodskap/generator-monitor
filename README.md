# Generator Monitor

A small solar box that you can print and build yourself, bolted to the outside of a diesel generator's canopy. It feels **when the engine runs and counts the hours**, tells you **when the next service is due**, and watches the **starter battery** and the **engine's temperature**. So you find out that the battery is flat before the next power cut, and not during it. It sends by LoRa to a [receiver](https://github.com/boodskap/lora-receiver) or to a LoRaWAN gateway, and the receiver can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).

**Who it is for:** hospitals and clinics, telecom towers, apartment buildings, hotels, banks, shops, schools, cold stores, farms, building sites and generator rental and service companies.

> [!WARNING]
> **What it must not be used for**
> - **Protecting people or the engine.** Reports take minutes and can get lost. It never stops an engine. Keep the generator's own oil pressure, temperature and overspeed trips, and its weekly test run.
> - **Proof that a hospital's or any other emergency supply will start.** A good voltage at rest does not show that a battery can still crank an engine.
> - **Petrol, LPG, gas or biogas generators,** and any place where fuel vapour, gas or dust could form an explosive mix. It is not certified for explosive areas.
> - **Mains voltage.** Nothing of it goes near the alternator's terminals, the output breaker or the transfer switch.
> - **Starter batteries above 24 V,** lithium starter batteries, or billing by the hour.

## What it does

- **Knows whether the engine runs,** by feeling the canopy shake. No wire goes to the engine's controls.
- **Counts running hours** and says when a service is due.
- **Watches the starter battery:** low at rest, not charged while the engine runs, or overcharged.
- **Watches the engine's temperature** with a probe strapped to a metal part of the cooling system.
- **Notices its own faults,** such as a blown fuse, a cut lead or a probe that stopped answering, and says so instead of showing a wrong reading.
- **Runs on sunlight.** A small panel on top charges a 500 mAh battery inside. It takes almost nothing from the starter battery.
- **Two ways to send.** The [LoRa Receiver](https://github.com/boodskap/lora-receiver) or a LoRaWAN gateway. You can switch later without opening the case.

**It does not measure the fuel.** We put nothing into a fuel tank, and found no way from outside that we would trust for every tank. [More about that](#to-make-this-a-product).

```mermaid
flowchart LR
  B[Starter battery] -- fused leads --> J[Junction box in the canopy]
  T[Temperature probe] --> J
  J -- one cable --> A[Solar case on the canopy]
  A -- LoRa --> R[Receiver]
  A -. or LoRaWAN .-> G[Gateway and network server]
  R --> D[Display and web page]
  R -- Wi-Fi --> S[Boodskap]
  G --> S
```

## Contents

[How it fits together](#how-it-fits-together) · [How it works](#how-it-works) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly) · [Testing it on the table](#testing-it-on-the-table) · [Fitting it](#fitting-it) · [Setting it up](#setting-it-up) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery-life) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the generator monitor: the solar case with its circuit board and battery, on a printed mount that is bolted to the generator's canopy](docs/images/cutaway.png)

![Exploded view of the generator monitor with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model, with a small piece of the canopy and a short piece of the cable. The junction box, the battery leads and the probe are inside the canopy and not drawn. The pictures show the [circuit board](#circuit-board); a hand-wired unit has the two radio boards stacked and loose parts instead. Small details on the bought parts are simplified.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

## How it works

**Running.** The XIAO Sense has a tiny motion sensor on it. Every 30 seconds it feels the shaking for about a second. Two looks in a row have to agree before the engine counts as started or stopped, so a slammed door is no start. This only works if the case is **bolted firmly to the canopy**.

**Hours.** While the engine runs, the time is added up. It is kept in the chip when the engine stops, and every 30 minutes during a long run. After a crash or an empty battery, at most the last 30 minutes are lost.

**Starter battery and engine.** Both are read once a minute. A 24 V set is recognised by itself, and its voltage is halved before it is compared with the limits.

| Warning (`alarm`) | First setting |
|---|---|
| Starter battery low, engine off | below 12.2 V for 10 minutes |
| Not charged: the engine runs, but the voltage does not rise | below 13.0 V for 10 minutes. It stays on after the engine stops, until the battery is seen being charged |
| Overcharged | above 15.5 V for 10 minutes |
| Engine hot | probe above 95 °C in two readings in a row |
| Our own case hot | 60 °C or more inside: move it to a cooler place |

These limits are our choices for an ordinary lead-acid starter battery. **Go by the manuals of your generator and battery where they say something else.** The receiver shows one `alarm`, so look at the voltage and the temperature to see which one it is.

**Service.** `service_due` turns on when the hours reach `service_hours`. After the service, raise `service_hours`: at 512 hours and with a service every 250, set 762.

## Parts and cost

About **₹4,000** for one, before delivery. Prices were seen in December 2026, so check them before you order. Those marked "est." are our estimates. The [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) costs about ₹3,100 and serves many sensors.

| Part | Qty | About ₹ |
|---|---|---|
| **Solar case** | | **2,570** |
| Seeed XIAO nRF52840 **Sense** ([DigiKey India](https://www.digikey.in/en/products/detail/seeed-technology-co-ltd/102010469/16652896)). The plain XIAO has no motion sensor and will not work | 1 | 1,490 |
| Seeed Wio-SX1262 for XIAO, LoRa radio ([Evelta](https://evelta.com/wio-sx1262-lora-module-for-xiao-seeed-studio)) | 1 | 617 |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell) | 1 | 299 |
| JST plug and socket with wires, 2-pin ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 1 | 39 |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 1 | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 1 | 25 |
| 1N5819 Schottky diode ([Quartz Components](https://quartzcomponents.com/products/1n5819-shottky-barrier-diode)) | 1 | 3 |
| 1N4733A zener diode, 5.1 V 1 W ([pack of 5](https://www.electroncomponents.com/5V1-Zener-Diode-1W-IN4733)) | 1 | 15 |
| 1N4148 diode; resistors 47 Ω, 100 Ω, 4.7 kΩ, 15 kΩ 1%, 22 kΩ; 2 capacitors 100 nF | | 10 (est.) |
| **Battery leads and probe** | | **680** |
| Inline waterproof holder for a blade fuse ([pair, Probots](https://probots.co.in/waterproof-inline-medium-blade-fuse-holder-10-awg-wire-heavy-duty-40a-current-rating-for-automotive-solar-robotics.html)) | 2 | 274 |
| 1 A blade fuse, rated 32 V DC, from a known maker such as Littelfuse, and spares | 2 | 20 (est.) |
| 100 kΩ metal film resistor, 1%, half a watt | 2 | 5 (est.) |
| Ring lug to fit your battery's bolts; automotive wire and heat-shrink with glue | 2 | 60 (est.) |
| DS18B20 steel probe, 3 m cable ([Robocraze](https://robocraze.com/products/ds18b20-digital-temperature-sensor-probe-with-3m-waterproof-cable-7semi)) | 1 | 305 |
| Stainless steel hose clip to fit the pipe that you strap the probe to | 1 | 20 (est.) |
| **Cable and fixing** | | **440** |
| PG9 nylon cable gland with its nut, for 4 to 8 mm ([Flyrobo](https://www.flyrobo.in/pg9-waterproof-ip68-nylon-plastic-cable-gland-connector)): one in our mount, one in the canopy | 2 | 28 |
| Outdoor cable, 4 × 0.5 mm², round, 5 to 8 mm thick | 2 m | 80 (est.) |
| Junction box, IP65, with glands for four cables and a 4-way terminal | 1 | 170 (est.) |
| **M5 × 25 mm** socket head bolts, stainless A2-70, with 8 washers of 15 mm outside (M5, DIN 9021) and 4 self-locking nuts | 4 | 60 (est.) |
| Steel sleeves, 8 mm outside, 5.3 mm inside, **10.0 mm long, all four the same** | 4 | 100 (est.) |
| **Printing and assembly** | | **300 (est.)** |
| ASA filament, about 155 g; small screws as below; neutral-cure silicone, foam tape and soft foam that do not conduct, insulating tape, thin wire | | 300 |

- Check that a thin LoRa antenna for 865 MHz comes with the radio board. If not, add about ₹150 (est.).
- **Do not replace the blade fuses with small glass fuses.** Many are not made to break the current that a starter battery can deliver.
- Sellers say that the probe's PVC cable has to stay below 100 °C.

**Screws**, all stainless steel:

| Screw | Qty | For |
|---|---|---|
| **M2.5 × 14 mm** pan head | 3 | Tray to base. Do not use 10 mm here: they barely grip, and the boards could shift onto the battery |
| M2.5 × 10 mm pan head | 4 | Hood |
| M2.5 × 12 mm countersunk, with self-locking nuts | 4 | Sunshade to hood |
| M2.5 × 14 mm pan head | 4 | Mount to base, from below. Longer ones can come through beside the battery |

## Printing

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and by our check none needs supports. [The 3MF file](hardware/printed_parts_plates.3mf) holds everything, with the settings below. [The STEP file](hardware/generator_monitor.step) is there for changes in CAD, and [`hardware/source`](hardware/source) has the design in text form.

| File | Copies | Walls, infill | |
|---|---|---|---|
| `canopy_mount` | 1 | **6, 50%** | Carries the case and holds the cable's gland. Prints upside down |
| `base`, `sunshade` | 1 each | 4, 30% | The solar case, shared with other sensors. This base has an 8.5 mm cable hole, so do not take one from another sensor |
| `hood` | 1 | 4, 20% | |
| `tray` | 1 | 3, 40% | |
| `spacer_print_4` | 4 | solid | |
| `wire_sleeve` | 1 | solid | |

Use a 0.4 mm nozzle, 0.2 mm layers and **ASA for everything**. It stands the sun, and PLA or PETG can go soft on a hot canopy. Do not print the mount with fewer walls or less infill, and do not use one whose layers come apart.

## Wiring

There are two ways to build the unit: wire it by hand as shown here, or use the [circuit board](#circuit-board). The battery leads are the same for both. The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

### The battery leads

Make two, one for plus and one for minus, in this order:

**ring lug → fuse holder with a 1 A fuse → 100 kΩ resistor → wire to the junction box**

Keep the fuse and the resistor within 15 cm of the ring lug. Slide heat-shrink with glue over the resistor and both its joints, and a second, longer one over that. Mark the plus lead red.

- The fuse protects against a lead that is crushed or chafed next to the terminal, which could otherwise burn the generator down.
- The resistor lets less than 0.4 mA through, even if the wire after it touches the engine or the canopy.
- With both in **each** lead, neither end can short the battery, whichever way round it is.

**Never leave one out.** Leave the fuses out of their holders until the very end.

### First cut the D0 pin

This is for hand wiring only. Do it **before you join the XIAO and the radio board**. By Seeed's board files, the radio board has a 10 kΩ resistor from D0 to 3V3 and a button from D0 to GND. They would spoil the voltage reading.

1. Hold the XIAO with its USB socket at the top. D0 is the first pin on the left. Cut that one pin flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that pin out of it instead.
2. Solder the battery socket's lead to the BAT pads under the XIAO, because the radio board will cover them. Solder a wire to D0 on the XIAO itself.
3. Join the two boards. With no battery, no USB and nothing else on the D0 wire, measure between D0 and 3V3. **The meter must not show about 10 kΩ.** If it does, the pin still touches.

### Connections

| From | To |
|---|---|
| Panel + | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end |
| Heat switch, second leg | 1N4733A zener, striped end |
| 1N5819, striped end | XIAO 5V |
| 1N4733A zener, plain end | GND |
| Panel − | GND |
| Battery + and −, through the plug | XIAO BAT+ and BAT− pads |
| Cable **B+** | 22 kΩ, then the wire on D0 |
| 15 kΩ | Between B+ and GND |
| 1N4148 | Striped end to B+, plain end to GND |
| 100 nF | Between D0 and GND |
| D7 | 47 Ω, then cable **V** |
| 4.7 kΩ | Between D7 and D6 |
| D6 | 100 Ω, then cable **D** |
| 100 nF | Between V and GND |
| Cable **G** | GND |

In the junction box:

| Core of the cable | Joins |
|---|---|
| **B+** | The plus lead, after its fuse and resistor |
| **V** | The probe's red wire |
| **D** | The probe's yellow wire |
| **G** | The minus lead, after its fuse and resistor, **and** the probe's black wire |

Some probes use other wire colours, so check the seller's page. 14.33 V at the battery make 1 V at the pin. The radio board uses D1 to D5 and D8 to D10, so leave those free. Cover every joint with heat-shrink.

## Circuit board

The pictures of the board are [further up, beside the other pictures of the product](#how-it-fits-together).

The board replaces the wiring inside the case. **The fuses and the 100 kΩ resistors stay in the leads, at the battery's terminals.** The radio boards are the same bought ones, and the program does not change. The pictures of the radio boards are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it. This is version 0.1.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/generator_monitor_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**What is different from the hand wiring**

- The D0 pin does not have to be cut, because D0 is not joined to the LoRa board here.
- A transistor (AO3401A) is meant to keep a reversed battery away from the XIAO. Still check the polarity with a meter.
- A protection chip (USBLC6-2SC6) guards the probe's two wires against static and the spikes of the engine's wiring.
- The battery, panel, heat switch and cable have plugs of their own size or number of pins.

**Files**, all in [`hardware/pcb`](hardware/pcb):

| File | For |
|---|---|
| `generator_monitor.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Editing in KiCad 9 |
| [`fabrication/generator_monitor_gerbers.zip`](hardware/pcb/fabrication/generator_monitor_gerbers.zip) | The board maker |
| [`generator_monitor_parts_list.csv`](hardware/pcb/fabrication/generator_monitor_parts_list.csv), [`generator_monitor_placement.csv`](hardware/pcb/fabrication/generator_monitor_placement.csv) | Assembly. Whoever orders fills in the shop's part numbers and looks at each part's direction in the maker's preview |
| [`generator_monitor_schematic.pdf`](hardware/pcb/fabrication/generator_monitor_schematic.pdf), [`generator_monitor_assembly_drawing.pdf`](hardware/pcb/fabrication/generator_monitor_assembly_drawing.pdf) | Reviewing and building |
| `generator_monitor.step` | The board in 3D |
| `board.py`, `fit.json` | How the board was made and checked against the case |

**To order:** 2 layers, 1.6 mm thick, lead-free finish. The maker can fit the small parts. The plugs and the two radio boards are soldered by hand.

| Plug | Type | For |
|---|---|---|
| J1 BATTERY | JST PH, 2 pins | The LiPo battery inside the case. Its + and − are printed beside it. **Never the starter battery** |
| J2 SOLAR | JST XH, 2 pins | The panel |
| J3 HEAT SW | JST XH, 3 pins | The heat switch, on the two outer pins |
| J4 CABLE | JST XH, 4 pins | The cable: **B+, V, D, G** as printed |

**Putting it together**

1. Solder the small parts, or have the board maker do it, then the four sockets.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them to 2 mm or less.
3. Solder two 1 × 7 pin rows for the LoRa board, and plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Power it by USB first, without the battery and with nothing on J4, and load the program. Then unplug the USB, check the battery's polarity with a meter, and plug the battery in.

**In the case:** use no screws for the board, because the battery is right below.

1. **Cut every pin under the board to 2 mm or less.** Put insulating tape over the heads of the tray's three steel screws. Two of them lie right under the board, and a long pin that touches one could cause a short.
2. Lay the board on the tray on 2.5 mm thick foam tape that does not conduct. The wires come up through the opening in the corner that the board leaves free.
3. Stick a pad of soft foam that does not conduct, about 10 × 12 mm and 7 mm thick, on the flat top of the LoRa board. It goes between the two rows of pin tips, at the end away from the button. In our 3D model the gap from there to the hood's roof is 5.7 mm. Measure yours, and take foam that is 1 to 1.5 mm thicker than your gap.
4. Close the hood. It should touch the pad lightly and so keep the board down. On a shaking canopy this pad matters: without it the board can work loose.

**Not confirmed from a maker's drawing:** the height of the LoRa board's sockets (we took 8.5 mm) and the thickness of both radio boards (1.2 mm). Compare them with your parts before you order.

## Loading the firmware

The program loads from the Arduino IDE over USB-C, **before the leads go anywhere near a battery**. **On a hand-wired unit, cut the [D0 pin](#first-cut-the-d0-pin) before you join the boards. Always fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0** and **OneWire 2.3.8**. OneWire prints a "fallback mode" warning for this board, which is expected. The motion sensor needs no library.
3. Open `firmware/generator_monitor`, choose **Seeed XIAO nRF52840 Sense**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

> [!WARNING]
> **Never connect USB while the leads are on the starter battery.** That would join the generator's circuit to your computer's. Unplug the cable from J4, or take **both** fuses out, first.

## Assembly

On a hand-wired unit, first [cut the D0 pin](#first-cut-the-d0-pin). Load the firmware. **Do all of this on a table.** Finish all soldering before the LiPo battery goes into the case. If its plug is the wrong way round for yours, change it **one wire at a time**, so that the two bare ends can never touch.

1. Put the gland through the mount from below, with its nut in the pocket on top, and tighten it. Screw the mount to the base from below with four **M2.5 × 14 mm** screws, snug and no further.
2. Take the outer jacket off the last 120 mm of the 2 m cable. Push it up through the gland until the jacket ends just above the nut, and lead **only the four thin wires** through the base and up through the tray's corner opening. Tighten the gland's cap, and pull on the cable by hand: it must not slip.
3. Tape the battery to the base with the heat switch touching it. Screw the tray over them with **three M2.5 × 14 mm** screws. No wire may be pinched, or lie across the battery.
4. Join the four wires to B+, V, D and G, and write down which colour goes where.
5. Lay the circuit board on the tray [as described above](#circuit-board). For a hand-wired unit, lay the radio stack on 2.5 mm foam tape that does not conduct, and stick a pad of soft foam on it, 1 to 1.5 mm thicker than the gap to the hood's roof and clear of the sunshade's nuts. The XIAO must not be able to rattle, because it feels the engine.
6. Stick the LoRa antenna flat inside the hood's long wall **on the side away from the canopy**. Steel right behind it weakens the radio.
7. Screw the sunshade to the hood through the four spacers with the M2.5 × 12 mm screws and nuts. Bond in the panel, and seal its edge, the wire sleeve, the screws and the cable's hole in the base with neutral-cure silicone. Let it dry for a day.
8. Push the four steel sleeves into the mount's holes. Each has to stand level with the plastic or up to 0.2 mm proud on both sides. File the plastic if one is short: the bolts must press on steel.
9. Check the battery's + and − with a meter, plug it in, and close the hood with four M2.5 × 10 mm screws.
10. **Mark the loose end of the cable** with B+, V, D and G, and cover each bare end with tape on its own.

Do not use liquid thread lock anywhere on the case. It can crack ASA.

## Testing it on the table

Join the cable, the leads and the probe in the junction box. Use an adjustable bench supply with its current limit set to 0.1 A, and **not a battery**, on the ring lugs.

| Do this | It should |
|---|---|
| Set 12.8 V and put both fuses in | report about 12800 mV and the room's temperature |
| Set 11.8 V | report `alarm` after about 10 minutes. Go back to 12.8 V, and it ends |
| Set 25.6 V | report about 25600 mV, and no alarm |
| Take one fuse out | report `sensor_fault` after about 3 minutes. Put it back |
| Swap the two leads | do the same. Swap them back |
| Hold the case against a running washing machine or drill | report `running` within about a minute |
| Let it lie still | report not running within about a minute, with the minutes it ran |

**Set the scale once.** The parts' tolerances add up to about 3%, which is 0.4 V. That matters here, because a full and a weak battery are only half a volt apart. With 12.8 V on the leads, compare the monitor's reading with a good meter's. New `scale_per_mille` = old one × meter ÷ monitor. For example, 1000 × 12.80 ÷ 12.62 = 1014.

## Fitting it

> [!CAUTION]
> **A generator can start by itself at any moment,** when the mains fails or a timer runs. Its fan and belts take off fingers, its exhaust burns and its fumes kill. Its battery delivers hundreds of amps and gives off hydrogen, which explodes.
> **The generator's own technician fits this, with the owner's permission.** Ask the maker or dealer first if the generator is under warranty, because you drill its canopy.

**Choose the place**

- On the **outside** of the canopy, on a flat steel side wall, on the **air inlet's side**.
- At least 1 m from the exhaust pipe, the hot air outlet, the fuel filler and the tank's vent. The distance is our rule of thumb.
- Where the steel stays below 50 °C after an hour at full load. Measure it with a thermometer. Our battery must never pass 60 °C, and the sun adds to the engine's heat.
- Upright, with the panel facing the sky and in the sun, and not where people climb, lean or catch their clothes.
- Not on a door, unless the cable can follow it. Not over a wire, a fuel line, the radiator or the tank. **Look at the inside before you mark a hole.**

**Make it safe**

1. Tell whoever depends on the generator that it is out of use.
2. Switch the controller to OFF or STOP, press the emergency stop, and lock and tag the automatic transfer switch, so that nothing can start it.
3. Switch the battery charger off. Then take the lead off the starter battery's **minus** terminal first. Cover the terminals.
4. Let the engine cool. Air the canopy. Take off rings, watch and chains. Wear eye protection and gloves.

**Fit the case**

5. Use the mount as a template and mark four holes, 41 mm apart sideways and 23 mm up and down. Drill 5.5 mm, with a stop on the drill. Catch the chips: none may stay near the battery or the alternator. Drill a fifth hole for the canopy's gland, a hand's width below the mount.
6. Paint the bare edges against rust. If the canopy has foam inside, cut it away where the washers and nuts sit.
7. Bolt the mount on with four **M5 × 25 mm** bolts, a 15 mm washer on each side, and self-locking nuts inside. Tighten them evenly to about 4 Nm. Each bolt has to show at least one thread past its nut. Seal round the holes.
8. Lead the cable in a loop below its gland, so that rain drips off, and in through the gland in the canopy.

**Fit the inside**

9. Fix the junction box to a cool wall inside, away from the fan, the exhaust and the battery's top.
10. Strap the probe with the steel hose clip to a **metal** part that the cooling water warms, such as the neck where the upper hose joins the engine or radiator. On an air-cooled engine take a spot that the maker names for a temperature reading. Never on or beside the exhaust or the turbocharger, never on a rubber hose, and **do not open the cooling system**.
11. Tie all wires every 15 cm to fixed parts, well away from the belts, the fan, the exhaust, fuel lines and the starter's thick cables. Turn the fan by hand once: nothing may touch.
12. With **both 1 A fuses out**, measure the battery: no more than 15 V for a 12 V set or 30 V for a 24 V set. Fit our red ring lug to plus and our black one to minus. **The generator's thick cable stays directly on the terminal, and our small ring lug goes on top of it.** A small lug between them would get very hot when the engine cranks. Then put the generator's own minus lead back **last**, with our black lug on top.
13. For a 24 V set, use the two outer terminals and not the link between the batteries.
14. Put the two 1 A fuses in. Never pull or push them while the battery is being charged. Close the canopy.

**Try it with the technician**

15. Take tools and rags out, take the locks off, and start the generator. Everybody stays clear, with the canopy shut. Never run it in a closed room.
16. Within about a minute the receiver should show `running`, and the voltage should rise to 13.5 to 14.5 V, or 27 to 29 V.
17. Run it for an hour under load and note `temperature_c`. The probe sits outside, so it shows less than the engine's own gauge. Set `high_c` about 10 °C above what you see on a hot day.
18. Stop it. Within about a minute it should show not running. If not, see [`sensitivity`](#settings).
19. Put the controller back to AUTO, and tell people that the generator is back.

After the first week, and then at every service, check the four bolts, the hood's screws, the wires and the print. Replace a mount that has cracked, bent or turned chalky.

**To take it off:** make it safe as above, then take both 1 A fuses out before anything else.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) with its **current firmware**: versions from before 26 December 2026 do not know this product. The monitor gets its own card on the receiver's web page.
2. Open the card's settings and give it a name.
3. Read the generator's own hour counter, and set `offset` to it in whole hours. Set `service_hours` to the reading at which the next service is due.

It reports every 15 minutes, and within about a minute when the engine starts or stops or a warning, a fault or a service starts or ends:

| Name | Meaning |
|---|---|
| `running` | The engine runs |
| `run_time_min` | Minutes of this run, or of the last one |
| `run_hours_h` | All hours, with `offset` |
| `voltage_mv` | The starter battery in thousandths of a volt: 12800 is 12.8 V. For a 24 V set it is the whole set's |
| `temperature_c` | The probe on the engine |
| `temperature_2_c` | Inside our own case. It is only sent together with the probe's |
| `service_due` | The hours have reached `service_hours` |
| `alarm` | See [the list](#how-it-works) |
| `sensor_fault` | No sensible voltage, no answer from the probe, or none from the motion sensor. What is not known is left out |
| `battery_mv`, `charging`, `battery_low` | The monitor's **own** battery |

### Settings

| Setting | At first | What it does |
|---|---|---|
| `period_s` | 900 | Seconds between reports. News comes sooner |
| `sensitivity` | 7 | 1 to 10, where 10 feels the gentlest shaking. **Lower it** if wind, rain or a machine nearby gives a false `running`. **Raise it** if a running engine is missed. The first value is a guess, because we found no figures for canopies |
| `low_mv` | 12200 | Starter battery low at rest, for 12 V. For a 24 V set, still give the value for one 12 V battery |
| `alarm_delay_min` | 10 | How long low, or not charged, before it warns |
| `high_c` | 95 | Hot limit at the probe |
| `service_hours` | 250 | The hours at which the next service is due |
| `offset` | 0 | Hours that were on the generator before |
| `scale_per_mille` | 1000 | Corrects the voltage. See [Testing it](#testing-it-on-the-table) |

**Over USB, with both 1 A fuses out or the cable off J4:** connect the monitor and open the Arduino IDE's Serial Monitor at any speed, with line ending "New Line". Type `help` for the commands and `show` for the settings, for example `set service_hours 762`. Close the Serial Monitor and it starts again with them. After 15 minutes it starts again by itself.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The home receiver is not a LoRaWAN gateway. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there.

1. Connect the sensor by USB as [above](#settings) and type `show` to see its DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks. It gives the same names as the table above.
3. To pass readings on to Boodskap, follow the LoRaWAN steps in your Boodskap Space.

A sensor that has its keys can also be moved from the receiver's web page. If it cannot join in six tries, it comes back to the receiver by itself.

Settings can be changed with a downlink on port 1. The sensor takes it after its next reading.

| JSON, with the formatter | Bytes | What it does |
|---|---|---|
| `{"period_minutes": 30}` | `00 01 90 1C` | Minutes between reports, 1 to 720 |
| `{"service_hours": 500}` | `00 56 E8 07` | Next service at 500 hours |
| `{"offset": 1240}` | `00 05 B0 13` | 1,240 hours were on it before |
| `{"sensitivity": 8}` | `00 29 10` | Feels gentler shaking |
| `{"low_mv": 12000}` | `00 2A C0 BB 01` | Battery low below 12.0 V |
| `{"high_c": 100}` | `00 26 C8 01` | Hot above 100 °C |
| `{"alarm_delay_min": 20}` | `00 1A 28` | But only after 20 minutes |
| `{"scale_per_mille": 1004}` | `00 06 D8 0F` | Corrects the voltage by 0.4% |
| `{"link": "receiver"}` | `02` | Go back to the receiver |

The monitor keeps within 30 seconds of sending a day, which is The Things Network's fair use limit. On a slow link it therefore reports less often than you asked.

## Battery life

**These are estimates. Nothing has been measured.** The monitor should use about 5 to 8 mAh a day: half of it for feeling the shaking every 30 seconds, the rest for the radio, the probe and sleep. The 500 mAh cell would then last **about two months without any sun**. In direct sun the panel should refill a day's use within an hour. In deep shade, as under a roof, it may not keep up, so look at `battery_mv` in the first weeks.

It draws about 0.07 mA from a 12 V starter battery, through the measuring resistors. That is about 0.6 Ah in a year, far less than the battery loses by itself.

Below 3.55 V it reports only once an hour, but still at once when something changes. Below 3.3 V it no longer looks at anything, **sends nothing and counts no hours** until the sun has charged it. So look into it when the receiver has not heard from it for a while. To charge by USB, take the case indoors, with the leads off. The heat switch stops charging by the sun above 40 °C, but not charging by USB.

If the program hangs, a watchdog in the chip restarts it within 15 minutes.

## Limits and cautions

- **Not a safety device,** and not for explosive areas: see [the top of this page](#generator-monitor).
- **The voltage at rest is only a hint.** An old battery can show 12.6 V and still not crank. Test it under load at every service.
- **A charger that is always on** keeps the voltage high and hides a weak battery until the mains fails.
- **Shaking is not electricity.** The monitor does not know whether the generator gives power, or how much. A second machine on the same floor can look like a running engine.
- **The hours are close but not exact.** We expect them to be within about a minute for each start. The generator's own counter stays the official one.
- **The probe measures the outside** of a pipe. The engine can be hotter, and gets hot earlier. If the coolant is lost, the probe may even read *low*.
- **The canopy is steel.** It blocks radio on its side. Check the range before you drill: hold the closed unit in place and look at the receiver.
- **Rain.** The case sheds rain but is not sealed. No test for its rating was made. Do not wash the canopy there with a pressure washer.
- **Strength is only simulated,** for the mount printed in ASA at 60 °C with the settings above. Our goal was an estimated margin of 2, and 6 for the shaking:

| Load on the mount | Margin |
|---|---|
| Pushed down, 100 N (about 10 kg) | 8.2 |
| Pulled off the canopy, 100 N | 4.0 |
| Pushed from the side, 100 N | 3.7 |
| Tug on the cable, 200 N | **2.0, just the goal** |
| Steady pull that stands for shaking, 30 N | 13 |
| Its own weight for ten years | 18 |

  No print was tested. One with badly bonded layers can break at about 60% of these loads, so at less than our goal for a hard tug on the cable. Tie the cable down. **Years of shaking (fatigue), the case, the small screws, the bolts and the canopy's sheet were left out.** Do not lean on it or use it as a handle.
- **Battery.** Do not use a swollen, dented or unprotected cell.
- **Privacy.** Readings to the receiver are signed, so they cannot be forged without your key, but anybody in range can read them. LoRaWAN encrypts them.
- **Radio rules.** The link to the receiver uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the generator monitor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 275 x 255 x 125 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This design is free to take and improve. What we would do next:

**Test what is untested**

- Shaking on many canopies, running and still, to set `sensitivity` from real figures.
- The mount on a shaker table for the life of a generator, then loaded until it breaks. The bolts and screws after that.
- The voltage while cranking, with load dumps and with the leads swapped, on 12 V and 24 V.
- The probe's place on common engines against the engine's own gauge.
- Heat inside our case on a full-load day in May, rain, and radio range from behind the canopy.

**Improve**

- **Fuel.** Read the sender that is already in the tank, through an isolated input and with the maker's agreement. For plastic tanks, a non-contact capacitive sensor on the outside can show one level. A steel tank needs an ultrasonic sensor made for sticking on from below. All need a review for fuel vapour.
- Read the generator's own controller by Modbus or J1939, where it has one. Our [Modbus reader](https://github.com/boodskap/modbus-reader) is a start.
- Watch the dip of the voltage while cranking. It tells much more about a battery than the voltage at rest.
- Tell the alarms apart by a code, and learn each generator's own shaking.
- Isolate the battery input, so that USB can stay plugged in.
- Use a probe with a silicone or PTFE cable, and an M12 connector on the case. Mould the case with a seal (IP66 or better).
- Make one board with its own certified radio module, in place of the carrier board and the two bought ones. Give every unit its own radio key at the factory.

**Standards and approvals to look at** (a starting point: we have not checked the design against them)

| Subject | Where to look |
|---|---|
| Generators | ISO 8528 series, with part 9 about vibration, and CPCB's rules for generators in India |
| Emergency supplies | NFPA 110, and your state's electrical inspectorate |
| Spikes in vehicle and engine wiring | ISO 7637-2, ISO 16750-2 |
| Vibration tests | IEC 60068-2-6, IEC 60068-2-64 |
| Safety and EMC of measuring equipment | IEC 61010-1, IEC 61326-1, EN 301 489 |
| Explosive areas | IEC 60079 series, ATEX in Europe, PESO in India |
| Water and dust | IEC 60529 (IP rating) |
| Radio | Equipment type approval from the WPC wing in India, EN 300 220 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Materials and waste | RoHS, India's e-waste and battery waste rules |
| Connected products | IEC 62443 for plants, ETSI EN 303 645, LoRaWAN certification by the LoRa Alliance |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/generator_monitor`](firmware/generator_monitor) | The program. `generator_monitor.ino` and `generator_logic.h` are about the generator, `vibration.h` and `shake_math.h` about the motion sensor. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model, and the [circuit board](hardware/pcb) |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib) (MIT) and OneWire, which has its own free license.

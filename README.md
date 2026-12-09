# Automated-Fitness-Rep-Counter
![KiCad 3D render of the pull-up counter PCB with the ESP32-C3 and GY-521 installed](Images/Board%20Top%20Corner%20View.png)

A pull-up counter designed around an ESP32-C3 and a GY-521 MPU6050. I designed a four-layer carrier PCB in KiCad and wrote Arduino firmware that uses forearm acceleration to count complete pull-ups. 

I've been a "gym rat" for about 4 years now, and I wanted to build something that bridges my passion for hardware and working out.

The board is designed to run from USB-C when plugged in and from a single-cell LiPo when unplugged.
## Hardware design

| Block | Part | Role |
| --- | --- | --- |
| [USB-C input](Images/USB%20C%20input%20sch.png) | GCT USB4105 series (J3) | Brings in 5 V bus power and routes USB 2.0 data to the ESP32-C3. |
| [LiPo charger](Images/Li-Po%20charger%20sch.png) | MCP73831-2-OT (U3) | Charges the single-cell LiPo from USB power at a nominal 75 mA. |
| [Battery connection](Images/Li-Po%20charger%20sch.png) | JST B2B-PH-K (J2), 501525 150 mAh LiPo | Connects the 3.7 V nominal battery to the charger and boost converter. |
| [5 V boost converter](Images/5V%20boost%20converter%20sch.png) | TPS61022 (U1) | Generates a 5 V rail from the battery. |
| [Power multiplexer](Images/priority%20selector%20sch.png) | TPS2116DRL (U5) | Selects USB power or the boosted battery rail for the system. |
| [Microcontroller](Images/ESP32-C3%20sch.png) | ESP32-C3-12F 26-pin development board (U2) | Runs the rep-counting firmware and reads the sensor over I²C. |
| [Motion sensor](Images/mpu6050%20sch.png) | GY-521 breakout with MPU6050 (U4) | Measures motion on the forearm. I²C uses GPIO5 for SDA and GPIO4 for SCL. |

The [bill of materials](BOM.csv) lists the board components grouped by value and footprint. J2 is the board-side connector for the separate LiPo pack.

### Design choices

- **ESP32-C3 development board** — I chose it for its I²C connection to the IMU, native USB Serial/JTAG for the carrier’s USB-C data connection, and onboard regulation from the 5 V input. [Espressif USB Serial/JTAG documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/jtag-debugging/configure-builtin-jtag.html)
- **GY-521 MPU6050** — The breakout gives the ESP32-C3 a three-axis accelerometer and gyroscope over one I²C connection. The current firmware uses Y-axis acceleration to detect the start, braking, and pauses of a forearm-mounted pull-up. The gyroscope is available if a later version needs to account for forearm rotation. [MPU6050 overview](https://learn.adafruit.com/mpu6050-6-dof-accelerometer-and-gyro/overview)
- **TPS61022 boost converter** — The single-cell LiPo is rated at 3.7 V nominal. I added the boost converter so the battery can supply the 5 V rail used by the ESP32-C3 development board’s power input.
- **TPS2116 power multiplexer** — Both USB VBUS and the boost converter can supply 5 V. The mux keeps these sources separate and feeds the system from USB when plugged in, leaving USB available to feed the charger as well. When USB is unplugged, the mux selects the boosted battery supply.

**Estimated battery runtime:** The 150 mAh LiPo would last about **1.5 hours per charge** at an assumed average battery draw of **100 mA**. Actual runtime has yet to be measured.

## PCB layout

| Front copper | Inner layer 1 | Inner layer 2 | Back copper |
| --- | --- | --- | --- |
| [F.Cu](Images/layers/F.Cu.svg) | [In1.Cu](Images/layers/In1.Cu.svg) | [In2.Cu](Images/layers/In2.Cu.svg) | [B.Cu](Images/layers/B.Cu.svg) |

The **68.9 × 42.6 mm** carrier has **24 top-side component footprints** and **37 through vias**, including **13 GND vias**. Signals route on F.Cu and B.Cu, and both inner layers have GND pours.

The ESP32-C3 and GY-521 mount on through-hole headers, with custom footprints and STEP models for both modules. The carrier is intended to be worn on the forearm with the IMU held in a fixed orientation. A strap or enclosure would secure the assembly, since the carrier layout has no dedicated mounting holes. The USB-C connector also uses a custom footprint.

[Top view](Images/Board%20Top%20View.png) · [Bottom view](Images/Board%20Bottom%20View.png) · [KiCad project](kicad/rep-counter.kicad_pro)

### USB differential impedance

I routed USB D+ and D− on **F.Cu** with **In1.Cu** as the ground reference. KiCad’s coupled microstrip calculator estimated **93.65 Ω differential impedance** for the nominal geometry: **0.20 mm** trace width, **0.25 mm** edge-to-edge gap, **0.035 mm** copper thickness, and **0.0994 mm** of FR-4 prepreg between the traces and the ground plane (relative permittivity **4.1**). That is about **4% above** the nominal **90 Ω** USB 2.0 target.

The estimate applies to the uniform coupled portion of the pair. Local geometry changes near the pads, and the impedance has not been measured on a fabricated board. [TI USB 2.0 board layout guidelines](https://www.ti.com/lit/an/swca124/swca124.pdf)

## How the firmware counts a rep

The [Arduino sketch](firmware/repcounting/repcounting.ino) samples acceleration on the sensor’s Y axis every 20 ms. A state machine looks for six events in order:

1. The pull starts.
2. The upward motion slows near the top.
3. The sensor detects a brief pause at the top.
4. The descent starts.
5. The downward motion slows near the bottom.
6. The sensor detects a return to a dead hang and increments the count.

Each pause requires five consecutive samples within the resting acceleration band. If the sequence takes five seconds or longer, the state machine resets. The current count is printed to the serial monitor at 115200 baud.

## Open the project

- **Hardware design** — Open `kicad/rep-counter.kicad_pro` in KiCad 10. The custom symbol and footprint libraries are included in `kicad/`. Keep the `3D Models/` folder alongside `kicad/` so the board can find the models.
- **Firmware** — Open `firmware/repcounting/repcounting.ino` in Arduino IDE. Select the ESP32-C3 target and install the Adafruit MPU6050 library and its dependencies.
- **Simulation** — [Open the Wokwi project](https://wokwi.com/projects/482766533489761281).

### Try it on a breadboard

Use an ESP32-C3 development board and a GY-521 breakout. Connect the four pins below, then plug the ESP32-C3 into your computer over USB and upload the sketch.

| ESP32-C3 | GY-521 |
| --- | --- |
| 3V3 | VCC |
| GND | GND |
| GPIO5 | SDA |
| GPIO4 | SCL |

## Project status

The schematic, PCB layout, 3D renders, and rep-counting firmware are included. The PCB has not been fabricated. The acceleration thresholds still need validation with real pull-up data from a forearm-mounted sensor.

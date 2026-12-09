# Automated-Fitness-Rep-Counter

<p align="center">
  <img src="Images/Board%20Top%20Corner%20View.png" alt="Angled KiCad render of the pull-up counter PCB" width="100%">
</p>

A pull-up counter designed around an ESP32-C3 and a GY-521 MPU6050. I designed a four-layer carrier PCB in KiCad and wrote Arduino firmware that uses forearm acceleration to count complete pull-ups.

I've been a "gym rat" for about 4 years now, and I wanted to build something that bridges my passion for hardware and working out.

The board is designed to run from USB-C when plugged in and from a single-cell LiPo when unplugged.

## Contents

- [Hardware](#hardware)
- [The board](#the-board)
- [PCB layers](#pcb-layers)
- [Schematic](#schematic)
- [Firmware](#firmware)
- [Try it on a breadboard](#try-it-on-a-breadboard)
- [Project status](#project-status)

## Hardware

| Block | Part | Role |
| --- | --- | --- |
| Microcontroller | ESP32-C3-12F 26-pin development board (U2) | Runs the rep-counting firmware and reads the motion sensor over I²C. |
| Motion sensor | GY-521 breakout with MPU6050 (U4) | Measures acceleration and rotation on the forearm. |
| USB-C input | GCT USB4105 series (J3) | Supplies 5 V bus power and routes USB 2.0 data to the ESP32-C3. |
| LiPo charger | MCP73831-2-OT (U3) | Charges the single-cell LiPo from USB at a nominal 75 mA. |
| Battery connection | JST B2B-PH-K (J2), 501525 150 mAh LiPo | Connects the battery to the charger and boost converter. |
| 5 V boost converter | TPS61022 (U1) | Generates a 5 V supply from the battery. |
| Power multiplexer | TPS2116DRL (U5) | Selects USB power or the boosted battery supply. |

[Bill of materials (CSV)](kicad/BOM.csv)

### Why these parts

- **ESP32-C3 development board** — The board provides I²C for the sensor and onboard regulation from the 5 V input. The ESP32-C3’s native USB Serial/JTAG connects to the carrier’s USB-C data lines. [Espressif documentation](https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-guides/jtag-debugging/configure-builtin-jtag.html)
- **GY-521 MPU6050** — One I²C connection gives the firmware access to a three-axis accelerometer and gyroscope. The current sketch counts reps using Y-axis acceleration. The gyro is available for future rotation tracking. [MPU6050 overview](https://learn.adafruit.com/mpu6050-6-dof-accelerometer-and-gyro/overview)
- **TPS61022 boost converter** — A single LiPo cell is rated at 3.7 V nominal. The converter supplies the 5 V used by the ESP32-C3 development board’s power input.
- **TPS2116 power multiplexer** — The mux gives USB priority while plugged in, allowing USB to supply both the system and the charger. Unplugging USB switches the system to the boosted battery supply.

**Battery runtime estimate** — A 150 mAh pack gives approximately **1.5 hours** at an assumed **100 mA average battery-side draw**. Actual runtime has yet to be measured.

## The board

The **68.9 × 42.6 mm** carrier has **24 top-side component footprints** and **37 through vias**, including **13 GND vias**. The ESP32-C3 and GY-521 mount through headers on the carrier. A forearm strap or enclosure would hold the IMU in a fixed orientation.

<p align="center">
  <img src="Images/Board%20Top%20View.png" alt="Top view of the populated carrier board" width="49%">
  <img src="Images/Board%20Bottom%20View.png" alt="Bottom view of the carrier board" width="49%">
</p>

[KiCad project](kicad/rep-counter.kicad_pro) · [STEP models](3D%20Models)

## PCB layers

<table width="100%">
  <tr>
    <td width="50%" align="center">
      <img src="Images/layers/F.Cu.svg" alt="Front copper layer" width="100%"><br>
      <b>F.Cu · Front copper</b><br>Component pads and most signal routing, including USB.
    </td>
    <td width="50%" align="center">
      <img src="Images/layers/In1.Cu.svg" alt="First inner copper layer" width="100%"><br>
      <b>In1.Cu · Inner copper 1</b><br>GND pour and the USB pair’s reference plane.
    </td>
  </tr>
  <tr>
    <td width="50%" align="center">
      <img src="Images/layers/In2.Cu.svg" alt="Second inner copper layer" width="100%"><br>
      <b>In2.Cu · Inner copper 2</b><br>Second inner GND pour.
    </td>
    <td width="50%" align="center">
      <img src="Images/layers/B.Cu.svg" alt="Back copper layer" width="100%"><br>
      <b>B.Cu · Back copper</b><br>Additional routing and a GND pour.
    </td>
  </tr>
</table>

### USB differential impedance

I routed D+ and D− on F.Cu over the In1.Cu reference plane. KiCad’s coupled microstrip calculator estimated **93.65 Ω** against a nominal **90 Ω** USB 2.0 target. The model used **0.20 mm** traces, a **0.25 mm** edge-to-edge gap, **0.035 mm** copper, and **0.0994 mm** of FR-4 prepreg with a relative permittivity of **4.1**. The estimate represents the uniform coupled section of the route. It has yet to be measured on a fabricated board. [TI USB 2.0 layout guidelines](https://www.ti.com/lit/an/swca124/swca124.pdf)

## Schematic

![Complete pull-up counter schematic showing the USB-C input, LiPo charger, boost converter, power mux, ESP32-C3, and GY-521](Images/Pull-Up-Counter-Schematic.png)

## Firmware

The [Arduino sketch](firmware/repcounting/repcounting.ino) samples Y-axis acceleration every **20 ms**. A state machine detects the pull, braking near the top, a top pause, the descent, braking near the bottom, and a return to a dead hang. It increments the count after that sequence completes.

Each pause requires five consecutive readings in the resting band. The state resets after five seconds, and the count is printed to the serial monitor at **115200 baud**.

[Wokwi project](https://wokwi.com/projects/482766533489761281)

## Try it on a breadboard

Connect an ESP32-C3 development board to a GY-521 breakout as shown. Select the ESP32-C3 target in Arduino IDE, install the Adafruit MPU6050 library and its dependencies, then upload the sketch over USB.

| ESP32-C3 | GY-521 |
| --- | --- |
| 3V3 | VCC |
| GND | GND |
| GPIO5 | SDA |
| GPIO4 | SCL |

## Project status

The schematic, PCB layout, 3D renders, and rep-counting firmware are included. The PCB has not been fabricated. The acceleration thresholds still need validation with real pull-up data from a forearm-mounted sensor.

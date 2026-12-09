# OpenPad

OpenPad is a touchscreen smart-home control panel built around an Orange Pi Zero 3W and a 7-inch QLED display. The aim is to bring home-control interfaces, sensors, wireless connectivity and local device control into one custom-built unit.

This repository contains the KiCad electronics design, PCB layout, mechanical STEP files and design assets.

## Project renders

<p align="center">
  <img src="IMAGES/HOME-IMAGE.png" alt="OpenPad main render" width="100%">
</p>

<p align="center">
  <img src="IMAGES/FRONT.png" alt="OpenPad front render" width="100%">
</p>

## Enclosure breakdown

The following views show the component layout and the enclosure layers, from the component view through the front and internal layers.

<p align="center">
  <img src="IMAGES/1.png" alt="OpenPad component layout" width="100%">
</p>

<p align="center">
  <img src="IMAGES/2.png" alt="OpenPad front layer" width="100%">
</p>

<p align="center">
  <img src="IMAGES/3.png" alt="OpenPad layer 2" width="100%">
</p>

<p align="center">
  <img src="IMAGES/4.png" alt="OpenPad layer 3" width="100%">
</p>

<p align="center">
  <img src="IMAGES/5.png" alt="OpenPad layer 4" width="100%">
</p>

## PCB renders

The control board uses a four-layer stack-up.

<p align="center">
  <img src="IMAGES/PCB-RENDER-F.png" alt="OpenPad PCB front side" width="100%">
</p>

<p align="center">
  <img src="IMAGES/PCB-RENDER-B.png" alt="OpenPad PCB back side" width="100%">
</p>

## Why I started OpenPad

I wanted to build a smart-home control panel that I could shape around the way I use my home, instead of being limited to the features and integrations of a ready-made device.

OpenPad is also a way to work through the complete process of building an embedded product: planning the hardware, designing the schematics and PCB, integrating sensors and radios, designing the enclosure, and bringing the system together around a touchscreen interface.

The goal is to have one place for home controls, environmental information, presence sensing, audio and device communication, while keeping the hardware modular enough to change as the project develops.

## Hardware

### Main platform
- Orange Pi Zero 3W
- Waveshare 7-inch 1024 × 600 capacitive-touch QLED display

### Control board
- USB 2.0 hub using the USB2517
- USB-A and USB-C connectivity
- USB port power switching and USB data switching
- Power regulation and board-level power distribution

### Audio
- MAX98357A I²S amplifier circuits
- Four-microphone array interface
- Speaker outputs

### Sensors and connectivity
- SHT45 temperature and humidity sensor
- SGP41 air-quality sensor
- HLK-LD2450 mmWave presence sensor interface
- PN7160 NFC controller
- CC2652P-based Zigbee module
- CC1101 sub-GHz radio interface

### Other I/O
- Infrared transmit and receive circuit
- WS2812B-compatible ambient LED strip interface

The schematics and component choices are still being developed. Check the current KiCad files for the latest implementation details.

## Assembly guide

1. Confirm the schematic and PCB revisions match; run ERC and DRC before fabrication.
2. Generate Gerbers, drill files, BOM and placement data, then verify footprints and part numbers.
3. Inspect the fabricated PCB for damage, shorts, plating issues and correct dimensions.
4. Assemble SMD parts first, followed by through-hole components and connectors; inspect solder joints and polarity.
5. Before connecting modules, check rail-to-ground resistance and connector pinouts, then bring up the power section with a current-limited bench supply.
6. Connect the Orange Pi, display and peripherals one at a time, test each subsystem, and complete a final fit and power-on check.

## Project status

OpenPad is a work in progress. The electronics, PCB layout and enclosure are being developed alongside each other. A schematic or footprint in the repository should not be treated as production-verified until it has been checked against the relevant datasheet, assembled and tested.

Before ordering a PCB, check the latest design for ERC/DRC issues, footprint orientation, connector pinout, clearances, power limits and component availability.

## License

No license is currently included. Contact the repository owner before reusing or redistributing the design.

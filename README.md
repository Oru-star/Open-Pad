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

## Bill of Materials

The table below is a simplified view of the control-board BOM. Repeated parts are grouped together, with their reference designators listed in the first column.

**81 grouped BOM lines · 202 total units**

### External hardware

| Reference | Qty. | Component / value |
|---|---:|---|
| `SPK-1 to SPK-4` | 4 | FT5030DS0820 — 8 Ω, 2 W speaker |
| `SBC-1` | 1 | Orange Pi Zero 3W — 4 GB LPDDR5, Allwinner A733 |
| `MIC-ARRAY-1` | 1 | Waveshare microphone array — exact model to confirm |
| `BAT-1 to BAT-8` | 8 | 21700 Li-ion cell, 5000 mAh, flat-top |

### Semiconductors and ICs

| Reference | Qty. | Component / value |
|---|---:|---|
| `D1,D2` | 2 | LED |
| `IR1,IR2,IR3,IR4,IR5,IR6,IR7,IR8` | 8 | TSAL6200 |
| `Q1` | 1 | AO3400A |
| `U1` | 1 | SHT45-AD1B-R2 |
| `U2` | 1 | SGP41-D-R4 |
| `U3` | 1 | MP2155GQ-P |
| `U4` | 1 | PN7160A1HN/C100 |
| `U5` | 1 | RF-BM-2652P2I |
| `U6` | 1 | 74AHCT125 |
| `U7` | 1 | USB2517-JZX |
| `U8` | 1 | AT24C02BS(GMIC) |
| `U9,U12,U13,U14` | 4 | MIC2026A-1YM |
| `U10,U11` | 2 | USBLC6-2SC6 |
| `U15,U16,U17,U18` | 4 | MAX98357A |
| `U19` | 1 | TSMP98000 |
| `U20` | 1 | TS3USB221ARSER |
| `DISPLAY-1` | 1 | Waveshare 7-inch QLED 1024×600 capacitive touch display |
| `UPS-1` | 1 | Waveshare UPS HAT (E) — 4×21700, 5 V / 6 A |

### Connectors, switches and test points

| Reference | Qty. | Component / value |
|---|---:|---|
| `J1` | 1 | Conn_01x04 |
| `J2` | 1 | Conn_Coaxial_Small |
| `J3` | 1 | Ups-hat-female |
| `J3(ORANGE-PI-ZERO-3W)1` | 1 | Orange Pi Zero 3W - 40-Pin GPIO |
| `J4` | 1 | Debug pads |
| `J5` | 1 | ZIGBEE_UART |
| `J6` | 1 | Conn_01x03 |
| `J7` | 1 | Conn_01x06_Pin |
| `J8,J9` | 2 | USB_C_Receptacle_USB2.0_16P |
| `J10,J11,J12,J13,J14` | 5 | USB_A |
| `J15,J16,J17,J18` | 4 | Conn_01x02_Pin |
| `J19,J20` | 2 | Conn_01x04_Pin |
| `J21` | 1 | Conn_01x05 |
| `SW1` | 1 | SW_Push |
| `SW2` | 1 | SW_DPST |

### Capacitors

| Reference | Qty. | Component / value |
|---|---:|---|
| `C1,C5,C12,C28,C33,C36,C71,C73,C75,C76` | 10 | 100nF |
| `C2,C3,C7,C57,C58,C59,C60,C61,C74` | 9 | 1uF |
| `C4,C6` | 2 | 4.7uF |
| `C8,C9,C10,C11` | 4 | 2.2uF |
| `C13,C14` | 2 | 750pF |
| `C15,C18` | 2 | 1000pF |
| `C16` | 1 | 58pF |
| `C17,C19,C20,C21,C22` | 5 | 68pF |
| `C23,C24` | 2 | 39pF |
| `C25,C26` | 2 | 10pf |
| `C27,C72` | 2 | 100uF |
| `C29,C30` | 2 | 22uF |
| `C31,C35` | 2 | 10uF |
| `C32` | 1 | 32uF |
| `C34,C38,C39,C40,C41,C42,C43,C44,C47,C48,C50,C51,C53,C56,C62,C63,C64,C65` | 18 | 0.1uF |
| `C37` | 1 | 1000uF |
| `C45,C46,C49,C52` | 4 | 1.0uF |
| `C54,C55` | 2 | 33pF |
| `C66,C67,C68,C69` | 4 | 10uF |
| `C70` | 1 | 4.7uF |

### Resistors

| Reference | Qty. | Component / value |
|---|---:|---|
| `R1` | 1 | 4.7R |
| `R2,R3,R4,R24,R28,R31,R32,R37,R48` | 9 | 10K |
| `R5,R6` | 2 | 2.2K |
| `R7,R8` | 2 | 0R |
| `R9,R10` | 2 | 2.7 |
| `R11` | 1 | 820K |
| `R12` | 1 | 143K |
| `R13,R14,R21` | 3 | 330 |
| `R15,R16,R22,R23,R33` | 5 | 100K |
| `R17` | 1 | 1Meg |
| `R18,R19` | 2 | 10k |
| `R20` | 1 | 12K |
| `R25` | 1 | 1K |
| `R26,R27,R29,R30` | 4 | 56K |
| `R34` | 1 | 4.7K |
| `R35,R36` | 2 | 100 |
| `R38,R39,R40,R41,R42,R43,R44,R45` | 8 | 43R |
| `R46,R47` | 2 | 50R |

### Inductors and filters

| Reference | Qty. | Component / value |
|---|---:|---|
| `L1,L2` | 2 | 160nH |
| `L3` | 1 | PNLS4030-3R3 |
| `T1` | 1 | DXW21BN2511NL |
| `TP1` | 1 | TestPoint |

### Crystals

| Reference | Qty. | Component / value |
|---|---:|---|
| `X1` | 1 | XRCGB27M120F3M10R0_C338245(27.12MHz) |
| `Y1` | 1 | 24.000MHz |

The simplified table omits package details and supplier links to keep it readable. Use the separate `OpenPad_FINAL_BOM.csv` for footprints, manufacturer/part fields, purchase links and the available price entries. The currently priced entries total ₹27,420.30; this is a priced subtotal, not the complete project cost, because several BOM lines still have no price.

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

# OpenPad

OpenPad is a touchscreen smart-home control panel built around an Orange Pi Zero 3W and a 7-inch QLED display. The aim is to bring home-control interfaces, sensors, wireless connectivity and local device control into one custom-built unit.

This repository contains the KiCad electronics design, PCB layout, mechanical STEP files and design assets.

## Project renders

The renders below show the assembled OpenPad design, the enclosure layers and the control PCB.

![OpenPad home render](IMAGES/HOME-IMAGE.png)

![OpenPad front render](IMAGES/FRONT.png)

## Enclosure and layer breakdown

The following views show the component arrangement and the enclosure layers in sequence.

| View | Image |
|---|---|
| Components | ![Component view](IMAGES/1.png) |
| Front layer | ![Front layer](IMAGES/2.png) |
| Layer 3 | ![Layer 3](IMAGES/3.png) |
| Layer 4 | ![Layer 4](IMAGES/4.png) |
| Layer 5 | ![Layer 5](IMAGES/5.png) |

## PCB renders

| Front side | Back side |
|---|---|
| ![PCB front render](IMAGES/PCB-RENDER-F.png) | ![PCB back render](IMAGES/PCB-RENDER-B.png) |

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

## Repository structure

```text
Open-Pad/
├── IMAGES/
│   ├── HOME-IMAGE.png
│   ├── FRONT.png
│   ├── 1.png – 5.png
│   ├── PCB-RENDER-F.png
│   └── PCB-RENDER-B.png
├── Assets/
│   ├── 7HP-CAPQLED-3D-Drawing/
│   └── ws2812-144-led-m-1.snapshot.1/
├── CAD-MODELS/
│   ├── BASE.step
│   ├── LED.step
│   └── TOP.step
├── Pcb/
│   ├── Nfc.pretty/
│   └── Openpad-control module/
│       ├── Openpad-control module.kicad_pro
│       ├── Openpad-control module.kicad_sch
│       ├── Openpad-control module.kicad_pcb
│       ├── Power.kicad_sch
│       ├── Usb-hub.kicad_sch
│       ├── USB-C-PORTS.kicad_sch
│       ├── NFC.kicad_sch
│       ├── Mic-Speaker.kicad_sch
│       ├── IR.kicad_sch
│       ├── LED_AMBIENT.kicad_sch
│       └── untitled.kicad_sch
└── Openpad-control module.pdf
```

## Opening the KiCad project

1. Install KiCad.
2. Clone or download this repository.
3. Open `Pcb/Openpad-control module/Openpad-control module.kicad_pro`.
4. Check the symbol and footprint library tables if KiCad reports missing libraries.
5. Review the schematic and PCB together before editing or manufacturing.

The project includes a custom NFC footprint library at `Pcb/Nfc.pretty/`.

## Mechanical design

The `CAD-MODELS/` directory contains STEP models for the enclosure parts. Display and LED reference assets are stored in `Assets/`.

## Assembly guide

This is a general build sequence for the current hardware design. Check the latest schematics, PCB and component datasheets before assembly. The board and its subsystems are still under development, so connector pinouts, component choices and power requirements must be confirmed against the revision being built.

### 1. Prepare the files and parts

1. Open the KiCad project and confirm that the schematic and PCB are the same revision.
2. Run Electrical Rules Checker (ERC) on the schematics and Design Rules Checker (DRC) on the PCB. Resolve outstanding issues before fabrication.
3. Generate the Gerber files, drill files and fabrication notes from the PCB layout.
4. Generate the BOM and, if the board will be assembled by a manufacturer, the component placement file.
5. Check every orderable part against its manufacturer datasheet. In particular, confirm package, pinout, voltage rating, polarity and thermal requirements.

### 2. Fabricate and inspect the PCB

The current PCB file defines a four-copper-layer board. Use the stack-up and dimensions from the released board files when requesting fabrication.

When the boards arrive:

- Check the board outline, mounting holes and connector openings.
- Inspect solder mask, exposed copper, vias and plated holes.
- Check for visible shorts, scratches or fabrication damage.
- Confirm that the board revision matches the BOM and assembly files.

### 3. Assemble the control board

1. Apply solder paste using the matching stencil, if using stencil assembly.
2. Place and solder the SMD components according to the BOM and placement data.
3. Pay close attention to IC pin-1 indicators, diode and LED polarity, electrolytic capacitor polarity, and connector orientation.
4. Solder through-hole parts and larger connectors after the SMD assembly where that makes access easier.
5. Clean the board using a process suitable for the components and PCB materials.

Do not rely on visual alignment alone for fine-pitch ICs. Inspect solder joints under magnification and check for bridges, insufficient solder and lifted pads.

### 4. Inspect before applying power

- Check resistance between each main power rail and ground for unexpected shorts.
- Verify the orientation and value of polarized parts.
- Check connector pin numbering against the schematic.
- Confirm that the power input and regulator sections match the intended supply arrangement.
- Check for solder bridges around fine-pitch ICs, USB connectors and power components.

### 5. Bring up the power section first

1. Keep the Orange Pi, display and external modules disconnected for the first power-up.
2. Use a suitable current-limited bench supply at the input specified by the current power schematic.
3. Check the input and regulated rails against the schematic and the relevant IC datasheets.
4. Watch for unexpected current draw, heating, noise or voltage instability.
5. Switch off immediately if a rail is incorrect or a component heats unexpectedly. Find the fault before continuing.

Do not connect the SBC or other modules until the required supply rails and connector polarities have been verified.

### 6. Connect the main modules

With power removed, connect the modules one at a time. Follow the connector pinout and interface definitions in the schematics.

A practical order is:

1. Orange Pi Zero 3W and its power connection.
2. Display and capacitive-touch connection.
3. USB hub and downstream USB ports.
4. Sensor and presence-detection modules.
5. NFC and wireless communication modules.
6. Microphone and speaker circuits.
7. IR transmitter/receiver and ambient LED strip.

Power down before changing wiring. Do not hot-plug a module unless its interface and power circuit are specifically designed to support it.

### 7. Test each subsystem

Test one function at a time and record the results.

- **Display:** Confirm image output, resolution and touch input.
- **USB:** Confirm that the hub enumerates correctly and check each downstream port.
- **Sensors:** Confirm communication with the SHT45 and SGP41 and check the presence-sensor interface.
- **NFC:** Check PN7160 communication and validate antenna operation.
- **Wireless:** Verify the Zigbee and CC1101 interfaces with their intended software.
- **Audio:** Check microphone input and each speaker channel at low volume before increasing the level.
- **IR:** Confirm reception and transmission with a known compatible device.
- **Ambient lighting:** Test the LED data signal and power delivery.

If a subsystem fails, isolate it and check its supply, ground, connector orientation and signal lines before changing components.

### 8. Fit the enclosure

Use the STEP models in `CAD-MODELS/` and the reference assets in `Assets/` to check the mechanical fit.

Before final assembly:

- Test-fit the PCB, display, speakers and connectors.
- Check mounting-hole alignment and clearance around components.
- Make sure no enclosure part presses against solder joints or exposed conductors.
- Provide suitable strain relief for external cables.
- Check that the enclosure does not obstruct ventilation or access to connectors.

Complete a final power-on and functional test before closing the enclosure.

## Project status

OpenPad is a work in progress. The electronics, PCB layout and enclosure are being developed alongside each other. A schematic or footprint in the repository should not be treated as production-verified until it has been checked against the relevant datasheet, assembled and tested.

Before ordering a PCB, check the latest design for ERC/DRC issues, footprint orientation, connector pinout, clearances, power limits and component availability.

## License

No license is currently included. Contact the repository owner before reusing or redistributing the design.

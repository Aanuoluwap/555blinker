# 555 Blinker & ESP32 Projects

This repository contains electronics design projects created using KiCad.

## Projects

### 1. 555 Blinker (Root)

![555 Blinker 3D View](images/555_blinker_3d_view.png)

A classic Astable Multivibrator circuit using the NE555 timer IC.

**Components:**
- **U1**: NE555D (SOIC-8)
- **R1**: 1kΩ Resistor (1206)
- **R2**: 68kΩ Resistor (1206)
- **R3**: 8.2kΩ Resistor (1206)
- **C2**: 10µF 16 V Tantalum Capacitor (EIA-3216-18)
- **C3**: 10nF on the control pin (0805)
- **C4**: 100nF supply decoupling beside U1 pin 8 (0805)
- **D1**: LED (1206)
- **J1**: 1x02 Pin Header (2.54mm), pin 1 = 5 to 12 V, pin 2 = GND

**Function:**
The circuit is configured as an astable multivibrator, flashing the LED (D1). The frequency is set by R2, R3 and C2:

`f = 1.44 / ((R3 + 2 × R2) × C2) = 1.44 / ((8.2k + 136k) × 10µF) ≈ 1.0 Hz`, on for about 53% of each cycle.

### 2. ESP32 Sensor Board (Rev B)

![ESP32 sensor board 3D view](images/esp32_sensor_board_3d_view.png)

*KiCad has no 3D model for the USB-C connector (J2) or the sensor (U3), so only their pads show.*

Located in `esp32-sensor-board/`.

A compact 2-layer ESP32 temperature & humidity sensor board (55.3 × 34.5 mm). An ESP32-WROOM-32 module reads an AM2302 (DHT22) sensor, powered and programmed over USB-C, or powered from a 2-pin 5 V input, through an AMS1117-3.3 regulator. The module's PCB antenna overhangs the board edge, as Espressif recommends, so there is no copper beneath it.

**Components:**
- **U2**: ESP32-WROOM-32 module
- **U1**: AMS1117-3.3 LDO regulator (SOT-223)
- **U3**: AM2302 / DHT22 temperature & humidity sensor, data on **IO15**
- **R1**: 4.7kΩ pull-up on the sensor data line (1206)
- **R2, C3**: 10kΩ pull-up + 1µF cap on **EN** (reset RC)
- **R3**: 10kΩ pull-up on **IO0** (boot strap)
- **SW1 / SW2**: RESET and BOOT tactile buttons (TL3342)
- **C1 / C2**: 10µF 16 V input and 22µF 10 V output tantalum capacitors (EIA-3216-18)
- **C4 / C5**: 100nF and 10µF ceramic decoupling beside the ESP32's 3.3 V pin (0805)
- **J2**: USB-C receptacle (HRO TYPE-C-31-M-12), with 5.1kΩ CC resistors **R4 / R5** (0805)
- **U4, C6**: CH340C USB to serial chip, running from 3.3 V, and its 100nF capacitor
- **U5**: USBLC6-2SC6 ESD protection on the USB data lines (SOT-23-6)
- **Q2**: UMH3N dual transistor, lets the flashing tool drive EN and IO0 (SOT-363)
- **J1**: 1x02 power input header (pin 1 = VIN, pin 2 = GND)
- **Q1, R6**: AO3401A P-channel MOSFET and its 10kΩ gate resistor. They protect the board if J1 is connected backwards, and stop USB power from flowing out of J1.
- **D1**: B5819W Schottky diode, stops J1 from feeding power back into the USB port (SOD-123)

**Power:** use USB-C, or 5 V on J1. J1 works from 4.75 V to 7 V, but the regulator turns everything above 3.3 V into heat, so stay near 5 V when Wi-Fi is on.

**Design status:**
- Rev B has not been built or tested on hardware yet.
- ERC: 0 errors, 0 warnings
- DRC: 0 errors, 0 unconnected items, PCB matches schematic. The warnings left are for the module's silkscreen, which is intentionally clipped where the antenna overhangs the edge, for the USB-C connector sitting at the edge, and for footprints that differ slightly from the current KiCad library.
- Solid GND pour on both layers with stitching vias; 0.4–0.6 mm power tracks, 0.2–0.25 mm signal tracks, 0.2 mm clearance (fits JLCPCB standard 2-layer rules)

**Manufacturing files** (`esp32-sensor-board/fab/`):
- `esp32-sensor-board-gerbers.zip`: Gerbers + Excellon drill files, ready to upload to a PCB fab
- `esp32-sensor-board-BOM.csv`: bill of materials
- `esp32-sensor-board-top-pos.csv`: pick-and-place positions for assembly

**Flashing:**

1. Plug the board into a computer with a USB-C data cable. If no serial port appears, install the CH340 driver from WCH.
2. In `esp32-sensor-board/firmware/`, run `pio run -t upload`. The board resets into flashing mode by itself.
3. Run `pio device monitor` to see the readings.

If the upload can't connect, hold **BOOT** (SW2), tap **RESET** (SW1), release BOOT and try again.

**Firmware** (`esp32-sensor-board/firmware/`): a [PlatformIO](https://platformio.org/) project that reads the sensor every three seconds and prints the temperature and humidity. `pio test -e native` runs the decoder tests on a computer, without a board.

**Changes in Rev B:** USB-C with a USB to serial chip and automatic reset, reverse-polarity protection, decoupling beside the ESP32, capacitor voltage ratings and firmware. Rev A had no way to load a program.

## Directory Structure

```
.
├── 555 blinker.kicad_pro    # 555 Blinker Project File
├── 555 blinker.kicad_sch    # Schematic
├── 555 blinker.kicad_pcb    # PCB Layout
└── esp32-sensor-board/  # ESP32 Project Folder
    ├── esp32-sensor-board.kicad_sch
    ├── esp32-sensor-board.kicad_pcb
    ├── esp32-sensor-board.kicad_sym  # CH340C symbol for a 3.3 V supply
    ├── fab/                 # Gerber zip, BOM, placement file
    └── firmware/            # PlatformIO project that reads the sensor
```

## Tools Used

- **KiCad EDA**: [https://www.kicad.org/](https://www.kicad.org/) (Version 9.0 or later)

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

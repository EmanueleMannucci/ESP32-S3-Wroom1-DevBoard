# ESP32-S3-WROOM-1 Development Board

**Revision 1.0** · KiCad 9 · [Schematic (PDF)](docs/schematic.pdf) · [PCB layers (PDF)](docs/pcb_layers.pdf) · [Design manual](docs/MANUAL.md)

A minimal 4-layer development board for the **ESP32-S3-WROOM-1-N8** module, designed in KiCad 9.
One USB-C connector powers and programs the board, and 31 GPIOs come out on two 1×17 pin headers
(2.54 mm pitch).

| Assembled board | 3D view |
| --- | --- |
| ![Assembled board](docs/images/board-photo.jpg) | ![3D view from KiCad](docs/images/board-3d.png) |

![Block diagram](docs/images/block-diagram.png)

The full design manual explains every block, every component value and every PCB choice,
with formulas, test results and a step-by-step procedure to rebuild the board from scratch:
**[docs/MANUAL.md](docs/MANUAL.md)**.

## Features

| | |
| --- | --- |
| Module | ESP32-S3-WROOM-1-N8: Wi-Fi 2.4 GHz, Bluetooth 5 LE, 8 MB flash, no PSRAM, PCB antenna |
| Power | 5 V from USB-C → AP2112K-3.3 LDO → 3.3 V, up to 600 mA |
| USB | native USB of the ESP32-S3 (USB Serial/JTAG, Full-Speed), no USB-to-serial chip |
| Protection | USBLC6-2SC6 ESD protection on D+, D− and VBUS; 22 Ω series resistors on D+ and D− |
| USB-C | 5.1 kΩ pull-down on each CC pin: works with USB-C chargers and C-to-C cables |
| Buttons and LED | Reset (EN) and Boot (IO0); blue power LED |
| I/O | 31 GPIOs plus GND, 3.3 V and EN on two 1×17 headers, 35.56 mm apart |
| PCB | 43.68 × 48.82 mm, 4 layers (signal / GND / 3.3 V / signal), 1.6 mm, antenna outside the board edge |

![Header pinout](docs/images/header-pinout.png)

IO3, IO45 and IO46 are strapping pins (marked with `*` on the silkscreen): do not force them high or low at power-up.

## Repository contents

| Path | Content |
| --- | --- |
| `Esp32-S3_Wroom1.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | KiCad 9 project, schematic and PCB |
| `production/` | Gerber and drill files (zip), BOM with LCSC part numbers, JLCPCB placement file, IPC netlist |
| `fabrication-toolkit-options.json` | settings of the Fabrication Toolkit plugin used to generate the production files |
| `BoardTest_ESP32S3_PaloIndustries/` | Arduino sketch that tests the assembled board |
| `LoadTest_ESP32S3_PaloIndustries/` | Arduino sketch that stresses the 3.3 V regulator with continuous Wi-Fi transmission |
| `docs/MANUAL.md`, `docs/images/` | design manual, its figures and the board photos |
| `docs/schematic.pdf` | schematic, readable without KiCad |
| `docs/pcb_layers.pdf` | the four copper layers and the top silkscreen, one page each, at 1:1 scale |

Datasheets are not included: see the links in the manual (section 12).

## Using the board with the Arduino IDE

Install **esp32 by Espressif Systems** from the Boards Manager (tested with 4.0.0), select **ESP32S3 Dev Module** and set:

| Tools menu | Value |
| --- | --- |
| USB CDC On Boot | Enabled |
| USB Mode | Hardware CDC and JTAG |
| USB DFU On Boot | Disabled |
| Upload Mode | UART0 / Hardware CDC |
| Flash Size | 8MB (64Mb) |
| Partition Scheme | 8M with spiffs (3MB APP/1.5MB SPIFFS) |
| PSRAM | Disabled |

**First upload:** a new module has an empty flash and keeps rebooting, so the USB port appears and disappears.
Hold **Boot**, press and release **Reset**, release **Boot**, then upload. If the IDE stops at
"Hard resetting via RTS pin…", press **Reset**. After the first upload, Boot is no longer needed.

## Tests

- **BoardTest**: checks USB, chip, flash, PSRAM, temperature, shorts and solder bridges on the headers,
  Wi-Fi scan, Bluetooth LE scan and the Boot button. Result on the assembled board: 11/11 passed,
  and all 31 GPIOs drive an LED.
- **LoadTest**: 15 minutes of continuous Wi-Fi transmission at 19.5 dBm with a weak signal (worst case for the regulator).
  Result: no resets, no brownouts, chip temperature at most 50.6 °C with 24 °C ambient.
  Write your network name and password in the sketch before uploading, and do not commit them.

Full conditions and serial output are in the manual (section 6).

## Manufacturing

The board was produced and assembled by JLCPCB (SMD parts only; buttons and headers are soldered by hand).
The placement file in `production/` already contains the rotation and offset corrections needed by JLCPCB
for U1, J1, U2 and U3 (manual, section 7.3).

![Component placement](docs/images/placement.png)

## Known limitations

The board works as tested, but revision 1.0 has these known limitations (details in the manual, section 9):

- The module sits at the centre of the top edge, not in a corner as Espressif recommends, so the radio range may be slightly lower.
- The 3.3 V rail changes layer through a single via at each end; the guidelines ask for two.
- The EN trace to the Reset button is long; R4 (0 Ω) can be replaced with 100 Ω–1 kΩ if needed.
- No ground pour on the outer layers, no 5 V pin, GND only on J3, no UART0 header, no mounting holes.
- Component reference designators are not printed on the silkscreen: use the BOM and the placement image when assembling by hand.

## License

© 2026 Emanuele Mannucci – Palo Industries

- Hardware (KiCad files, production files, documentation): [CERN Open Hardware Licence v2 – Permissive](LICENSE) (CERN-OHL-P-2.0)
- Software (Arduino sketches): [MIT License](LICENSE-MIT)

The Palo Industries name and logo are not covered by these licences: if you make or sell boards based on this design, remove the logo from the silkscreen.

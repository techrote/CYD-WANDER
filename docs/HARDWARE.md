# CYD hardware and firmware

## Supported board

The firmware targets the **classic ESP32-2432S028R**: dual-core ESP32 at 240 MHz,
4 MB flash, 320 x 240 ILI9341 display and XPT2046 resistive touchscreen. It does
not require PSRAM. The S3 and capacitive-touch CYD variants have different hardware
and need their own board adapter.

| Function | Configuration |
| --- | --- |
| LCD SPI host | SPI2 / HSPI, mode 0 |
| LCD clock / MOSI / MISO | GPIO 14 / 13 / 12 |
| LCD DC / CS / reset | GPIO 2 / 15 / no dedicated reset |
| LCD transfer clock | 40 MHz |
| LCD backlight | GPIO 21 |
| Touch SPI host | VSPI |
| Touch clock / MISO / MOSI / CS | GPIO 25 / 39 / 32 / 33 |
| BOOT button | GPIO 0, active low |
| Serial console | 115200 baud |

The display adapter retains the reference's landscape orientation and RGB565
transport. Touch mapping follows the selected Wanderer/Diviner reference.
Touch acquisition and frame presentation remain separate; a scene/menu change
clears held movement and requires release before a new touch is accepted.

## Build and upload

Install Python and PlatformIO, then run from the repository root:

```sh
python -m pip install platformio==6.1.18
python -m platformio run -e cyd
python -m platformio device list
python -m platformio run -e cyd -t upload --upload-port YOUR_PORT
python -m platformio device monitor --port YOUR_PORT --baud 115200
```

Identify the board's actual port. `COM7` and `/dev/ttyUSB0` in examples are not
device identities. Close a serial monitor before uploading. If automatic reset
cannot connect, hold BOOT while tapping RESET to enter the ROM flashing loader.

To distribute a complete build, commit the source and run:

```sh
python tools/package_firmware.py
```

The resulting ZIP in `build/delivery` contains all four required flash regions,
Windows and POSIX scripts, exact source, an ELF and a hash manifest. Install
`esptool==4.11.0` to use those scripts. No repository build or package command
automatically flashes hardware.

## Flash layout and saves

The standard 4 MB Arduino `default.csv` layout is used. The full package flashes
bootloader at `0x1000`, partitions at `0x8000`, `boot_app0.bin` at `0xe000` and the
application at `0x10000`. Packaging rejects an application that exceeds its
partition or a partition table without the expected app offset.

Game saves live in ESP32 NVS. Ordinary application updates do not erase NVS.
The in-game new-expedition confirmation is the intended way to reset progress.
The browser uses its own local storage; it does not read a connected board.

## Evaluating a device

Verify that the opening screen fills the panel with correct colors and touch
locations. Exercise left/right steering, forward/reverse, menus and a regional
transfer; a finger held across a transition must not accidentally choose the
next screen's action. Progress through a discovery and save, reset the board,
then continue and confirm position and journal recovery.

For performance, observe sustained travel in several regions as well as menu
opening and saving. Keep host-rendering measurements separate from physical
LCD frame time. Compilation and host regression results do not establish these
device behaviors; the final validation record identifies what was actually run.

# Screen-OS

ESP32 firmware for the screen, joysticks, buttons and SD card, built on Zephyr. It runs on the ESP32-DevKitC-32E.

## Build

From the `zephyr-docker-image` folder, run:

```powershell
.\build.ps1 -b devkit_esp32/esp32/procpu -d build -s -p -a ..\Screen-OS\
```

Use the full board name, because the ESP32 has two cores. Everything runs on the first one (`procpu`).

## Pins

To change a pin, edit `app.overlay`.

| Function | GPIO |
|----------|------|
| Joystick 1 H | 25 |
| Joystick 1 V | 33 |
| Joystick 1 button | 0 |
| Joystick 2 H | 27 |
| Joystick 2 V | 26 |
| Joystick 2 button | 34 |
| OK | 36 |
| BACK | 39 |
| I2C SDA | 21 |
| I2C SCL | 22 |
| IO expander interrupt | 16 |
| IO expander reset | 17 |
| TFT MOSI | 23 |
| TFT MISO | 19 |
| TFT SCLK | 18 |
| TFT CS and TFT SD slot CS | 5 |
| TFT DC | 32 |
| SD card CLK | 14 |
| SD card CMD | 15 |
| SD card D0 | 2 |
| SD card D1 | 4 |
| SD card D2 | 12 |
| SD card D3 | 13 |
| SD card detect (high when a card is in) | 35 |

- Do not press the joystick 1 button during boot. GPIO 0 decides how the chip boots.
- SD card D2 is on GPIO 12, which sets the flash voltage at boot. If the board does not start with a card inserted, that pin is being pulled high.
- The board uses the card in the SDMMC holder (`/SD:`). If the holder is empty at boot, it uses the SD slot on the TFT (`/SD2:`) instead. GPIO 5 is routed to that slot by the switch on the hardware.
- If flashing fails, remove the SD card. GPIO 2 must not be high while flashing.
- The display driver pulses GPIO 17 at boot, which resets the IO expander. The TFT reset can share this pin.

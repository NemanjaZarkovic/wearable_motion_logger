# Hardware (simulated in Wokwi)

No physical hardware is used. All parts are Wokwi components, wired in `wokwi/diagram.json`.
**Check the exact part type names and pin names against the Wokwi docs (docs.wokwi.com → Parts) when creating `diagram.json`.**

## Parts

| Part | Wokwi type (verify) | Bus | Purpose |
|---|---|---|---|
| ESP32 DevKit C v4 | `board-esp32-devkit-c-v4` | – | MCU |
| MPU6050 IMU | `wokwi-mpu6050` | I²C (addr 0x68) | accelerometer + gyroscope |
| ILI9341 TFT 240×320 | `wokwi-ili9341` | SPI | status display |
| Push button | `wokwi-pushbutton` | GPIO | trigger / wake |
| Buzzer | `wokwi-buzzer` | PWM (LEDC) | audio feedback |
| LED + 220 Ω resistor | `wokwi-led`, `wokwi-resistor` | GPIO | status |
| Logic analyzer | `wokwi-logic-analyzer` | – | capture I²C/SPI traces for README/debugging |

## Pin map (proposal, change here first if needed)

| Signal | ESP32 GPIO | Notes |
|---|---|---|
| I²C SDA | 21 | default I²C pins, external pull-ups not needed in Wokwi |
| I²C SCL | 22 | 400 kHz target |
| MPU6050 INT | 34 | reserved, unused (INT pin is out of scope) |
| SPI MOSI | 23 | VSPI |
| SPI MISO | 19 | not needed by the display, keep free |
| SPI SCK | 18 | VSPI |
| TFT CS | 5 | |
| TFT D/C | 16 | |
| TFT RST | 17 | |
| Button | 27 | internal pull-up, active low |
| Buzzer | 25 | LEDC PWM |
| Status LED | 26 | via 220 Ω |
| UART0 TX/RX | 1 / 3 | USB serial, used for the CLI and logs |

Avoid strapping pins (0, 2, 12, 15) for inputs. GPIO 34–39 are input-only and have no internal pull-ups.

## Toolchain setup (Nemanja's Windows machine)

1. VS Code, then install the **ESP-IDF** extension (Espressif). Run its setup wizard and install the current stable ESP-IDF v5.x.
2. Install the **Wokwi Simulator** extension and request a license (free for personal use at the time of writing; check).
3. `wokwi.toml` in `wokwi/` (paths relative to that folder):
   ```toml
   [wokwi]
   version = 1
   firmware = "../firmware/build/flasher_args.json"   # or the merged .bin, check the Wokwi ESP-IDF guide
   elf = "../firmware/build/wearable_motion_logger.elf"
   gdbServerPort = 3333
   ```
4. Build with `idf.py build`, then open `diagram.json`, run **Wokwi: Select Config File** and pick `wokwi/wokwi.toml` (the toml is not in the workspace root), then run **Wokwi: Start Simulator**.
5. GDB: VS Code `launch.json` with `cppdbg`, `miDebuggerPath` = the xtensa-esp32-elf-gdb from ESP-IDF, `miDebuggerServerAddress` = `localhost:3333`.

Installed versions (host tools):

- gcc 16.2.0 (MSYS2 UCRT64)
- cmake 4.4.5
- ninja 1.13.2
- clang-format 23.1.5
- ESP-IDF v5.5.6 (built with cmake 3.30.5)
- Wokwi extension: to be recorded when installed

Known Wokwi quirks:
- The simulation runs only while the Wokwi tab is visible in VS Code.
- An internet connection is needed (an offline license exists).
- The serial monitor does not append `\r`/`\n` to typed input. The CLI therefore also accepts `;` as a terminator.

## References

- Wokwi ESP-IDF guide (Espressif docs): https://docs.espressif.com/projects/esp-idf/en/stable/esp32/third-party-tools/wokwi.html
- Wokwi docs (parts, diagram.json, VS Code, GDB): https://docs.wokwi.com
- FreeRTOS + STM32 + VS Code + Wokwi example (useful for GDB/launch setup): https://github.com/KhalilOuali/FreeRTOS-STM32-VSCode-Wokwi
- MPU6050 register map: InvenSense "MPU-6000/MPU-6050 Register Map and Descriptions" (RM-MPU-6000A)
- ILI9341 datasheet (command set, init sequence)
- Renode (possible later extension): https://antmicro.com/blog/2024/10/renode-github-action-for-automated-testing-in-simulation, https://interrupt.memfault.com/blog/test-automation-renode

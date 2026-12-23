# Project plan: Wearable Motion & Event Logger

## Goal

A simulated (Wokwi) ESP32 firmware project, complex enough to show on a CV for Embedded Software Engineer roles. It shows:

| Skill the job asks for | Where this project shows it |
|---|---|
| C / embedded systems | Whole firmware in C11 on FreeRTOS |
| I²C | Custom MPU6050 driver (register-level via HAL) |
| SPI | Custom minimal ILI9341 display driver |
| UART | Interrupt/driver-based CLI with ring buffer and command parser |
| Microcontrollers, interrupts, timers, PWM | Button ISR with debounce, LEDC PWM buzzer, periodic sampling |
| RTOS | Tasks, queues, notifications, mutex |
| Testing & debugging | Host unit tests (Unity + HAL mocks), GDB in Wokwi, logic analyzer traces |
| Git / teamwork | GitHub repo, CI (GitHub Actions), clean commits, README |

## Scope

**In scope:** everything in the milestones below.
**Out of scope:** BLE, Wi-Fi, OTA, real light/deep sleep, the MPU6050 FIFO and INT pin, Renode, STM32 port.

Estimated effort: **3-4 weeks** next to the MSc and the job.

## Milestones

Status legend: `[ ]` todo · `[~]` in progress · `[x]` done and verified

### M0: Toolchain and repo skeleton
- [x] Toolchain, `git init` + repo skeleton, `.clang-format`
- [~] Blink and UART in Wokwi (done), GDB breakpoint (not tried yet)
- [~] First host test, CI `host-tests` job (job file exists; not yet run on GitHub)
- [x] Docs updated to the design spec
- **Done when:** blink seen in Wokwi, CI green

### M1: HAL and ring buffer
- [x] HAL headers including `hal_flash`, `port_esp32`, `ring_buffer` + tests
  - [x] HAL headers + host compile test (`test_hal_headers`)
  - [x] `ring_buffer` + tests
  - [x] `port_esp32` (builds with ESP-IDF v5.5.6; GPIO, UART and the `evlog` lookup run in Wokwi, I²C and SPI transfers are first used in M3 and M8)
- **Done when:** tests pass

### M2: UART CLI
- [~] UART CLI (`help`, `status`, `set`, `reboot`) + tests (host tests and firmware build pass; Wokwi run pending)
- **Done when:** commands work in Wokwi

### M3: MPU6050 driver
- [ ] MPU6050 driver + tests, `sensor_task` at 100 Hz, `imu` command
- **Done when:** readings change with the Wokwi sliders

### M4: Fall detection and CRC
- [ ] `fall_detect` + `crc16` + tests
- **Done when:** all fall sequence tests pass

### M5: Button, buzzer, LED, state machine
- [ ] Button, buzzer, LED drivers, state machine table + tests
- **Done when:** manual fall demo works in Wokwi

### M6: Persistent log and watchdog
- [ ] `flash_log` + tests, partition table, log commands, TWDT, boot logging, `fault hang`
- **Done when:** log survives `reboot` in Wokwi

### M7: Full wiring and Wokwi CI
- [ ] Full FreeRTOS wiring, `firmware-and-sim` CI job with the first two scenarios
- **Done when:** scenarios green in CI

### M8: Display
- [ ] ILI9341 minimal driver + tests, UI (state, countdown, event count)
- **Done when:** display shows state in Wokwi

### M9: Static analysis, coverage, polish
- [ ] `static-analysis` job, coverage report, remaining scenarios, README
- **Done when:** all CI jobs green

## Definition of done (whole project)

The firmware builds warning-free and all host tests pass in CI. Nemanja can run the full demo in Wokwi: press the button, see the state on the display, simulate a fall, then cancel it with the button or let it confirm into ALERT, then `reboot` and dump the log to show that the events survived. The README lets a recruiter understand the project in 60 seconds.

## Current status

- **M2 in progress.** M1 is done; M0 still needs a GDB breakpoint and a green CI run.
- Next: run the CLI in Wokwi, then M3 (MPU6050 driver).

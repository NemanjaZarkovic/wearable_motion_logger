# Architecture

## Layers

Dependencies point **down only**. `lib/` and `drivers/` include no ESP-IDF headers and are host-tested.

| Layer | Modules |
|---|---|
| `app/` (ESP-IDF allowed) | `state_machine` (pure table plus action dispatch), tasks, `config` (mutex-protected), watchdog setup, boot logging |
| `drivers/` (HAL only) | `mpu6050`, `ili9341` (minimal), `button` (debounce, short and long press), `buzzer` (patterns), `led` |
| `lib/` (pure C, no HAL) | `cli`, `fall_detect`, `flash_log` (storage through an injected `hal_flash`), `crc16` |
| `hal_if/` (headers) | `hal_gpio`, `hal_i2c`, `hal_spi`, `hal_uart`, `hal_time`, `hal_flash` |
| `port_esp32/` | HAL on ESP-IDF: `i2c_master`, `spi_master`, `gpio`, `uart`, `ledc`, `esp_timer`, `esp_partition` |
| `tests/mocks/` | HAL mocks for host tests |

The rule "`lib/` has no HAL at all" is relaxed for `flash_log` only: it receives a `hal_flash` interface by injection (a function-pointer struct) and does not include ESP-IDF. The state machine table is pure and host-tested. Only the action dispatch touches FreeRTOS queues.

### HAL style

Every HAL is a `const` struct of function pointers, injected into the driver at init, so tests pass a plain-struct mock. Offsets are relative to the log partition.

```c
typedef struct {
    hal_status_t (*erase_sector)(uint32_t sector_index);
    hal_status_t (*write)(uint32_t offset, const uint8_t *data, size_t len);
    hal_status_t (*read)(uint32_t offset, uint8_t *data, size_t len);
    uint32_t sector_size;   /* 4096 on ESP32 */
    uint32_t sector_count;  /* 4 for the log partition */
} hal_flash_t;
```

The port maps `hal_flash` onto `esp_partition_erase_range/write/read` for a 16 KB data partition named `evlog` in `partitions.csv`.

### `fall_detect`

Input: one sample per call, |a| in mg (uint16), at a fixed 100 Hz. Output: `FD_NONE` or `FD_FALL` (with peak |a|). It also keeps a motion flag for the inactivity timer.

- First-order IIR low-pass on |a| (alpha as a named constant, integer math).
- **Free fall:** filtered |a| < `ff_thr` (default 400 mg) for at least `ff_min_ms` (80 ms).
- **Impact:** |a| > `impact_thr` (default 2500 mg, `set thr`) within `impact_window_ms` (500 ms) after free fall ends.
- **Stillness:** over `still_ms` (1000 ms) after the impact, the variance of |a| stays below `still_var_thr`. Only then does it report `FD_FALL`.
- Any phase that times out resets the detector to waiting for free fall.
- All thresholds live in a `fall_detect_cfg_t` that the app copies from the shared config. No dynamic allocation; the state is a caller-owned struct.

### `flash_log`

- **Record (16 bytes, fixed):** `seq u32 | timestamp_ms u32 | event u8 | flags u8 | data u32 | crc16 u16`. The CRC (CRC-16/CCITT-FALSE) covers the first 14 bytes. A record of all `0xFF` is empty.
- **Geometry:** 4 sectors x 256 records. Capacity is 1024 records, and at least 768 remain after the oldest sector is erased.
- **Append:** write at the next empty slot. When the current sector is full, erase the next sector (the oldest data) and continue there. `seq` increases monotonically and is never reset by `log clear`.
- **Mount (at boot):** scan all slots. A valid record is one whose CRC matches. The write position is the slot after the highest valid `seq`. Records with a bad CRC (a write cut by power loss) are skipped and counted. If no valid record exists, start at sector 0.
- **Read:** iterate valid records oldest to newest (used by `log dump`).
- **Clear:** erase all sectors. The next record keeps `seq` = last + 1.
- **Errors:** every function returns `flash_log_status_t`. A failed write or erase is reported to the caller and the log stays consistent.

### Events

`EVT_BUTTON_SHORT`, `EVT_BUTTON_LONG`, `EVT_FALL`, `EVT_COUNTDOWN_EXPIRED`, `EVT_INACTIVITY`, `EVT_MOTION`, `EVT_SENSOR_FAULT`. Logged-only codes: `LOG_BOOT(reset_reason)`, `LOG_STATE(new_state)`, `LOG_FALL_CANCELLED`, `LOG_FALL_CONFIRMED`, `LOG_SENSOR_FAULT`, `LOG_CONFIG_CHANGED`.

## State machine

```
IDLE ──short──► ACTIVE ──EVT_FALL──► PRE_ALERT ──COUNTDOWN_EXPIRED──► ALERT
 ▲  ◄──short───   ▲  ▲                  │                              │
 │                │  └──short (FALL_CANCELLED)                         │
 │                └──────────────long (acknowledge)────────────────────┘
SLEEP ◄── EVT_INACTIVITY (from IDLE or ACTIVE); short or long → IDLE
```

- Fall detection is acted on only in ACTIVE. `EVT_FALL` in other states is ignored.
- PRE_ALERT starts a 10 s countdown timer (one-shot FreeRTOS software timer → `EVT_COUNTDOWN_EXPIRED`), plays an intermittent beep and shows the countdown. Leaving PRE_ALERT stops the timer.
- ALERT plays a continuous alarm and logs `LOG_FALL_CONFIRMED`. Only a long press (>= 1.5 s) leaves it.
- The inactivity timer (default 60 s, `set timeout`) restarts on any button event or `EVT_MOTION`. `sensor_task` posts `EVT_MOTION` at most once per second.
- SLEEP is a logical low-power state: display and LED off, falls ignored. Real ESP32 sleep modes are out of scope.
- **Implementation:** a const table `{state, event} → {next_state, action_id}`. Unlisted pairs mean "no transition". Entry actions set the buzzer pattern, the LED mode and a display refresh, and log the state change.

## Tasks (FreeRTOS)

| Task | Trigger | Priority | Stack (initial, tune later) | Job |
|---|---|---|---|---|
| `sensor_task` | `vTaskDelayUntil` 10 ms | 5 | 3 KB | burst-read MPU6050 (regs 0x3B-0x48), compute \|a\|, run `fall_detect`, post `EVT_FALL`, `EVT_MOTION` and `EVT_SENSOR_FAULT` |
| `app_task` | blocks on `event_queue` | 4 | 4 KB | state machine, sole owner of `flash_log`, posts to `ui_queue`, serves log requests |
| `ui_task` | blocks on `ui_queue` | 2 | 3 KB | display, buzzer, LED |
| `cli_task` | blocking `hal_uart` read | 2 | 4 KB | assembles lines (`\r`, `\n` or `;`), runs commands |

- The button GPIO ISR only calls `xTimerStartFromISR` on a 10 ms auto-reload "button poll" software timer. The timer callback calls the driver's pure `button_poll(now_ms, level)`, which does the debounce (30 ms) and the short/long decision and is tested with fake time. It posts `EVT_BUTTON_SHORT`/`EVT_BUTTON_LONG` to `event_queue` and stops the timer once the button is released and stable.
- `sensor_task` publishes its latest sample to a one-slot queue; `imu` and `status` read it from there, so only `sensor_task` uses the I²C bus.
- UART is handled by the ESP-IDF UART driver, whose ISR fills its own RX buffer; `cli_task` blocks on it and parses byte by byte.
- Shared config (thresholds, timeout) is one struct behind a mutex. The CLI writes it, and `sensor_task` and `app_task` take a copy once per cycle.
- `log dump` and `log clear` from the CLI are requests to `app_task` over `event_queue`, so only one task ever touches the flash. `app_task` prints dump records directly to the console. ESP-IDF's console output is thread-safe.

## Error handling and robustness

- Every module returns its own status enum. Nothing returns a bare `int`.
- **Sensor faults:** `sensor_task` counts consecutive I²C errors. At 3 it posts `EVT_SENSOR_FAULT` (logged) and re-runs `mpu6050_init`. It keeps retrying once per second and never crashes the device.
- **Task watchdog:** the ESP-IDF TWDT watches `sensor_task` and `app_task` (timeout 5 s). A hang causes a reset.
- **Boot logging:** at startup `app_task` mounts the log and appends `LOG_BOOT(esp_reset_reason())`.
- **Fault injection:** the CLI command `fault hang` blocks `sensor_task` forever, so the watchdog path can be shown and tested.
- **Flash errors:** a failed append is counted and shown in `status`. The device keeps running.

## CLI

Prompt `> `. Commands:

| Command | Effect |
|---|---|
| `help` | list commands |
| `status` | state, uptime, sensor errors, log record count |
| `imu` | one reading: ax ay az [g], gx gy gz [°/s], temp |
| `set thr <g>` | impact threshold, 1.5 to 8 g, e.g. `set thr 2.5` |
| `set timeout <s>` | inactivity timeout before SLEEP, 10 to 3600 s |
| `log dump` / `log clear` | print / clear the event log |
| `fault hang` | block `sensor_task` forever (watchdog demo) |
| `reboot` | `esp_restart()` |

The line terminator must accept `\r`, `\n` **or** `;`, because the Wokwi serial monitor doesn't append newlines.

The firmware prints state changes and dump lines in a fixed, grep-friendly format (`[STATE] PRE_ALERT`, `[LOG] seq=12 t=... FALL_CONFIRMED ...`) so that `wait-serial` matches are stable.

## Testing strategy

- **Host unit tests** (Unity, CMake, gcc, `-Wall -Wextra -Werror`) for everything in `lib/` and `drivers/`, plus the state machine table. Fall sequences are synthetic arrays generated in the test code.
- **HAL mocks** record calls (register writes, SPI bytes) and return scripted responses (e.g. a raw MPU6050 frame), so the tests assert on exact bus traffic. The flash mock enforces "write only to erased bytes (`0xFF`)".
- **Fake time** (`hal_time_ms` mock) for debounce and timeout tests.
- **In simulation:** Wokwi CI scenarios (`wokwi/scenarios/*.yaml`) drive the IMU, the button and the CLI and assert on serial output. Nemanja also runs Wokwi interactively, with the logic analyzer for I²C/SPI traces and GDB for stepping.
- **CI jobs:** `host-tests` (build, ctest, lcov report), `static-analysis` (cppcheck MISRA addon on `lib/` and `drivers/`), `firmware-and-sim` (`idf.py build` plus Wokwi scenarios, PRs and `main` only).

## Decision log

| Date | Decision | Why |
|---|---|---|
| 2026-11-02 | Simulator: **Wokwi** (VS Code extension) | No hardware. It has a logic analyzer and a GDB server, and the most mature MCU support in Wokwi is ESP32 + ESP-IDF |
| 2026-11-02 | MCU: **ESP32**, not STM32 | Wokwi's STM32 support is limited (mainly Nucleo-C031C6, 12 KB RAM, fewer peripherals). Recruiters value drivers and architecture more than the chip |
| 2026-11-02 | Write **own drivers** (no Arduino/third-party sensor libs) | That is the skill being shown |
| 2026-11-04 | Firmware in **C11**, tests with **Unity** | Embedded industry standard, MISRA-style C |
| 2026-11-04 | every HAL is a struct of function pointers exposed through a `const` pointer (the flash HAL fills `sector_count` at init) | one injection style for all buses; mocks are plain structs |
| 2026-11-10 | HAL interface component is named hal_if | ESP-IDF ships a component named hal; a project component with the same name would override it |
| later | Renode / STM32 port | Possible extension, not in the current scope |

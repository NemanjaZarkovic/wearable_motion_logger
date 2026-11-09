# Wearable Motion & Event Logger

ESP32 firmware (ESP-IDF, FreeRTOS, C11) for a wearable-style motion and event logger, simulated in [Wokwi](https://wokwi.com).

Custom I²C (MPU6050) and SPI (ILI9341) drivers on a hardware abstraction layer, an interrupt-driven UART CLI, a debounced trigger button, a PWM buzzer and a table-driven state machine. Host unit tests use Unity and HAL mocks, and CI runs on GitHub Actions.

> 🚧 Work in progress. See [docs/PROJECT_PLAN.md](docs/PROJECT_PLAN.md) for status.

## Docs

- [Project plan & milestones](docs/PROJECT_PLAN.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Hardware & pin map](docs/HARDWARE.md)

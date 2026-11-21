# STM32 Low-Level Firmware Lab

Register-level peripheral programming on **STM32F103C8T6 (BluePill)** using C and CMSIS without high-level HAL or Arduino abstractions. Firmware behavior and signal timing are verified through Wokwi simulation and PulseView logic analyzer captures.

## Toolchain & Environment
- **MCU:** STM32F103C8T6 (ARM Cortex-M3)
- **Framework:** CMSIS (Direct register manipulation in C)
- **Build System:** PlatformIO
- **Simulation & Verification:** Wokwi Simulator + PulseView (`.vcd` logic analysis)

## Repository Structure
- `src/` — Register-level C source files (`main.c`)
- `notes/` — Study notes on memory-mapped registers, bitwise masking, and MCU startup behavior
- `diagram.json` & `wokwi.toml` — Wokwi circuit connections and simulation configuration
- `platformio.ini` — Target board and CMSIS build configuration

## Labs

### Lab 01 — GPIO Output & Bitwise Masking (`PC13`)
- Enabled the GPIOC peripheral clock via `RCC->APB2ENR`.
- Cleared and configured `PC13` mode/configuration bits (`20..23`) in `GPIOC->CRH` for 2 MHz Push-Pull output.
- Toggled `PC13` state using bitwise XOR (`GPIOC->ODR ^= (1U << 13)`) with a `volatile` cycle delay loop.
- **Verification:** Captured `PC13` output on logic analyzer channel `D0`; verified a stable square wave with a **300 ms** half-period.

**Here is a logic analyzer capture of the `PC13` output waveform:**
![PC13 300ms Square Wave](assets/lab01-pc13-waveform.png)

## How to Build & Simulate
1. Open the project folder in **VS Code** with the **PlatformIO** and **Wokwi Simulator** extensions installed.
2. Build the firmware via PlatformIO (`Ctrl + Alt + B`).
3. Open `diagram.json` and start the Wokwi simulation to observe the LED behavior and generate logic analyzer traces.

# STM32 Low-Level Firmware Lab

Register-level peripheral programming on **STM32F103C8T6 (BluePill)** using C and CMSIS without high-level HAL or Arduino abstractions. Firmware behavior and signal timing are verified through Wokwi simulation and PulseView logic analyzer captures.

## Toolchain & Environment
- **MCU:** STM32F103C8T6 (ARM Cortex-M3, 8 MHz HSI)
- **Framework:** CMSIS (Direct register manipulation in C)
- **Build System:** PlatformIO
- **Simulation & Verification:** Wokwi Simulator + PulseView (`.vcd` logic analysis)

## Repository Structure
- `src/` — Register-level C source files (`main.c`)
- `notes/` — Study notes on memory-mapped registers, timers, interrupts, and MCU startup behavior
- `assets/` — PulseView logic analyzer waveform captures
- `diagram.json` & `wokwi.toml` — Wokwi circuit connections and simulation configuration
- `platformio.ini` — Target board and CMSIS build configuration

> **Note:** Each lab's standalone firmware snapshot is preserved on its respective branch (`01-gpio`, `02-tim2`), while `main` tracks the latest lab and overall documentation.

## Labs

### Lab 01 — GPIO Output & Bitwise Masking (`PC13`)
- Enabled the GPIOC peripheral clock via `RCC->APB2ENR`.
- Cleared and configured `PC13` mode/configuration bits (`20..23`) in `GPIOC->CRH` for 2 MHz Push-Pull output.
- Toggled `PC13` state using bitwise XOR (`GPIOC->ODR ^= (1U << 13)`) with a `volatile` cycle delay loop.
- **Verification:** Captured `PC13` output on logic analyzer channel `D0`; verified a stable square wave with a **300 ms** half-period.

![PC13 300ms Square Wave](assets/lab01-pc13-waveform.png)

---

### Lab 02 — Non-Blocking Timer Interrupt (`TIM2` & `NVIC`)
- Enabled the `TIM2` peripheral clock via `RCC->APB1ENR`.
- Configured prescaler (`TIM2->PSC`) and auto-reload (`TIM2->ARR`) registers on the 8 MHz system clock to generate an update event every **500 ms**.
- Enabled the update interrupt (`TIM2->DIER`), registered `TIM2_IRQn` in the `NVIC`, and cleared the status flag (`TIM2->SR`) inside `TIM2_IRQHandler` while toggling `PC13` without blocking the `while (1)` superloop (`__WFI()`).
- **Verification:** Captured `PC13` output in PulseView; verified an accurate **500 ms** half-period (**1 Hz** blink cycle) driven entirely by hardware timer interrupts.

![TIM2 500ms Interrupt Square Wave](assets/lab2_tim2_waveform.png)

## How to Build & Simulate
1. Open the project folder in **VS Code** with the **PlatformIO** and **Wokwi Simulator** extensions installed.
2. Build the firmware via PlatformIO (`Ctrl + Alt + B`).
3. Open `diagram.json` and start the Wokwi simulation to observe the LED behavior and generate logic analyzer traces.

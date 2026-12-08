# SparkCount — DIY Bidirectional Student Counter

[![YouTube Build Video](https://img.shields.io/badge/YouTube-Watch%20Build%20Video-red?logo=youtube)](https://youtu.be/1cEaBAX2Uc8?si=DZPf7gIIOTk-XMAz)
[![MakerWorld 3D Files](https://img.shields.io/badge/MakerWorld-3D%20Enclosure%20Files-00AE42)](https://makerworld.com/en/models/3773578-arduino-nano-shield-with-ir-sensors-and-oled#profileId-4345785)

A privacy-friendly, camera-free bidirectional people/student doorway counter built by **Spark Rovers** using an **Arduino Nano**, a **Nano I/O Expansion Shield**, two **IR obstacle sensors**, a **0.96" I2C OLED display**, a **passive buzzer**, and a **single push button**.

- **Build & Demo Video:** [Student Counter | DIY Automated Student Counter (YouTube)](https://youtu.be/1cEaBAX2Uc8?si=DZPf7gIIOTk-XMAz)
- **3D Printed Enclosure Files (MakerWorld):** [Arduino Nano Shield with IR Sensors and OLED](https://makerworld.com/en/models/3773578-arduino-nano-shield-with-ir-sensors-and-oled#profileId-4345785)
- **Step-by-Step Build Manual:** [`DIY Bidirectional Student Counter - Step-by-StepManual.pdf`](./DIY%20Bidirectional%20Student%20Counter%20-%20Step-by-StepManual.pdf)
- **Circuit Diagram & Pinout Guide:** [`DIY Bidirectional Student Counter - Circuit Diagram.pdf`](./DIY%20Bidirectional%20Student%20Counter%20-%20Circuit%20Diagram.pdf)
- **Arduino Sketch:** [`sparkcount/sparkcount.ino`](./sparkcount/sparkcount.ino)

---

## Key Features

- **Bidirectional State Machine + Turn-Around Guard (`2000 ms`):**
  - Walking past **Sensor 1 → Sensor 2** registers an **Entry (`+1`)** with a right-sliding OLED arrow animation.
  - Walking past **Sensor 2 → Sensor 1** registers an **Exit (`-1`)** with a left-sliding OLED arrow animation (clamped at `0`).
  - If someone triggers one sensor and turns back without triggering the second within `2000 ms`, the state machine resets cleanly to `IDLE` to prevent ghost counts.
- **~90% Power-Saving IR Pulsing:**
  - Instead of wiring the IR obstacle modules to the always-on `5V` rail, their `VCC` pins are driven by digital pins `D5` and `D6`.
  - The Arduino Nano pulses the sensors `HIGH` for `3 ms` every `50 ms` when idle (or every `15 ms` during an active doorway crossing), cutting continuous sensor power draw dramatically.
- **Auto-Sleep & Single-Button Control (`D7`):**
  - **15-Second OLED Auto-Sleep:** Turns off the OLED after `15000 ms` of inactivity while IR sensors continue counting in the background and wake the screen on the next crossing.
  - **Short Tap (`D7`):** Toggles the OLED screen awake/asleep with an audible confirmation beep.
  - **1.5-Second Hold (`D7`):** Displays `POWER OFF / Count Reset`, resets the count to `0`, powers off both IR sensors, and puts the ATmega328P into hardware deep sleep (`SLEEP_MODE_PWR_DOWN`). Hold for `1.5 s` again to wake.
- **180° Software Display Rotation & Sound Themes:**
  - Uses `display.setRotation(2)` so the OLED can be mounted upside-down cleanly.
  - Includes 3 selectable passive buzzer sound themes via `SOUND_THEME`: `1` (Retro Arcade), `2` (Sci-Fi Scanner, default), and `3` (Musical Arpeggio).

---

## Parts List (Bill of Materials)

| Component | Qty | Notes |
| --- | --- | --- |
| Arduino Nano | 1 | ATmega328P microcontroller |
| Nano I/O Expansion Shield | 1 | Solderless plug-and-play breakout header shield |
| 0.96" I2C OLED Display (SSD1306) | 1 | 128×64 monochrome I2C (`0x3C`) |
| IR Obstacle Sensor Module | 2 | Spaced ~10–15 cm apart along the doorway |
| Passive 2-Pin Buzzer | 1 | Plays entry/exit sound effects |
| 2-Pin Momentary Push Button | 1 | Screen sleep/wake + deep-sleep reset |
| Female-to-Female Jumper Wires | 14 | Use separate jumpers for IR sensors (see wiring note) |
| USB Data Cable | 1 | For uploading code and 5V power |

---

## Wiring & Pinout

> **Important:** Use **individual female-to-female jumper wires** for the IR sensors instead of a joined 3-pin ribbon cable, because most IR module pin orders (`VCC – GND – OUT`) do not match the Nano I/O Shield header order (`S – V – G`). Always plug IR `VCC` into `D5 S` and `D6 S`—not the always-on `5V` rail.

| Component | Component Pin | Nano I/O Shield Header | Function |
| --- | --- | --- | --- |
| **0.96" I2C OLED (SSD1306)** | `VCC` / `GND` / `SCL` / `SDA` | `I2C` → `5V`, `G`, `SCL (A5)`, `SDA (A4)` | Display & I2C bus (`0x3C`) |
| **IR Sensor 1 (Outer / Entry)** | `VCC` / `OUT` / `GND` | `D5 → S` \| `D2 → S` \| `D2 → G` | Switched power (`D5`) & Entry signal (`D2`, active `LOW`) |
| **IR Sensor 2 (Inner / Exit)** | `VCC` / `OUT` / `GND` | `D6 → S` \| `D3 → S` \| `D3 → G` | Switched power (`D6`) & Exit signal (`D3`, active `LOW`) |
| **Passive 2-Pin Buzzer** | `+` (Long) / `−` (Short) | `D4 → S` \| `D4 → G` | Tone output (leave `D4 → V` empty) |
| **2-Pin Push Button** | `Leg 1` / `Leg 2` | `D7 → S` \| `D7 → G` | `INPUT_PULLUP` control (leave `D7 → V` empty) |

See [`DIY Bidirectional Student Counter - Circuit Diagram.pdf`](./DIY%20Bidirectional%20Student%20Counter%20-%20Circuit%20Diagram.pdf) for the full color-coded diagram.

---

## Quick Start (Arduino IDE)

1. Open [`sparkcount/sparkcount.ino`](./sparkcount/sparkcount.ino) in the **Arduino IDE**.
2. Install the required libraries from **Library Manager**:
   - `Adafruit GFX Library` (install dependencies if prompted)
   - `Adafruit SSD1306`
3. Connect the Arduino Nano via USB (with all jumper wires verified against the table above).
4. Configure **Tools**:
   - **Board:** `Arduino Nano`
   - **Processor:** `ATmega328P (Old Bootloader)` *(most Nano boards; use `ATmega328P` if yours uses the new bootloader)*
   - **Port:** Active COM / serial port
5. Click **Upload**. Once uploaded, the buzzer plays the startup chime and the OLED displays `STUDENT COUNTER` with count `0`.

---

## Calibration & Customization

- **IR Range Calibration:** Turn the blue potentiometer on each IR sensor module with a small screwdriver until its indicator LED triggers reliably when a hand/person passes in front of it, and stays off when the doorway is clear.
- **Sound Theme:** Change `#define SOUND_THEME 2` in [`sparkcount/sparkcount.ino`](./sparkcount/sparkcount.ino) to `1` (Retro Arcade), `2` (Sci-Fi Scanner), or `3` (Musical Arpeggio).
- **OLED I2C Address:** If the screen remains blank with verified wiring, change `#define OLED_ADDR 0x3C` to `0x3D`.
- **Auto-Sleep Timeout:** Adjust `SCREEN_TIMEOUT_MS` (default `15000` ms).

---

## Known Limitations

As discussed in the [build video](https://youtu.be/1cEaBAX2Uc8?si=DZPf7gIIOTk-XMAz):
- Low-cost IR obstacle sensors provide an **approximate foot-traffic / occupancy trend** rather than an exact headcount.
- Two people walking shoulder-to-shoulder at the exact same time may register as a single crossing.
- Direct sunlight contains infrared light that can false-trigger IR modules; shade the doorway or add small dark shrouds around the IR LEDs if needed.

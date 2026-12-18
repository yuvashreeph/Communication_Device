# Off-Grid Wireless Communication (STM32 + HC-12)

This folder contains the code (`main.c`) and ready-to-upload binary file (`sample.bin`) for testing wireless communication between two **STM32F411 Black Pill** boards using **HC-12 (433 MHz)** radio modules.

## Files in This Repository
* **`main.c`** — The main C code that sets up the STM32 clock (16 MHz), HC-12 radio (9600 baud), speaker beep (`PA8`), and onboard blue LED (`PC13`).
* **`sample.bin`** — The compiled binary file that you can flash directly onto the STM32 board using STM32CubeProgrammer.

---

## Hardware Needed (Per Device)
* STM32F411 Black Pill board
* HC-12 (433 MHz) radio module with soldered spring antenna
* INMP441 microphone module *(for voice testing)*
* PAM8403 amplifier module + speaker *(for sound output)*
* Jumper wires and breadboard

---

## Pin Connections

### HC-12 Radio → Black Pill
| HC-12 Pin | Black Pill Pin | Note |
| :--- | :--- | :--- |
| `VCC` | `5V` (or `3V3`) | Power |
| `GND` | `G` | Ground |
| `RXD` | `A2` (`USART2_TX`) | Sends data to radio |
| `TXD` | `A3` (`USART2_RX`) | Reads data from radio |
| `SET` | *Unplugged* | Leave empty for normal use |

### Speaker Amplifier (PAM8403) → Black Pill
* Audio Input (`L` / Signal) → `A8` (`PA8` PWM output)
* Power → `5V` and `G`

### Microphone (INMP441) → Black Pill *(for audio test)*
* `VDD` → `3V3`, `GND` → `G`, `L/R` → `G`
* `WS` → `B12`, `SCK` → `B13`, `SD` → `B15`

---

## How to Set Up Sender & Receiver

In `main.c`, change line 8 before building the code:
* **Device 1 (Sender):** Set `#define IS_SENDER 1` — sends `"HELLO\n"` every 2 seconds and blinks the blue LED (`C13`).
* **Device 2 (Receiver):** Set `#define IS_SENDER 0` — listens over the HC-12 radio, blinks the blue LED (`C13`), and plays a beep on the speaker when a message arrives.

---

## How to Build & Upload (`sample.bin`)

1. **Build in STM32CubeIDE:**
   * Open the project, paste `main.c`, save (`Cmd + S` / `Ctrl + S`), and click the **Hammer** icon to build.
   * This generates `sample.bin` inside the `Debug` folder.
2. **Put the Black Pill in Upload Mode:**
   * Hold the **`BOOT0`** button, press and release **`NRST`** once, then let go of **`BOOT0`**.
3. **Flash with STM32CubeProgrammer:**
   * Connect **one** board at a time via USB and click **Connect**.
   * Browse and select **`sample.bin`**.
   * Set the **Start address** to **`0x08000000`**.
   * Click **Start Programming**.
4. **Run the Code:**
   * Click **Disconnect** and press **`NRST`** once on the board.

---

## Quick Troubleshooting
* **No response on the Receiver:** Check that `A2` goes to `RXD` and `A3` goes to `TXD` on both boards, and make sure `SET` is unplugged.
* **Receiver beeps nonstop:** The code checks for any incoming byte; make sure there are no loose wires on `A3`/`GND`, or update the loop to check for the exact word `"HELLO"`.
* **Speaker hum or buzz:** Add a `100 µF` capacitor across `5V` and `GND` near the amplifier, and a `0.1 µF (104)` capacitor from `A8` to `GND`.
* **`failed to download Sector[0]` error:** Click **Full chip erase** in STM32CubeProgrammer, confirm **RDP** is `AA` and all **WRP** boxes are checked under **OB**, then flash again.

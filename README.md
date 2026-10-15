# ESP32-Based Visible Light Communication (VLC)

An experimental **Visible Light Communication (VLC)** system built with ESP32 microcontrollers, exploring how digital data can be transmitted through visible light instead of conventional radio waves.

This project is developed as part of the **CSE2200 hardware project at Pabna University of Science and Technology (PUST), Bangladesh**.

The goal is to build a working optical communication prototype, understand the hardware and software behind it, and explore the engineering challenges of transmitting digital information through light.

## Project Story

It started with a simple question: can we use an LED to transmit digital data and a light sensor to receive it?

The initial prototype used an ESP32, a white LED, and an LDR-based receiver. The transmitter encoded data into changes in light, while the receiver attempted to reconstruct the transmitted information.

Getting the system to work required more than switching an LED on and off. The receiver had to distinguish light from darkness, synchronize with the transmitter, identify valid messages, and check the received data.

The project later moved toward testing the **BPW34 photodiode** as an alternative light detector. This introduced another layer of experimentation: understanding sensor response, circuit behavior, ADC readings, and the difference between detecting light and reliably decoding a digital signal.

The project is being developed incrementally, with circuit experiments and firmware improvements guiding the next steps.

## System Architecture

The basic communication flow is:

```text
             TRANSMITTER
         ┌────────────────┐
         │   ESP32        │
         │ Encode Data    │
         └───────┬────────┘
                 │
                 ▼
         ┌────────────────┐
         │   White LED    │
         │ Modulated Light│
         └───────┬────────┘
                 │
            Visible Light
                 │
                 ▼
         ┌────────────────┐
         │   BPW34        │
         │ Photodiode     │
         └───────┬────────┘
                 │
                 ▼
         ┌────────────────┐
         │   ESP32        │
         │ Decode & Verify│
         └───────┬────────┘
                 │
                 ▼
         ┌────────────────┐
         │ OLED Display   │
         └────────────────┘
              RECEIVER
```

*Note: The BPW34 receiver firmware is fully implemented. End-to-end communication with the BPW34 has not yet been validated in hardware testing.*

## Circuit Diagrams

### 1. Transmitter Circuit

![Transmitter Circuit](transmitter.jpeg)

The transmitter uses an ESP32 (GPIO 18) to encode digital data and drive a white LED through a current-limiting resistor. Changes in LED illumination represent the Manchester-encoded signal.

### 2. Receiver Circuit

![Receiver Circuit](reciever.jpeg)

The receiver uses a BPW34 photodiode (anode on GPIO 34, cathode to 3.3V via a 10 kΩ pull-down resistor to GND) to detect optical signals. The ESP32 ADC (12-bit, 11 dB attenuation) samples the photodiode voltage. An SSD1306 OLED (128×64, I²C address 0x3C) displays reception status and decoded messages. The built-in LED (GPIO 2) indicates the detected light state.

## Components Used

The following table summarizes the main components as implemented in the current firmware.

| Component | Purpose | Status |
|---|---|---|
| ESP32 development board (×2) | Transmitter and receiver processing | Used |
| White LED | Transmits data through visible light | Used (GPIO 18) |
| BPW34 photodiode | Optical receiver | Implemented in firmware |
| 10 kΩ resistor | BPW34 pull-down bias | Used |
| Current-limiting resistor | LED drive (value per LED spec) | Used |
| SSD1306 OLED (128×64) | Displays receiver status and messages | Used (I²C 0x3C) |
| Breadboard and jumper wires | Circuit assembly and prototyping | Used |

*MT3608 boost converter and additional capacitors are not used in the current design.*

## Communication Protocol

The system uses a framed Manchester-encoded protocol. All fields are transmitted MSB first.

### Frame Structure

| Field | Width | Description |
|---|---|---|
| Preamble | 8 bits | `0b10101010` (Manchester: alternating edges for clock recovery) |
| Device ID | 8 bits | ASCII character (`'A'` or `'B'`) |
| Payload Length | 8 bits | Number of payload bytes (1–255) |
| Payload | 8 × *n* bits | ASCII characters |
| CRC-8 | 8 bits | Polynomial `0x07`, computed over payload only |

### Encoding and Timing

- **Encoding**: Manchester (IEEE 802.3 convention)
  - Bit `1` = dark → light (rising edge at mid-bit)
  - Bit `0` = light → dark (falling edge at mid-bit)
- **Nominal bit duration**: 40 ms (25 bits/s effective data rate)
- **Half-bit duration**: 20 ms
- **Idle line state**: Dark (LED off, logic LOW on TX_PIN)
- **Clock recovery**: Receiver measures actual bit period from preamble edges (6 intervals) and re-synchronizes on every mid-bit edge.

### Error Detection

- **CRC-8** (polynomial `0x07`, initial value `0x00`) computed over the payload bytes only.
- Not a standardized CRC; error-detection capability depends on this specific implementation.

## Software and Technologies

- **ESP32**: Embedded processing and GPIO/ADC control.
- **Arduino framework**: Firmware development.
- **C++**: Transmitter and receiver logic.
- **Arduino CLI or Arduino IDE**: Firmware compilation and uploading.
- **Adafruit SSD1306 / Adafruit GFX**: OLED display support (receiver only).
- **Wire (I²C)**: OLED communication at 400 kHz.

## GPIO Assignments

| Function | Transmitter | Receiver |
|---|---|---|
| Data / LED drive | GPIO 18 | — |
| Photodiode ADC | — | GPIO 34 (ADC1_CH6) |
| Built-in LED indicator | — | GPIO 2 |
| OLED SDA / SCL | — | Default I²C pins (GPIO 21 / 22) |

## Firmware Files

- `Transmitter/Transmitter.ino` — Menu-driven transmitter (Serial at 115200 baud). Select target device (`A`/`B`), enter message, transmits frame.
- `Reciever/Reciever.ino` — Autonomous receiver with OLED UI. State machine: preamble detection → device ID match → length → payload → CRC verification → display.

## Current Project Status

| Feature | Status |
|---|---|
| LED-based optical transmitter (Manchester) | Implemented in firmware |
| LDR-based receiver | Earlier prototype only (not in current firmware) |
| BPW34-based receiver firmware | Fully implemented |
| Short-range optical communication (LDR) | Demonstrated in earlier tests |
| Device ID validation | Implemented in current firmware |
| CRC-8 validation | Implemented in current firmware |
| BPW34 light-response (ADC) | Tested independently (dark ~0, light ~190 at 5 cm) |
| BPW34 end-to-end communication | **Not yet verified in hardware** |
| Improved range and transmission speed | Future work |

### BPW34 Photodiode Experiment (Standalone Test)

An independent test measured BPW34 ADC response using the receiver ADC configuration (12-bit, 11 dB attenuation, 8-sample average):

| Condition | Approximate ADC Reading |
|---|---:|
| Darkness | 0 |
| Illuminated by transmitter LED at ~5 cm | 190 |

The receiver firmware uses hysteresis thresholds `LIGHT_ON = 90` and `LIGHT_OFF = 60` for edge detection.

*These measurements indicate the tested circuit responds to illumination. They do not establish maximum detection distance, communication speed, noise immunity, or successful end-to-end decoding through the BPW34.*

## Limitations

- Requires a suitable optical path between transmitter and receiver.
- Ambient light may affect receiver measurements; hysteresis helps but does not eliminate interference.
- Detection distance depends on LED output, sensor sensitivity, circuit design, and alignment.
- Reliable communication requires accurate synchronization and signal interpretation.
- BPW34 end-to-end communication has not been validated in hardware.
- Communication speed (25 bps effective) and error rates need systematic measurement.
- The prototype is not a complete Li-Fi networking system and does not claim to replace conventional Wi-Fi.

## Future Improvements

- Validate BPW34 end-to-end communication in hardware.
- Improve optical signal conditioning and noise immunity.
- Refine synchronization and bit sampling under varying conditions.
- Measure reliable communication distance and throughput.
- Test under different ambient lighting conditions.
- Improve packet validation and error handling.
- Test longer payloads and multiple device identifiers.
- Document repeatable experiments with measured results.

## Learning Outcomes

This project provides practical experience with:

- Embedded systems and ESP32 programming.
- Basic digital communication and packet framing.
- Manchester encoding and clock recovery.
- Optical signal transmission and detection.
- Analog-to-digital conversion and hysteresis.
- Electronic circuit assembly and debugging.
- Sensor characterization and experimental measurement.
- Hardware and firmware integration.
- Error detection and communication reliability.

## Academic Context

**Course:** CSE2200 — Hardware Project  
**Institution:** Pabna University of Science and Technology (PUST), Bangladesh

This is an educational prototype intended to explore the principles and practical challenges of visible light communication through iterative hardware development and software testing.

## Conclusion

This project explores the path from a simple LED-and-sensor experiment to an embedded optical communication system. The earlier LDR-based prototype established an initial foundation, while the BPW34 receiver firmware implements a complete Manchester-framed protocol with CRC-8 validation.

The next milestone is to integrate the photodiode into the complete communication system, verify end-to-end data transmission in hardware, and measure performance under controlled conditions.

The emphasis is not just on making the circuit work, but on understanding why it works, identifying its limitations, and improving it through engineering experiments.
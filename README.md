# SBUS-Control


This project provides an ESP32-based solution for controlling a brushless motor with an ESC (Electronic Speed Controller) using an RC transmitter. It reads SBUS signals from a receiver and translates them into Bidirectional DShot commands, allowing for forward, reverse, and neutral motor control.

This implementation is specifically configured for a LILYGO T-Display board and uses the DShot300 protocol. It includes a failsafe mechanism to stop the motor if the SBUS signal is lost.

## Features

*   **SBUS Input:** Reads control data from an RC receiver using the SBUS protocol.
*   **Bidirectional DShot Control:** Controls an ESC using Bidirectional DShot, enabling both forward and reverse motor operation.
*   **Throttle Mapping:** Maps the RC transmitter's throttle stick position to forward, reverse, and neutral motor commands.
*   **Signal Failsafe:** Automatically stops the motor if the SBUS signal from the receiver is lost for more than one second.
*   **Debug Output:** Prints SBUS channel values and corresponding DShot commands to the Serial Monitor for easy calibration and debugging.

## Hardware Requirements

*   **Microcontroller:** ESP32 board (the project is configured for a LILYGO T-Display).
*   **ESC:** An ESC that supports Bidirectional DShot (sometimes called "3D Mode").
*   **Motor:** A brushless DC (BLDC) motor compatible with your ESC.
*   **RC System:** An RC transmitter and a compatible receiver with SBUS output.

## Wiring

Connect the components to your ESP32 board according to the pin definitions in the source code:

| Component             | ESP32 Pin  |
| --------------------- | ---------- |
| ESC Signal Wire       | `GPIO 25`  |
| SBUS Receiver Signal  | `GPIO 15`  |

*Note: The SBUS library uses `Serial2`. The receiver pin is explicitly set to `GPIO 15`, which acts as the RX pin for this setup.*

## Software Dependencies

This project is built using PlatformIO. The necessary libraries will be installed automatically when you open the project in a PlatformIO-compatible IDE (like VSCode with the PlatformIO extension).

*   **Framework:** `arduino`
*   **Libraries:**
    *   `bolderflight/Bolder Flight Systems SBUS @ ^8.1.4`
    *   `moddingear/ESP32 ESC @ ^1.0.0`

## Getting Started

### 1. Setup

1.  Clone this repository to your local machine.
2.  Open the cloned directory in Visual Studio Code with the PlatformIO extension installed.
3.  Connect your hardware as described in the [Wiring](#wiring) section.

### 2. Calibration

Before operating the motor, you **must** calibrate the controller to your specific RC transmitter.

1.  Upload the firmware to your ESP32 board.
2.  Open the PlatformIO Serial Monitor (or any other serial terminal) with the baud rate set to `115200`.
3.  Power on your RC transmitter and receiver.
4.  You should see output similar to this:
    ```
    --- SBUS Signal Acquired! ---
    SBUS CH2: 1024   | DShot CMD: 0  | Mode: NEUTRAL
    SBUS CH2: 1024   | DShot CMD: 0  | Mode: NEUTRAL
    ```
5.  Move the throttle stick (Channel 2 is used by default) to its **minimum**, **center**, and **maximum** positions. Note the values displayed under `SBUS CH2`.
6.  Open the `src/main.cpp` file and update the following calibration values with the ones you just recorded:

    ```cpp
    // --- USER CALIBRATION ---
    #define SBUS_MIN     252   // Your observed minimum value
    #define SBUS_CENTER  1024  // Your observed center value
    #define SBUS_MAX     1796  // Your observed maximum value
    ```
7.  Save the file and re-upload the firmware to your board.

### 3. Operation

After successful calibration and uploading:
*   **Safety First:** Ensure the motor propeller is removed or the setup is otherwise secured before powering the ESC.
*   Power on the ESP32, ESC, and RC system.
*   The ESC will arm, typically indicated by a series of beeps.
*   Moving the throttle stick up from the center position will spin the motor forward.
*   Moving the throttle stick down from the center position will spin the motor in reverse.
*   Keeping the stick in the center (within the deadband) will stop the motor.
*   If the SBUS signal is lost, the motor will stop automatically as a safety measure.

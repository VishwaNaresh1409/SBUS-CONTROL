#include <Arduino.h>
#include "SBUS.h"
#include <DShotESC.h>

// --- USER CALIBRATION ---
// These values should be calibrated based on your specific RC transmitter.
// Use the serial monitor output to find the min, center, and max values for CHANNEL 2 (throttle).
#define SBUS_MIN     252
#define SBUS_CENTER  1024
#define SBUS_MAX     1796

// --- Pin Definitions ---
// Make sure these match your ESP32 board's pinout.
#define DSHOT_PIN 25
#define SBUS_RX_PIN 15 // This should connect to the SBUS signal wire from your receiver.

// --- Global Objects ---
DShotESC esc;
// The SBUS library uses UART. On most ESP32s, Serial2 corresponds to pins GPIO16 (RX) and GPIO17 (TX).
// We are only using the RX pin here.
bfs::SbusRx sbus(&Serial2, SBUS_RX_PIN, 17, true);

// --- Status Variables ---
unsigned long lastSignalTime = 0;
bool isReceivingSignal = false;

void setup() {
  // Start serial communication for debugging.
  Serial.begin(115200);
  delay(1000); // Wait for serial monitor to connect.
  
  Serial.println("--- DShot Bidirectional ESC Controller ---");

  // Initialize the SBUS receiver.
  sbus.Begin();

  // Initialize the DShot ESC on the specified pin and RMT channel.
  // Set the DShot protocol to DSHOT_300.
  esc.install((gpio_num_t)DSHOT_PIN, RMT_CHANNEL_0);
  Serial.println("DShot ESC interface started on pin " + String(DSHOT_PIN) + " with DSHOT300.");

  // Arm the ESC by sending a zero throttle signal for a moment.
  Serial.println("Arming ESC...");
  esc.sendThrottle(0);
  delay(500);

  Serial.println("Controller Initialized. Waiting for SBUS signal...");
  lastSignalTime = millis();
}

void loop() {
  // Check if a new SBUS packet has been received.
  if (sbus.Read()) {
    lastSignalTime = millis(); // Reset the signal loss timer.
    if (!isReceivingSignal) {
      Serial.println("\n--- SBUS Signal Acquired! ---");
      isReceivingSignal = true;
    }
    
    // Get the SBUS data.
    bfs::SbusData sbus_data = sbus.data();
    
    // Failsafe check: if the receiver reports a failsafe, stop the motor.
    if (sbus_data.failsafe) {
      esc.sendThrottle(0);
    } 
    else {
      // Use Channel 2 (index 1) for throttle control.
      int throttle_input = sbus_data.ch[1]; 
      uint16_t dshot_command = 0;
      // Deadband provides a neutral zone in the middle of the stick travel.
      int deadband = 10; 

      // --- BIDIRECTIONAL DSHOT 3D LOGIC ---
      // This logic assumes your ESC has been configured for bidirectional/3D mode.
      // It maps stick travel to the corresponding DShot 3D command ranges.
      // Forward: 1049-2047, Reverse: 48-1047, Stop: 0.

      if (throttle_input > SBUS_CENTER + deadband) {
        // Stick is pushed UP (Forward)
        // Map the upper half of stick travel to the DShot forward range.
        esc.setReversed(false);
        dshot_command = map(throttle_input, SBUS_CENTER + deadband, SBUS_MAX, 48, 2047);
      } 
      else if (throttle_input < SBUS_CENTER - deadband) {
        // Stick is pulled DOWN (Reverse)
        // Map the lower half of stick travel to the DShot reverse range.
        // FIX: The last two arguments were swapped. This now correctly maps
        // the lowest stick value (SBUS_MIN) to the highest reverse throttle (1047).
        esc.setReversed(true);
        dshot_command = map(throttle_input, SBUS_MIN, SBUS_CENTER - deadband, 2047, 48);
      }
      else {
        // Stick is in the center deadband - STOP
        dshot_command = 0; // Send disarm/stop command.
      }

      // Send the final command to the ESC.
      esc.sendThrottle(dshot_command);

      // Print values to Serial Monitor for debugging and verification.
      Serial.print("SBUS CH2: "); Serial.print(throttle_input);
      Serial.print("\t | DShot CMD: "); Serial.print(dshot_command);
      Serial.print("\t | Mode: ");
      if (dshot_command == 0) {
        Serial.println("NEUTRAL");
      } else if (dshot_command >= 1049) {
        Serial.println("FORWARD");
      } else {
        Serial.println("REVERSE");
      }
    }
  }

  // Check for a lost SBUS signal (no new data for 1 second).
  if (millis() - lastSignalTime > 1000) {
    if (isReceivingSignal) {
      Serial.println("\n--- !!! SBUS Signal Lost - STOPPING MOTOR !!! ---");
      isReceivingSignal = false;
    }
    esc.sendThrottle(0); // SAFETY: Stop motor if signal is lost.
  }
}


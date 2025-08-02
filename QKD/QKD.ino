// Step by Step Code for Arduino UNO R4 Simulation

#include <Arduino.h>

// UART (Serial) Setup
#define UART_BAUD   115200

// GPIO Control for Quantum Hardware
#define PHOTON_SRC_PIN   2  // Output: trigger photon source (choose available pin)
#define BASIS_SEL_PIN    3  // Output: set measurement basis (choose available pin)
#define DETECTOR_PIN     4  // Input: read detector result (choose available pin)

// Initialization
void setup() {
    Serial.begin(UART_BAUD); // For debug output and UART comms

    pinMode(PHOTON_SRC_PIN, OUTPUT);
    pinMode(BASIS_SEL_PIN, OUTPUT);
    pinMode(DETECTOR_PIN, INPUT);

    digitalWrite(PHOTON_SRC_PIN, LOW);
    digitalWrite(BASIS_SEL_PIN, LOW);

    Serial.println("Quantum protocol simulation started.");
}

// Example: Sending and Receiving Quantum States

void transmit_photon(uint8_t bit, uint8_t basis) {
    digitalWrite(BASIS_SEL_PIN, basis);         // Set basis (e.g., 0: rectilinear, 1: diagonal)
    digitalWrite(PHOTON_SRC_PIN, bit);          // Set bit value (e.g., 0: H, 1: V)
    delayMicroseconds(10);                      // Pulse duration
    digitalWrite(PHOTON_SRC_PIN, LOW);          // Reset
}

uint8_t measure_photon(uint8_t basis) {
    digitalWrite(BASIS_SEL_PIN, basis);         // Set measurement basis
    delayMicroseconds(10);                      // Allow hardware to settle
    return digitalRead(DETECTOR_PIN);           // Read detector (0 or 1)
}

// UART Data Exchange for Protocol Steps

void uart_send_bytes(const uint8_t* data, int len) {
    Serial.write(data, len);
    Serial.flush();
}

int uart_receive_bytes(uint8_t* data, int maxlen, unsigned long timeout_ms) {
    unsigned long t0 = millis();
    int i = 0;
    while (i < maxlen && (millis() - t0 < timeout_ms)) {
        if (Serial.available()) {
            data[i++] = Serial.read();
        }
    }
    return i;
}

// Example main loop (for demonstration)
void loop() {
    // Simulate sending a photon with random bit and basis
    uint8_t bit = random(0, 2);
    uint8_t basis = random(0, 2);
    transmit_photon(bit, basis);

    // Simulate measurement
    uint8_t result = measure_photon(basis);

    // Send result over UART
    uart_send_bytes(&result, 1);

    // Print to serial monitor for debugging
    Serial.print("Sent bit: "); Serial.print(bit);
    Serial.print(", basis: "); Serial.print(basis);
    Serial.print(", measured: "); Serial.println(result);

    delay(1000); // Wait 1 second before next round
}
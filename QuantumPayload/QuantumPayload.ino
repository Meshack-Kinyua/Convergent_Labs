// Quantum Communication on OBC

#include <Arduino.h>

// Quantum hardware GPIO pins
#define PHOTON_TX_PIN  16   // GPIO for photon source trigger
#define PHOTON_RX_PIN  17   // GPIO for photon detector read

// UART for classical comms
#define UART_BAUD      115200

// Protocol parameters
#define N              128  // Number of photons per round

// Storage for protocol data
uint8_t bits[N], bases[N], results[N], peer_bases[N], peer_results[N], sifted_key[N];
int key_len = 0;

// Advanced: Key storage (simulate with RTC RAM or SPIFFS/EEPROM as needed)
uint8_t key_store[256];
int key_store_len = 0;

// Error correction and privacy amplification stubs
void error_correction(uint8_t* key, int& len) {
    // Simple parity check (replace with real ECC for production)
    for (int i = 0; i < len-1; i += 2) {
        if (key[i] != key[i+1]) key[i] = 0; // force agreement for demo
    }
}

void privacy_amplification(uint8_t* key, int& len) {
    // Simple compression (replace with hash or Toeplitz matrix for production)
    int j = 0;
    for (int i = 0; i < len-1; i += 2)
        key[j++] = key[i] ^ key[i+1];
    len = j;
}

// RNG using Arduino functions
void setup_random() {
    // Seed with analog noise from an unconnected analog pin
    randomSeed(analogRead(A0));
}
uint8_t random_bit()   { return random(2); }
uint8_t random_basis() { return random(2); }

// UART send/receive helpers
void uart_send_bytes(const uint8_t* data, int len) {
    Serial2.write(data, len);
    Serial2.flush();
}

int uart_receive_bytes(uint8_t* data, int maxlen, unsigned long timeout_ms) {
    unsigned long t0 = millis();
    int i = 0;
    while (i < maxlen && (millis() - t0 < timeout_ms)) {
        if (Serial2.available()) data[i++] = Serial2.read();
    }
    return i;
}

// Quantum Control on GPIO

// Simulate photon transmission (for a real system, trigger photon source)
void transmit_photon(uint8_t bit, uint8_t basis) {
    // Encode polarization as two bits: [bit, basis]
    digitalWrite(PHOTON_TX_PIN, (bit << 1) | basis);
    delayMicroseconds(10); // Pulse width
    digitalWrite(PHOTON_TX_PIN, LOW);
}

// Simulate photon measurement (for a real system, read detector)
uint8_t measure_photon(uint8_t basis) {
    // Set measurement basis (could be a modulator GPIO)
    digitalWrite(PHOTON_RX_PIN, basis);
    delayMicroseconds(10);
    // Read detector (simulate here)
    return random_bit(); // Replace with digitalRead for real hardware
}

//Protocol Roles and Harness

//#define ROLE_ALICE
#define ROLE_BOB

void setup() {
    Serial.begin(115200); // Debug
    Serial2.begin(UART_BAUD); // Classical comms
    pinMode(PHOTON_TX_PIN, OUTPUT);
    pinMode(PHOTON_RX_PIN, OUTPUT); // For basis selection (simulate)
    digitalWrite(PHOTON_TX_PIN, LOW);
    digitalWrite(PHOTON_RX_PIN, LOW);
    setup_random(); // Seed the RNG
    delay(1000);
}

void loop() {
    key_len = 0;

#ifdef ROLE_ALICE
    // Alice: Prepare and transmit photons
    for (int i = 0; i < N; i++) {
        bits[i] = random_bit();
        bases[i] = random_basis();
        transmit_photon(bits[i], bases[i]);
        delayMicroseconds(100); // Simulate photon interval
    }
    // Send bases to Bob over UART
    uart_send_bytes(bases, N);

    // Receive Bob's bases and results
    uart_receive_bytes(peer_bases, N, 2000);
    uart_receive_bytes(peer_results, N, 2000);

    // Sift key: keep bits where bases match
    for (int i = 0; i < N; i++) {
        if (bases[i] == peer_bases[i]) {
            sifted_key[key_len++] = bits[i];
        }
    }

    // Error correction and privacy amplification
    error_correction(sifted_key, key_len);
    privacy_amplification(sifted_key, key_len);

    // Store key
    memcpy(key_store, sifted_key, key_len);
    key_store_len = key_len;

    Serial.print("Alice: Key generated, length=");
    Serial.println(key_len);

    delay(10000);

#else // ROLE_BOB
    // Bob: Receive Alice's bases
    uart_receive_bytes(peer_bases, N, 2000);

    // For each photon, choose basis, measure, and store result
    for (int i = 0; i < N; i++) {
        bases[i] = random_basis();
        results[i] = measure_photon(bases[i]);
        delayMicroseconds(100);
    }

    // Send Bob's bases and results to Alice
    uart_send_bytes(bases, N);
    uart_send_bytes(results, N);

    // Sift key: keep results where bases match
    for (int i = 0; i < N; i++) {
        if (bases[i] == peer_bases[i]) {
            sifted_key[key_len++] = results[i];
        }
    }

    // Error correction and privacy amplification
    error_correction(sifted_key, key_len);
    privacy_amplification(sifted_key, key_len);

    // Store key
    memcpy(key_store, sifted_key, key_len);
    key_store_len = key_len;

    Serial.print("Bob: Key generated, length=");
    Serial.println(key_len);


    delay(10000);
#endif
}

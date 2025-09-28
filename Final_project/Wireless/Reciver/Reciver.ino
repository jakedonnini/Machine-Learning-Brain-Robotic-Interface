#include <esp_now.h>
#include <WiFi.h>
#include <HardwareSerial.h>

// Structure to hold the received data
typedef struct {
    int value;
} DataPacket;

DataPacket receivedData;


// UART configuration
const int TX_PIN = 17; // Change to the TX pin you want to use (default GPIO17 for Serial1 TX)
const int RX_PIN = 18;
const int BAUD_RATE = 9600;

HardwareSerial TransSerial(1);

void onReceive(const esp_now_recv_info_t *recvInfo, const uint8_t *data, int dataLen) {
    memcpy(&receivedData, data, sizeof(receivedData));
    Serial.print("Received value: ");
    Serial.println(receivedData.value);

    // Send the received value over UART
    TransSerial.println(receivedData.value);
}

void setup() {
    Serial.begin(115200); // USB Serial for debugging

    // Initialize Serial1 for UART communication
    TransSerial.begin(BAUD_RATE, SERIAL_8N1, RX_PIN, TX_PIN); // Use TX_PIN, no RX configured
    TransSerial.print("TransSerial");
    // Initialize Wi-Fi in station mode
    WiFi.mode(WIFI_STA);
    Serial.println("MAC Address: " + WiFi.macAddress());

    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("ESP-NOW initialization failed!");
        return;
    }
    esp_now_register_recv_cb(onReceive);
}

void loop() {
   // Check if data is available on the UART RX pin
    if (TransSerial.available()) {
        String incomingData = TransSerial.readStringUntil('\n'); // Read until newline
        Serial.print("Received from RX pin: ");
        Serial.println(incomingData);
    }
}

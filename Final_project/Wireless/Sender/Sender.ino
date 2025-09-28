#include <esp_now.h>
#include <WiFi.h>

// Structure to hold the integer data
typedef struct {
    int value;
} DataPacket;

DataPacket dataToSend;

// set pin numbers 
int leftPin = 1;
int forwardPin = 38;
int rightPin = 33;

int valueUpdatedFlag = 0;
int zeroSent = 0;
int oldValue = 0;

// MAC address of the receiver
uint8_t receiverMAC[] = {0x60, 0x55, 0xF9, 0xEB, 0xE3, 0x76}; 

void onSend(const uint8_t *macAddr, esp_now_send_status_t status) {
    Serial.print("Send Status: ");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Failed");
}

void setup() {
    Serial.begin(115200);
    
    // Initialize Wi-Fi in station mode
    WiFi.mode(WIFI_STA);
    Serial.println("MAC Address: " + WiFi.macAddress());

    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("ESP-NOW initialization failed!");
        return;
    }
    esp_now_register_send_cb(onSend);

    // Add receiver peer
    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, receiverMAC, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("Failed to add peer!");
        return;
    }

    pinMode(leftPin, INPUT);
    pinMode(forwardPin, INPUT);
    pinMode(rightPin, INPUT);
}

void loop() {

  int leftValue = digitalRead(leftPin);
  int forwardValue = digitalRead(forwardPin);
  int rightValue = digitalRead(rightPin);

  // send 1 for left
  // send 2 for forward
  // send 3 for right
  // send 0 for stop

  if (leftValue && !forwardValue && !rightValue) {
    dataToSend.value = 1;
    valueUpdatedFlag = 0;
    zeroSent = 0;
  } else if (!leftValue && forwardValue && !rightValue) {
    dataToSend.value = 2;
    valueUpdatedFlag = 0;
    zeroSent = 0;
  } else if (!leftValue && !forwardValue && rightValue) {
    dataToSend.value = 3;
    valueUpdatedFlag = 0;
    zeroSent = 0;
  } else if (!zeroSent) {
    dataToSend.value = 0;
    valueUpdatedFlag = 0;
    zeroSent = 1;
  }

  // only send data if the values have updated
  if (!valueUpdatedFlag && (oldValue != dataToSend.value)) {
    Serial.print("Sending value: ");
    Serial.println(dataToSend.value);
    oldValue = dataToSend.value;

    esp_err_t result = esp_now_send(receiverMAC, (uint8_t *)&dataToSend, sizeof(dataToSend));
    if (result == ESP_OK) {
      Serial.println("Data sent successfully");
      valueUpdatedFlag = 1;
    } else {
      Serial.println("Error sending data");
    }
  }

  delay(50);
}

#include <SPI.h>
#include <LoRa.h>

// LoRa Pins
#define LORA_SCK 26
#define LORA_MISO 12
#define LORA_MOSI 13
#define LORA_SS 25
#define LORA_RST 14
#define LORA_DIO0 27

#define BUTTON_PIN 32
#define LED_PIN 2  // Built-in LED

bool sendMode = false;  // false = receiver, true = sender
unsigned long lastSendTime = 0;
const long sendInterval = 2000;  // 2 seconds

bool lastButtonState = HIGH;
String messageToSend = "";

void setup() {
  Serial.begin(115200);
  while (!Serial);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.println("Initializing LoRa...");
  delay(100);  // small delay before initializing LoRa

  // Explicit SPI initialization
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_SS);
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(433E6)) {
    Serial.println("❌ LoRa init failed!");
    while (true);
  }

  Serial.println("✅ LoRa Initialized Successfully!");
  Serial.println("Mode: RECEIVER");
}

void loop() {
  checkButton();

  if (sendMode) {
    digitalWrite(LED_PIN, HIGH);
    senderLoop();
  } else {
    digitalWrite(LED_PIN, LOW);
    receiverLoop();
  }
}

// Button toggle logic only (LoRa stays untouched)
void checkButton() {
  bool buttonState = digitalRead(BUTTON_PIN);
  if (buttonState == LOW && lastButtonState == HIGH) {
    delay(50);  // debounce
    if (digitalRead(BUTTON_PIN) == LOW) {
      sendMode = !sendMode;
      if (sendMode) {
        Serial.println("\n🔁 Switched to SENDER MODE");
        Serial.println("Type message in Serial to send:");
      } else {
        Serial.println("\n📡 Switched to RECEIVER MODE");
      }
    }
  }
  lastButtonState = buttonState;
}

// Non-blocking sender loop
void senderLoop() {
  // Read message from Serial
  if (Serial.available() > 0) {
    messageToSend = Serial.readStringUntil('\n');
    messageToSend.trim();
    if (messageToSend.length() > 0) {
      Serial.print("📤 Message set to: ");
      Serial.println(messageToSend);
    }
  }

  // Send message at fixed interval
  if (millis() - lastSendTime > sendInterval && messageToSend.length() > 0) {
    LoRa.beginPacket();
    LoRa.print(messageToSend);
    LoRa.endPacket();

    Serial.print("➡ Sent: ");
    Serial.println(messageToSend);

    lastSendTime = millis();
  }
}

// Non-blocking receiver loop
void receiverLoop() {
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String incoming = "";
    while (LoRa.available()) {
      incoming += (char)LoRa.read();
    }

    Serial.println("📩 Received: " + incoming);
    Serial.print("RSSI: ");
    Serial.println(LoRa.packetRssi());
  }
}

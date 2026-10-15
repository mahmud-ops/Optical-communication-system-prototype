#define TX_PIN 18

// Total time per data bit. Each bit is sent as two halves (Manchester).
const unsigned long BIT_DURATION = 100;          // ms per bit (10 bits/sec)
const unsigned long HALF_BIT = BIT_DURATION / 2; // ms per half-bit

// State machine for Serial setup menu
enum MenuState {
  SELECT_DEVICE,
  ENTER_MESSAGE
};

MenuState currentMenuState = SELECT_DEVICE;
char targetDevice = 'A';

// =====================================================
// CRC-8 CALCULATION (Polynomial 0x07)
// =====================================================
uint8_t calculateCRC8(const String& message) {
  uint8_t crc = 0x00;
  for (size_t i = 0; i < message.length(); i++) {
    crc ^= (uint8_t)message[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      if (crc & 0x80) {
        crc = (crc << 1) ^ 0x07;
      } else {
        crc <<= 1;
      }
    }
  }
  return crc;
}

// =====================================================
// MANCHESTER ENCODING
//   bit 1 = dark  then light  (rising edge in the middle)
//   bit 0 = light then dark   (falling edge in the middle)
// =====================================================
void sendBit(uint8_t bitVal) {
  digitalWrite(TX_PIN, bitVal ? LOW : HIGH);   // first half
  delay(HALF_BIT);
  digitalWrite(TX_PIN, bitVal ? HIGH : LOW);   // second half
  delay(HALF_BIT);
}

void sendByte(uint8_t value) {
  for (int bit = 7; bit >= 0; bit--) {
    uint8_t bitVal = (value >> bit) & 1;
    sendBit(bitVal);
  }
}

void sendPreamble() {
  const uint8_t PREAMBLE = 0b10101010;
  sendByte(PREAMBLE);
}

void sendMessage(char destDevice, const String& message) {
  if (message.length() > 255) {
    Serial.println("ERROR: Message too long. Maximum is 255 characters.");
    return;
  }

  uint8_t length = (uint8_t)message.length();
  uint8_t crcVal = calculateCRC8(message);

  // Print everything BEFORE transmitting so Serial output
  // can't disturb the timing in the middle of a frame.
  Serial.println("\n--- Starting Transmission (Manchester) ---");
  Serial.println("Preamble: 10101010");
  Serial.print("Target Device ID: ");
  Serial.println(destDevice);
  Serial.print("Payload length: ");
  Serial.println(length);
  Serial.print("Payload: ");
  Serial.println(message);
  Serial.print("CRC-8: 0x");
  if (crcVal < 0x10) Serial.print("0");
  Serial.println(crcVal, HEX);
  Serial.flush();

  // Start from a known dark (idle) state.
  digitalWrite(TX_PIN, LOW);
  delay(BIT_DURATION * 3);

  sendPreamble();                    // 1. Preamble
  sendByte((uint8_t)destDevice);     // 2. Device ID
  sendByte(length);                  // 3. Payload length

  for (size_t i = 0; i < message.length(); i++) {   // 4. Payload
    sendByte((uint8_t)message[i]);
  }

  sendByte(crcVal);                  // 5. CRC-8

  // Return to dark (idle) state.
  digitalWrite(TX_PIN, LOW);
  delay(BIT_DURATION * 3);

  Serial.println("--- Transmission Complete ---\n");
}

void promptDeviceSelection() {
  currentMenuState = SELECT_DEVICE;
  Serial.println("\n------------------------------------");
  Serial.println("Select Target Device (Press 'A' or 'B'):");
}

void promptMessageEntry() {
  currentMenuState = ENTER_MESSAGE;
  Serial.print("Target Selected: ");
  Serial.println(targetDevice);
  Serial.println("Enter message to transmit:");
}

void setup() {
  Serial.begin(115200);

  pinMode(TX_PIN, OUTPUT);
  digitalWrite(TX_PIN, LOW);

  Serial.println("\n====================================");
  Serial.println("  Li-Fi Optical Transmitter");
  Serial.println("  (Manchester encoding)");
  Serial.println("====================================");

  Serial.print("Bit duration: ");
  Serial.print(BIT_DURATION);
  Serial.println(" ms (two halves of ");
  Serial.print(HALF_BIT);
  Serial.println(" ms each)");
  Serial.println("Encoding: 1 = dark->light, 0 = light->dark");
  Serial.println("Protocol:");
  Serial.println("  Preamble -> Device ID -> Length -> Payload -> CRC-8");

  promptDeviceSelection();
}

void loop() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    if (input.length() == 0) return;

    if (currentMenuState == SELECT_DEVICE) {
      char selected = toupper(input[0]);
      if (selected == 'A' || selected == 'B') {
        targetDevice = selected;
        promptMessageEntry();
      } else {
        Serial.println("Invalid selection! Please enter 'A' or 'B'.");
      }
    }
    else if (currentMenuState == ENTER_MESSAGE) {
      sendMessage(targetDevice, input);

      // Reset flow back to device selection for next packet
      promptDeviceSelection();
    }
  }
}
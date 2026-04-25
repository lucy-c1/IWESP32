#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

#define STEP_PIN 23
#define DIR_PIN 22

#define SERVICE_UUID "12345678-1234-1234-1234-1234567890ab"
#define CHARACTERISTIC_UUID "abcd1234-1234-1234-1234-abcdef123456"

#define STEP_PIN_17 18
#define DIR_PIN_17 19
#define EN_PIN_17 21

BLECharacteristic *pCharacteristic;

// motor function
void moveSteps(int steps, bool direction) {
  digitalWrite(DIR_PIN, direction);
  int delayTime = 300;

  for (int i = 0; i < steps; i++) {
    digitalWrite(STEP_PIN, HIGH);
    delayMicroseconds(delayTime);
    digitalWrite(STEP_PIN, LOW);
    delayMicroseconds(delayTime);

    // make sure connection stays alive
    if (i % 100 == 0) {
      delay(1);
    }
  }
}

void moveBoth(int steps23, bool dir23, int steps17, bool dir17) {
  digitalWrite(DIR_PIN, dir23);
  digitalWrite(EN_PIN_17, LOW);
  digitalWrite(DIR_PIN_17, dir17);

  int delay23 = 300;
  int delay17 = 800;

  int stepCount23 = 0;
  int stepCount17 = 0;

  unsigned long lastStep23 = micros();
  unsigned long lastStep17 = micros();
  unsigned long lastYield = millis(); // keep-alive timer

  while (stepCount23 < steps23 || stepCount17 < steps17) {
    unsigned long now = micros();

    // NEMA 23
    if (stepCount23 < steps23 && now - lastStep23 >= delay23) {
      digitalWrite(STEP_PIN, HIGH);
      delayMicroseconds(2);
      digitalWrite(STEP_PIN, LOW);
      lastStep23 = now;
      stepCount23++;
    }

    // NEMA 17
    if (stepCount17 < steps17 && now - lastStep17 >= delay17) {
      digitalWrite(STEP_PIN_17, HIGH);
      delayMicroseconds(2);
      digitalWrite(STEP_PIN_17, LOW);
      lastStep17 = now;
      stepCount17++;
    }

    // keep system alive every 1ms
    if (millis() - lastYield >= 1) {
      delay(1);
      lastYield = millis();
    }
  }

  digitalWrite(EN_PIN_17, HIGH);
}

// handles incoming Bluetooth commands
class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) {
    String value = pCharacteristic->getValue();

    Serial.print("Received: ");
    Serial.println(value);

    if (value.length() == 0) return;

    // dir23:steps23:dir17:steps17
    int firstColon = value.indexOf(':');
    int secondColon = value.indexOf(':', firstColon + 1);
    int thirdColon = value.indexOf(':', secondColon + 1);

    if (firstColon == -1 || secondColon == -1 || thirdColon == -1) {
      Serial.println("Invalid format");
      return;
    }

    // parse
    char dir23Char = value.charAt(0);
    int steps23 = value.substring(firstColon + 1, secondColon).toInt();

    char dir17Char = value.charAt(secondColon + 1);
    int steps17 = value.substring(thirdColon + 1).toInt();

    bool dir23 = (dir23Char == 'f');
    bool dir17 = (dir17Char == 'f');

    Serial.println("--- Parsed ---");
    Serial.print("23 Dir: "); Serial.println(dir23);
    Serial.print("23 Steps: "); Serial.println(steps23);
    Serial.print("17 Dir: "); Serial.println(dir17);
    Serial.print("17 Steps: "); Serial.println(steps17);

    // move both motors
    moveBoth(steps23, dir23, steps17, dir17);
  }
};

void moveSteps17(int steps, bool direction) {
  digitalWrite(EN_PIN_17, LOW);
  digitalWrite(DIR_PIN_17, direction);

  int delayTime = 400;

  for (int i = 0; i < steps; i++) {
    digitalWrite(STEP_PIN_17, HIGH);
    delayMicroseconds(delayTime);
    digitalWrite(STEP_PIN_17, LOW);
    delayMicroseconds(delayTime);

    if (i % 100 == 0) delay(1);
  }

  digitalWrite(EN_PIN_17, HIGH);
}

void setup() {
  Serial.begin(115200);

  pinMode(STEP_PIN, OUTPUT);
  pinMode(DIR_PIN, OUTPUT);

  pinMode(STEP_PIN_17, OUTPUT);
  pinMode(DIR_PIN_17, OUTPUT);
  pinMode(EN_PIN_17, OUTPUT);

  // Initialize BLE
  BLEDevice::init("ESP32_GANTRY");
  BLEServer *pServer = BLEDevice::createServer();
  BLEService *pService = pServer->createService(SERVICE_UUID);

  pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
  );

  pCharacteristic->setCallbacks(new MyCallbacks());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();

  Serial.println("BLE ready");
}

void loop() {
  // nothing needed
  // moveSteps17(400, true);
  // delay(1000);
  // moveSteps17(400, false);
  // delay(1000);
}
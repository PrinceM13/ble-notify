#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <ArduinoJson.h>

// ================= UUIDs =================
#define SERVICE_UUID      "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define STATE_CHAR_UUID   "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
#define SWITCH_CHAR_UUID  "6e400004-b5a3-f393-e0a9-e50e24dcca9e"

// ================= Global State =================
String activeCard = "Office";
int batteryLevel = 87;

BLECharacteristic *stateChar;   // <-- declared AFTER includes

// ================= Helper: Notify =================
void notifyState() {
  StaticJsonDocument<200> doc;
  doc["activeCard"] = activeCard;
  doc["battery"] = batteryLevel;

  String json;
  serializeJson(doc, json);

  stateChar->setValue(json);
  stateChar->notify();

  Serial.println("📡 Notify: " + json);
}

// ================= READ Callback =================
class StateCallback : public BLECharacteristicCallbacks {
  void onRead(BLECharacteristic *pCharacteristic) override {
    StaticJsonDocument<200> doc;
    doc["activeCard"] = activeCard;
    doc["battery"] = batteryLevel;

    String json;
    serializeJson(doc, json);

    pCharacteristic->setValue(json);
    Serial.println("📤 Read state: " + json);
  }
};

// ================= WRITE Callback =================
class SwitchCallback : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) override {
    String value = pCharacteristic->getValue();
    if (value.length() == 0) return;

    StaticJsonDocument<200> doc;
    DeserializationError err = deserializeJson(doc, value);

    if (!err && doc["card"]) {
      activeCard = doc["card"].as<String>();
      Serial.println("🔁 Switched card to: " + activeCard);

      notifyState();   // <-- notify after change
    } else {
      Serial.println("❌ Invalid JSON");
    }
  }
};

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("🚀 Starting BLE Wallet");

  BLEDevice::init("NFC-Wallet-Dev");

  BLEServer *server = BLEDevice::createServer();
  BLEService *service = server->createService(SERVICE_UUID);

  // READ + NOTIFY characteristic
  stateChar = service->createCharacteristic(
    STATE_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_NOTIFY
  );
  stateChar->addDescriptor(new BLE2902());
  stateChar->setCallbacks(new StateCallback());

  // WRITE characteristic
  BLECharacteristic *switchChar = service->createCharacteristic(
    SWITCH_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  switchChar->setCallbacks(new SwitchCallback());

  service->start();

  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setScanResponse(true);
  advertising->start();

  Serial.println("✅ BLE advertising started");
}

// ================= LOOP =================
void loop() {
  delay(1000);
}

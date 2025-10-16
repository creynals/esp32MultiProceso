#include "BLE_Handler.h"
#include "Config.h"
#include <NimBLEDevice.h>

// UUIDs estilo UART (Nordic-like)
static const char* SERVICE_UUID = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* CHAR_UUID_RX = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"; // iPhone -> ESP32 (Write)
static const char* CHAR_UUID_TX = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"; // ESP32 -> iPhone (Notify)

static NimBLEServer*         pServer      = nullptr;
static NimBLECharacteristic* pRxChar      = nullptr;
static NimBLECharacteristic* pTxChar      = nullptr;
static NimBLEAdvertising*    pAdvertising = nullptr;

static String inbuf;
static bool hasLine = false;
static bool deviceConnected = false;

// --- Callbacks ---

class RxCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* pCharacteristic, NimBLEConnInfo& /*connInfo*/) override {
    std::string value = pCharacteristic->getValue();
    for (char c : value) {
      if (c == '\r') continue;
      if (c == '\n') {
        hasLine = true;
        break;
      } else {
        if (inbuf.length() < 1024) inbuf += c;
      }
    }
  }
};

class ServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer* /*pSrv*/)                                { deviceConnected = true; }
  void onConnect(NimBLEServer* /*pSrv*/, ble_gap_conn_desc* /*desc*/)   { deviceConnected = true; }
  void onConnect(NimBLEServer* /*pSrv*/, NimBLEConnInfo& /*info*/)      { deviceConnected = true; }

  void onDisconnect(NimBLEServer* /*pSrv*/) {
    deviceConnected = false;
    NimBLEDevice::startAdvertising();
  }
  void onDisconnect(NimBLEServer* /*pSrv*/, NimBLEConnInfo& /*info*/, int /*reason*/) {
    deviceConnected = false;
    NimBLEDevice::startAdvertising();
  }
};

namespace BLEH {

  void begin() {
    Serial.begin(115200);
    Serial.println("[BLE] init");

    NimBLEDevice::init(DEVICE_NAME);
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    NimBLEDevice::setMTU(BLE_MTU_SIZE);

    pServer = NimBLEDevice::createServer();
    pServer->setCallbacks(new ServerCallbacks());

    NimBLEService* pService = pServer->createService(SERVICE_UUID);

    pRxChar = pService->createCharacteristic(
      CHAR_UUID_RX,
      NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR
    );
    pRxChar->setCallbacks(new RxCallbacks());

    pTxChar = pService->createCharacteristic(
      CHAR_UUID_TX,
      NIMBLE_PROPERTY::NOTIFY
    );

    pService->start();
    Serial.println("[BLE] service started");

    // --- Advertising data correcto ---
    pAdvertising = NimBLEDevice::getAdvertising();

    NimBLEAdvertisementData adv;
    // Flags: "general discoverable" + "BR/EDR not supported" (BLE-only)
    adv.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
    adv.addServiceUUID(NimBLEUUID(SERVICE_UUID)); // anuncia el servicio
    // Nota: muchos iOS prefieren ver nombre en Scan Response para que quepa todo

    NimBLEAdvertisementData scan;
    scan.setName(DEVICE_NAME); // nombre legible del dispositivo

    pAdvertising->setAdvertisementData(adv);
    pAdvertising->setScanResponseData(scan);

    NimBLEDevice::startAdvertising();  // enciende el advertising
    Serial.println("[BLE] advertising started");
  }

  void loop() {
    // Datos entran por onWrite()
  }

  bool availableLine() { return hasLine; }

  String readLine() {
    String s = inbuf;
    inbuf = "";
    hasLine = false;
    s.trim();
    return s;
  }

  void send(const String& s) {
    if (!pTxChar || !deviceConnected) return;
    const size_t maxChunk = BLE_CHUNK_SIZE;
    size_t sent = 0;
    while (sent < s.length()) {
      size_t n = min(maxChunk, (size_t)(s.length() - sent));
      std::string chunk = std::string(s.c_str() + sent, n);
      pTxChar->setValue(chunk);
      pTxChar->notify();
      sent += n;
      delay(2);
    }
  }

  void sendLine(const String& s) {
    send(s);
    send("\n");
  }

  void sendChunk(const uint8_t* data, size_t len) {
    if (!pTxChar || !deviceConnected) return;
    std::string chunk = std::string((char*)data, len);
    pTxChar->setValue(chunk);
    pTxChar->notify();
    delay(2); // Pequeño delay para evitar saturar el buffer BLE
  }

  bool isConnected() {
    return deviceConnected;
  }

} // namespace BLEH

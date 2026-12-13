// Smart Switchboard: control up to 8 relays from your phone (ESP RainMaker app) and Google Home / Alexa.
// Board: any ESP32 dev board (ESP32-WROOM / DevKit V1). Arduino IDE: esp32 boards by Espressif,
// Tools > Partition Scheme > "RainMaker 4MB" (or any RainMaker scheme).
// By Frugal Bench (YouTube @FrugalBench, Instagram @frugalbench). Free to use and change.
//
// SAFETY: mains voltage can kill. Switch off the MCB before touching any wire, put a fuse on the supply,
// and use relays rated for your load. Lights and fans only: not for geysers, ACs, heaters or motors.

#include "RMaker.h"
#include "WiFi.h"
#include "WiFiProv.h"
#if CONFIG_ESP_PROTOCOMM_SUPPORT_SECURITY_VERSION_2
#include "esp_srp.h"
#endif

// ======== CHANGE THESE ========
// Pairing code the app asks for. Make up your own (8+ letters/numbers) so neighbours can't take over your board.
#define PAIRING_CODE "change-me1"

// Most cheap relay boards switch ON when their input goes LOW. If yours is the other way, set this to HIGH.
const bool RELAY_ON = LOW;

// Your circuits: name shown in the app / Google Home, and the ESP32 pin wired to that relay's IN.
// Safe relay pins: 4, 13, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33.
// Avoid 0, 2, 5, 12, 15 (they affect booting), 14 (pulses at boot), 1 and 3 (USB), 6-11 (flash), 34-39 (input only).
struct Circuit { const char *name; int pin; };
Circuit circuits[] = {
  {"Fan", 33},
  {"Tube Light", 25},
  {"Ceiling Light", 26},
  {"Lamp", 27},
};
// ===============================

const char *DEVICE_NAME = "Switchboard";
const char *SERVICE = "PROV_switchboard";  // Bluetooth name the app finds during setup
const char *PROV_USER = "wifiprov";        // username the app uses with security 2
const int BOOT_BTN = 0;                    // hold 3 s: forget Wi-Fi; hold 10 s: factory reset

void onWrite(Device *device, Param *param, const param_val_t val, void *priv, write_ctx_t *ctx) {
  if (strcmp(param->getParamName(), ESP_RMAKER_DEF_POWER_NAME) != 0) return;
  Circuit *c = (Circuit *)priv;
  digitalWrite(c->pin, val.val.b ? RELAY_ON : !RELAY_ON);
  Serial.printf("%s -> %s\n", c->name, val.val.b ? "on" : "off");
  param->updateAndReport(val);
}

void onProv(arduino_event_t *e) {
  if (e->event_id == ARDUINO_EVENT_PROV_START) {
    Serial.println("Setup mode: in the ESP RainMaker app tap Add device and scan the QR code from this link:");
    Serial.printf("https://rainmaker.espressif.com/qrcode.html?data={\"ver\":\"v1\",\"name\":\"%s\",\"username\":\"%s\",\"pop\":\"%s\",\"transport\":\"ble\"}\n",
                  SERVICE, PROV_USER, PAIRING_CODE);
  } else if (e->event_id == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    Serial.println("Connected to Wi-Fi.");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BTN, INPUT);
  for (auto &c : circuits) {  // relay off before the pin becomes an output, so nothing clicks at power-on
    digitalWrite(c.pin, !RELAY_ON);
    pinMode(c.pin, OUTPUT);
  }

  Node node = RMaker.initNode(DEVICE_NAME);
  for (auto &c : circuits) {
    Switch *sw = new Switch(c.name, &c);
    sw->addCb(onWrite);
    node.addDevice(*sw);
  }
  RMaker.enableTZService();
  RMaker.enableSchedule();
  RMaker.enableScenes();
  RMaker.enableSystemService(SYSTEM_SERV_FLAGS_ALL, 2, 2, 2);
  RMaker.start();
  WiFi.onEvent(onProv);

#if CONFIG_ESP_PROTOCOMM_SUPPORT_SECURITY_VERSION_2
  // Newer ESP32 cores only have security 2, which needs a salt + verifier made from the pairing code.
  // Passing the plain code here is why the app says "device disconnected".
  static network_prov_security2_params_t sec2;
  char *salt = nullptr, *ver = nullptr; int ver_len = 0;
  if (esp_srp_gen_salt_verifier(PROV_USER, strlen(PROV_USER), PAIRING_CODE, strlen(PAIRING_CODE), &salt, 16, &ver, &ver_len) != ESP_OK) {
    Serial.println("Could not make the pairing keys; restarting"); delay(1000); ESP.restart();
  }
  sec2 = {salt, 16, ver, (uint16_t)ver_len};
  WiFiProv.beginProvision(NETWORK_PROV_SCHEME_BLE, NETWORK_PROV_SCHEME_HANDLER_FREE_BTDM, NETWORK_PROV_SECURITY_2, (const char *)&sec2, SERVICE);
#else
  WiFiProv.beginProvision(NETWORK_PROV_SCHEME_BLE, NETWORK_PROV_SCHEME_HANDLER_FREE_BTDM, NETWORK_PROV_SECURITY, PAIRING_CODE, SERVICE);
#endif
}

void loop() {
  if (digitalRead(BOOT_BTN) == LOW) {
    delay(100);
    unsigned long t0 = millis();
    while (digitalRead(BOOT_BTN) == LOW) delay(50);
    unsigned long held = millis() - t0;
    if (held > 10000) { Serial.println("Factory reset"); RMakerFactoryReset(2); }
    else if (held > 3000) { Serial.println("Forget Wi-Fi"); RMakerWiFiReset(2); }
  }
  delay(100);
}

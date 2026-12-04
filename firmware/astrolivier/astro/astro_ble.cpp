// -------------------------------------------------------
// AstrOlivier : pilotage Bluetooth Low Energy, service "UART" Nordic (NUS)
// Compatible avec l'appli Android "Serial Bluetooth Terminal" (Kai Morich, onglet Bluetooth LE)
// et avec une page Web Bluetooth (Chrome Android).
// Nom de l'appareil : AstrOlivier-Focuser
//
// Commandes (une par ligne, ou separees par ';', majuscules ou minuscules) :
//   +100 / -100     impulsions : sortir / rentrer de 100 pas
//   G12500          aller a la position 12500
//   D+2000 / D-2000 tourner 2000 ms vers l'exterieur / l'interieur
//   STOP (ou X)     arret
//   V400            vitesse 400 pas/s (20..4000)
//   B1 / B0         moteur bloque au repos oui / non
//   P0              definir la position actuelle (sans bouger)
//   ?               etat        AIDE  liste des commandes
// Etat envoye automatiquement :  Pos 1234 | Cible 1500 | Mvt 1 | V 400 | Bloq 0 | T 18.4 | Max 20000
// -------------------------------------------------------
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <esp_bt.h>
#include <esp_bt_main.h>
#include <esp_gap_ble_api.h>
#include "config.h"
#include "astro_core.h"

extern char Controller_IP[];

#define NUS_SERVICE "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RX      "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_TX      "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

static BLEServer* srv = nullptr;
static BLECharacteristic* tx = nullptr;
static volatile bool connected = false;
static bool was_connected = false;
static portMUX_TYPE rxMux = portMUX_INITIALIZER_UNLOCKED;
static char rxbuf[256];
static volatile int rxlen = 0;
static bool ble_started = false;

// diagnostic (commande I) : etat du Bluetooth
static volatile int adv_status = -1;      // resultat du demarrage de l'annonce (0 = OK)
static volatile int adv_count = 0;
static void gap_cb(esp_gap_ble_cb_event_t ev, esp_ble_gap_cb_param_t* p) {
  if (ev == ESP_GAP_BLE_ADV_START_COMPLETE_EVT) { adv_status = p->adv_start_cmpl.status; adv_count++; }
}
const char* astro_ble_info(void) {
  static char b[160];
  snprintf(b, sizeof(b), "BLE ctrl %d (2=OK) | pile %d (2=OK) | annonce %s (%d, %d fois) | %s | %s\n",
           (int)esp_bt_controller_get_status(), (int)esp_bluedroid_get_status(),
           adv_status == 0 ? "OK" : (adv_status < 0 ? "jamais lancee" : "ERREUR"), adv_status, adv_count,
           ble_started ? BLEDevice::getAddress().toString().c_str() : "-",
           connected ? "connecte" : "en attente");
  return b;
}

class SrvCb : public BLEServerCallbacks {
  void onConnect(BLEServer* s) override { connected = true; }
  void onDisconnect(BLEServer* s) override { connected = false; }
};

class RxCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {
    String v = c->getValue();
    portENTER_CRITICAL(&rxMux);
    for (size_t i = 0; i < v.length() && rxlen < (int)sizeof(rxbuf) - 1; i++) rxbuf[rxlen++] = v[i];
    portEXIT_CRITICAL(&rxMux);
  }
};

// envoi par morceaux de 20 octets (MTU BLE par defaut)
static void send(const char* s) {
  if (!connected || !tx) return;
  size_t n = strlen(s);
  for (size_t i = 0; i < n; i += 20) {
    size_t k = (n - i < 20) ? n - i : 20;
    tx->setValue((uint8_t*)(s + i), k);
    tx->notify();
    delay(4);
  }
}

void astro_ble_start(void) {
  BLEDevice::init("AstrOlivier-Focuser");
  BLEDevice::setCustomGapHandler(gap_cb);
  srv = BLEDevice::createServer();
  srv->setCallbacks(new SrvCb());
  BLEService* s = srv->createService(NUS_SERVICE);
  tx = s->createCharacteristic(NUS_TX, BLECharacteristic::PROPERTY_NOTIFY);
  tx->addDescriptor(new BLE2902());
  BLECharacteristic* rx = s->createCharacteristic(NUS_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rx->setCallbacks(new RxCb());
  s->start();
  // annonce : le nom seul (3 + 21 octets <= 31), l'UUID 128 bits du service dans la reponse au scan
  BLEAdvertising* adv = BLEDevice::getAdvertising();
  BLEAdvertisementData ad;
  ad.setFlags(0x06);                      // LE general discoverable, pas de BT classique
  ad.setName("AstrOlivier-Focuser");
  adv->setAdvertisementData(ad);
  BLEAdvertisementData sr;
  sr.setCompleteServices(BLEUUID(NUS_SERVICE));
  adv->setScanResponseData(sr);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
  ble_started = BLEDevice::getInitialized();
  strcpy(Controller_IP, "BT attente");
}

void astro_ble_loop(void) {
  static uint32_t last = 0;
  static long lastpos = -1;
  static bool lastmov = false;

  if (connected != was_connected) {
    was_connected = connected;
    strcpy(Controller_IP, connected ? "BT connecte" : "BT attente");
    if (connected) {
      delay(300);
      send("AstrOlivier Focuser - AIDE pour les commandes\n");
      astro_text_state(send);
    } else {
      delay(300);
      BLEDevice::startAdvertising();          // accepter une nouvelle connexion
    }
  }

  // commandes recues
  char line[64];
  int n = 0;
  bool got = false;
  portENTER_CRITICAL(&rxMux);
  for (int i = 0; i < rxlen; i++) {
    char ch = rxbuf[i];
    if (ch == '\n' || ch == '\r' || ch == ';') {
      // commande complete : on la retire du tampon
      line[n] = 0;
      memmove(rxbuf, rxbuf + i + 1, rxlen - i - 1);
      rxlen -= i + 1;
      got = true;
      break;
    }
    if (n < (int)sizeof(line) - 1) line[n++] = ch;
  }
  // texte sans fin de ligne (envoi brut d'un bouton) : traite apres 150 ms de silence
  static uint32_t lastrx = 0;
  static int lastlen = 0;
  if (!got && rxlen > 0) {
    if (rxlen != lastlen) { lastlen = rxlen; lastrx = millis(); }
    else if (millis() - lastrx > 150) {
      n = (rxlen < (int)sizeof(line) - 1) ? rxlen : (int)sizeof(line) - 1;
      memcpy(line, rxbuf, n);
      line[n] = 0;
      rxlen = 0;
      got = true;
    }
  }
  if (got) lastlen = 0;
  portEXIT_CRITICAL(&rxMux);
  if (got) astro_text_cmd(line, send);

  // etat : toutes les 0,3 s en mouvement, toutes les 5 s au repos
  if (connected) {
    bool mov = astro_moving();
    long pos = astro_position();
    uint32_t period = mov ? 300 : 5000;
    if ((mov != lastmov) || (mov && pos != lastpos && millis() - last > period) || millis() - last > 5000) {
      last = millis();
      lastpos = pos;
      lastmov = mov;
      astro_text_state(send);
    }
  }
}

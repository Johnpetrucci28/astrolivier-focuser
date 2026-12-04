// -------------------------------------------------------
// AstrOlivier : commandes par le port USB (115200 bauds)
//  - protocole myFocuserPro2 ":00#", ":05xxxx#"... (pilotes ASCOM / NINA) : traite par le
//    meme code que le serveur TCP/IP (tcpip_server.cpp, client n° 99 = USB)
//  - lignes texte terminees par un retour chariot : memes commandes que le Bluetooth
//    (+100, G12500, D+2000, STOP, V400, B1, P0, ?), pratique pour un terminal serie
// -------------------------------------------------------
#include <Arduino.h>
#include "config.h"
#include "tcpip_server.h"

extern TCPIP_SERVER* tcpipsrvr;
void astro_text_cmd(char* line, void (*o)(const char*));

static void serial_out(const char* s) { Serial.print(s); }

void astro_serial_loop(void) {
  static char buf[64];
  static int n = 0;
  static bool proto = false;          // trame ":...#" en cours
  while (Serial.available()) {
    char c = Serial.read();
    if (n == 0 && c == ':') proto = true;
    if (proto) {
      if (c == '#') {
        buf[n] = 0;
        if (tcpipsrvr) tcpipsrvr->process_serial(String(buf));
        n = 0;
        proto = false;
      } else if (n < (int)sizeof(buf) - 1) {
        buf[n++] = c;
      } else {
        n = 0;
        proto = false;
      }
      continue;
    }
    if (c == '\n' || c == '\r') {
      if (n > 0) {
        buf[n] = 0;
        astro_text_cmd(buf, serial_out);
      }
      n = 0;
    } else if (n < (int)sizeof(buf) - 1) {
      buf[n++] = c;
    }
  }
}

// -------------------------------------------------------
// AstrOlivier : protocole texte commun (Bluetooth et USB)
//   +N / -N pas | GN aller a N | D+ms / D-ms duree | STOP ou X | VN vitesse pas/s
//   B1 / B0 bloque au repos | PN definir la position | ? etat | J diagnostic joystick | AIDE
// -------------------------------------------------------
#include <Arduino.h>
#include "astro_core.h"

static void nul_out(const char*) {}

// fourni par astro_ble.cpp en version Bluetooth
__attribute__((weak)) const char* astro_ble_info(void) { return "Pas de Bluetooth dans cette version\n"; }
static void (*out)(const char*) = nul_out;   // sortie courante (BLE ou USB)

static void send_state(void) {
  char buf[128], tc[12];
  float t;
  if (astro_temp(&t)) dtostrf(t, 1, 1, tc); else strcpy(tc, "--");
  snprintf(buf, sizeof(buf), "Pos %ld | Cible %ld | Mvt %d | V %lu | Bloq %d | T %s | Max %ld\n",
           astro_position(), astro_target(), astro_moving() ? 1 : 0, astro_sps(),
           astro_holding() ? 1 : 0, tc, astro_maxstep());
  out(buf);
}

static void reply(const char* err) {
  if (err) {
    char b[80];
    snprintf(b, sizeof(b), "ERR %s\n", err);
    out(b);
  }
  send_state();
}

static void exec(char* c) {
  while (*c == ' ') c++;
  if (!*c) return;
  for (char* p = c; *p; p++) *p = toupper(*p);
  long v = atol(c + 1);
  switch (c[0]) {
    case '+': reply(astro_move_rel(atol(c + 1))); break;
    case '-': reply(astro_move_rel(-atol(c + 1))); break;
    case 'G': reply(astro_goto(v)); break;
    case 'D': reply(astro_jog(c[1] == '-' ? -1 : 1, atol(c + 2))); break;
    case 'X': reply(astro_halt()); break;
    case 'S': (strncmp(c, "STOP", 4) == 0) ? reply(astro_halt()) : send_state(); break;
    case 'V': reply(astro_speed(v)); break;
    case 'B': reply(astro_hold(v != 0)); break;
    case 'P': reply(astro_sync(v)); break;
    case '?': send_state(); break;
    case 'J': {   // diagnostic joystick
#if !ASTRO_JOYSTICK
      out("Joystick desactive dans ce firmware\n");
      break;
#endif
      int jv, jz, jc;
      char b[96];
      astro_joyinfo(&jv, &jz, &jc);
      snprintf(b, sizeof(b), "Joystick X %d | centre %d | clics %d | vitesse %s %d tr/min\n",
               jv, jz, jc, astro_joyspeed_name(), astro_joyspeed_rpm());
      out(b);
      break;
    }
    case 'I': out(astro_ble_info()); break;
    case 'A':
      out("+N/-N pas | GN aller a N | D+ms/D-ms duree\n");
      out("STOP | VN vitesse pas/s | B1/B0 bloque | PN def. position | ?\n");
      break;
    default: out("ERR commande inconnue (AIDE)\n"); break;
  }
}

// protocole texte utilisable aussi sur l'USB
void astro_text_cmd(char* line, void (*o)(const char*)) {
  out = o;
  exec(line);
  out = nul_out;
}

void astro_text_state(void (*o)(const char*)) {
  out = o;
  send_state();
  out = nul_out;
}


// -------------------------------------------------------
// AstrOlivier : commandes du focuser communes (page Wi-Fi, Bluetooth)
// Chaque fonction renvoie nullptr si OK, sinon un message d'erreur.
// -------------------------------------------------------
#include <Arduino.h>
#include "config.h"
#include "controller_data.h"
#include "driver_board.h"
#include "astro_core.h"

extern CONTROLLER_DATA* ControllerData;
extern DRIVER_BOARD* driverboard;
extern long ftargetPosition;
extern volatile bool isMoving;
extern volatile bool halt_alert;
extern portMUX_TYPE isMovingMux;
extern portMUX_TYPE halt_alertMux;
extern float temp;
extern bool tempprobe_status;

static bool jog_active = false;
static int jog_dir = 0;
static uint32_t jog_until = 0;

const char* ASTRO_BUSY = "En mouvement : STOP d'abord";

bool astro_moving(void) {
  bool m;
  portENTER_CRITICAL(&isMovingMux);
  m = isMoving;
  portEXIT_CRITICAL(&isMovingMux);
  return m;
}

static void start_move(long target) {
  long mx = ControllerData->get_maxstep();
  if (target < 0) target = 0;
  if (target > mx) target = mx;
  ftargetPosition = target;
  portENTER_CRITICAL(&isMovingMux);
  isMoving = true;
  portEXIT_CRITICAL(&isMovingMux);
}

const char* astro_halt(void) {
  jog_active = false;
  if (astro_moving()) {
    portENTER_CRITICAL(&halt_alertMux);
    halt_alert = true;
    portEXIT_CRITICAL(&halt_alertMux);
  }
  return nullptr;
}

const char* astro_move_rel(long n) {
  if (astro_moving()) return ASTRO_BUSY;
  if (n == 0) return "Nombre de pas nul";
  start_move(driverboard->getposition() + n);
  return nullptr;
}

const char* astro_goto(long p) {
  if (astro_moving()) return ASTRO_BUSY;
  bool out = (p < 0 || p > ControllerData->get_maxstep());
  start_move(p);
  return out ? "Hors course : valeur bornee" : nullptr;
}

const char* astro_jog(int d, long ms) {
  d = (d >= 0) ? 1 : -1;
  if (ms < 50) ms = 50;
  if (ms > 120000) ms = 120000;
  if (astro_moving()) {
    if (jog_active && jog_dir == d) {          // maintien : on prolonge
      jog_until = millis() + ms;
      return nullptr;
    }
    if (jog_active) return astro_halt();       // sens inverse = arret
    return ASTRO_BUSY;
  }
  jog_dir = d;
  jog_active = true;
  jog_until = millis() + ms;
  start_move(d > 0 ? ControllerData->get_maxstep() : 0);
  return nullptr;
}

const char* astro_sync(long p) {
  if (astro_moving()) return ASTRO_BUSY;
  if (p < 0) p = 0;
  if (p > ControllerData->get_maxstep()) p = ControllerData->get_maxstep();
  ftargetPosition = p;
  driverboard->setposition(p);
  ControllerData->set_fposition(p);
  return nullptr;
}

const char* astro_speed(long sps) {
  if (astro_moving()) return ASTRO_BUSY;
  if (sps < 20) sps = 20;
  if (sps > 4000) sps = 4000;
  // A4988 : delai entre deux pas = msdelay (us). Le reglage lent/moyen/rapide
  // d'origine n'agit que sur les TMC2209.
  ControllerData->set_brdmsdelay(1000000UL / sps);
  return nullptr;
}

const char* astro_hold(bool on) {
  if (on) {
    ControllerData->set_coilpower_enable(STATE_ENABLED);
    driverboard->enablemotor();
  } else {
    ControllerData->set_coilpower_enable(STATE_DISABLED);
    if (!astro_moving()) driverboard->releasemotor();
  }
  return nullptr;
}

long astro_position(void) { return driverboard->getposition(); }
long astro_target(void) { return ftargetPosition; }
long astro_maxstep(void) { return ControllerData->get_maxstep(); }
int astro_stepmode(void) { return ControllerData->get_brdstepmode(); }
unsigned long astro_sps(void) {
  unsigned long d = ControllerData->get_brdmsdelay();
  return 1000000UL / (d ? d : 1);
}
bool astro_holding(void) { return ControllerData->get_coilpower_enable() == STATE_ENABLED; }
bool astro_temp(float* t) {
  if (!tempprobe_status) return false;
  *t = temp;
  return true;
}
int astro_jogdir(void) { return jog_active ? jog_dir : 0; }
bool astro_ctl_websrvr_enabled(void) { return ControllerData->get_websrvr_enable() == STATE_ENABLED; }

// -------------------------------------------------------
// vitesse imposee pour le mouvement en cours (joystick) : lue par driver_board au debut
// de chaque mouvement a la place de msdelay. 0 = vitesse normale.
// -------------------------------------------------------
volatile unsigned long astro_override_us = 0;
static bool joy_move = false;             // le mouvement en cours vient du joystick

// -------------------------------------------------------
// JOYSTICK CONTINU : tant qu'il est pousse le moteur tourne ; clic = vitesse suivante
//   lent 3 tr/min, moyen 20 tr/min, rapide 200 tr/min (moteur 200 pas/tour x micro-pas)
// -------------------------------------------------------
static const int JOY_RPM[3] = { 3, 20, 200 };
static const char* JOY_NAME[3] = { "LENT", "MOYEN", "RAPIDE" };
static int joy_speed = 1;
static const int JOY_THRESHOLD = 300;

static unsigned long joy_us(void) {
  long sps = (long)JOY_RPM[joy_speed] * STEPSPERREVOLUTION * ControllerData->get_brdstepmode() / 60;
  if (sps < 1) sps = 1;
  return 1000000UL / sps;
}

const char* astro_joyspeed_name(void) { return JOY_NAME[joy_speed]; }
int astro_joyspeed_rpm(void) { return JOY_RPM[joy_speed]; }

static int joy_last = -1, joy_zero = -1, joy_clicks = 0;
void astro_joyinfo(int* val, int* zero, int* clicks) { *val = joy_last; *zero = joy_zero; *clicks = joy_clicks; }

void astro_joystick(int joyval, int zero, bool clicked) {
  static uint32_t lastclick = 0;
  joy_last = joyval;
  joy_zero = zero;
  if (clicked) joy_clicks++;
  if (clicked && (millis() - lastclick) > 300) {   // anti-rebond
    lastclick = millis();
    joy_speed = (joy_speed + 1) % 3;
    if (joy_move && astro_moving()) astro_halt();   // repart a la nouvelle vitesse
  }
  int raw = 0;
  if (joyval < zero - JOY_THRESHOLD) raw = -1;     // rentrer
  else if (joyval > zero + JOY_THRESHOLD) raw = 1; // sortir
  // filtre : une direction n'est prise en compte qu'apres 4 lectures identiques
  // (un faux contact ou un parasite du moteur ne lance plus de mouvement)
  static int lastraw = 0, cnt = 0, d = 0;
  if (raw == lastraw) { if (cnt < 100) cnt++; } else { lastraw = raw; cnt = 1; }
  if (cnt >= (raw ? 4 : 2)) d = raw;
  if (d == 0) {
    if (joy_move && astro_moving()) astro_halt();   // relache : arret immediat
    return;
  }
  if (astro_moving() && !joy_move) return;          // mouvement en cours venant d'ailleurs
  if (!astro_moving()) {
    astro_override_us = joy_us();
    joy_move = true;
  }
  astro_jog(d, 250);                                // prolonge tant que le joystick est pousse
}

void astro_core_loop(void) {
  if (jog_active) {
    if (!astro_moving()) {
      jog_active = false;                       // butee atteinte ou arret
    } else if ((int32_t)(millis() - jog_until) >= 0) {
      astro_halt();
    }
  }
  if (joy_move && !astro_moving() && !jog_active) {
    joy_move = false;
    astro_override_us = 0;
  }
}

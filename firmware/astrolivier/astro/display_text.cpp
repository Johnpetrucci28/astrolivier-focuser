// -------------------------------------------------------
// myFP2E32Dev TEXT_DISPLAY - ecran AstrOlivier
// OLED 0.96" SSD1306 128x64
// Base : display_text.cpp de myFP2E32Dev (c) Robert Brown 2014-2026, Holger M 2021.
// Remplace par AstrOlivier (usage personnel) : un seul ecran lisible au lieu de 8 pages
// de reglages. Meme interface (display_text.h inchange).
//
//  ligne 0  : AstrOlivier                 > SORTIE
//  ligne 1  : barre de progression du mouvement (trait fin au repos)
//  ligne 2-5: POSITION en gros chiffres (15x31)
//  ligne 6  : Cible 12345 (mouvement) | Max 12000 (repos)        1/4
//  ligne 7  : 21.4 C                               192.168.4.1
// -------------------------------------------------------
#include <Arduino.h>
#include <Wire.h>
#include "config.h"

#if defined(DISPLAYTYPE)
#if (DISPLAYTYPE == TEXT_OLED12864)

#include "controller_data.h"
extern CONTROLLER_DATA* ControllerData;

#include "driver_board.h"
extern DRIVER_BOARD* driverboard;

#if (DRIVERTYPE == _SSD1306_)
#include <mySSD1306Ascii.h>
#include <mySSD1306AsciiWire.h>
#include <fonts/fixednums_15x31.h>
#endif

#include "display_text.h"
#include "astro_core.h"

// -------------------------------------------------------
// outils de dessin
// -------------------------------------------------------
static const uint8_t ICO_OUT[]  = { 0x7F, 0x3E, 0x1C, 0x08 };          // fleche droite
static const uint8_t ICO_IN[]   = { 0x08, 0x1C, 0x3E, 0x7F };          // fleche gauche
static const uint8_t ICO_IDLE[] = { 0x00, 0x3C, 0x3C, 0x3C, 0x3C };    // carre
static const uint8_t ICO_DEG[]  = { 0x06, 0x09, 0x09, 0x06 };          // degre

static long s_startpos = 0;      // position au debut du mouvement (barre)
static long s_lasttarget = -1;
static bool s_cleared = false;

static void raw(SSD1306AsciiWire* d, uint8_t col, uint8_t row, const uint8_t* b, uint8_t n) {
  d->setCursor(col, row);
  for (uint8_t i = 0; i < n; i++) d->ssd1306WriteRam(b[i]);
}

// texte 5x7 aligne a droite (6 px par caractere)
static void text_right(SSD1306AsciiWire* d, uint8_t row, const char* s, uint8_t right = 128) {
  uint8_t w = strlen(s) * 6;
  uint8_t x = (w < right) ? right - w : 0;
  d->setCursor(x, row);
  d->print(s);
}

static bool moving_now() {
  bool m;
  portENTER_CRITICAL(&isMovingMux);
  m = isMoving;
  portEXIT_CRITICAL(&isMovingMux);
  return m;
}

// ligne 0 : marque + etat
static void draw_header(SSD1306AsciiWire* d, long fposition) {
  d->setFont(Adafruit5x7);
  d->setCursor(0, 0);
  d->print("AstrOlivier");
  d->clear(66, 127, 0, 0);
  if (moving_now()) {
    bool out = (ftargetPosition > fposition);
    const char* t = out ? "SORTIE" : "RENTREE";
    uint8_t w = strlen(t) * 6;
    raw(d, 128 - w - 7, 0, out ? ICO_OUT : ICO_IN, 4);
    text_right(d, 0, t);
  } else {
    raw(d, 128 - 4 * 6 - 8, 0, ICO_IDLE, 5);
    text_right(d, 0, "PRET");
  }
}

// ligne 1 : barre de progression
static void draw_bar(SSD1306AsciiWire* d, long fposition) {
  d->setCursor(0, 1);
  if (!moving_now() || ftargetPosition == s_startpos) {
    for (uint8_t x = 0; x < 128; x++) d->ssd1306WriteRam((x & 1) ? 0x00 : 0x08);   // pointilles
    return;
  }
  long total = labs(ftargetPosition - s_startpos);
  long done = labs(fposition - s_startpos);
  if (done > total) done = total;
  uint8_t fill = (uint8_t)((done * 128L) / total);
  for (uint8_t x = 0; x < 128; x++) {
    uint8_t b;
    if (x < fill) b = 0x3C;                       // barre pleine 4 px
    else if (x == 0 || x == 127) b = 0x3C;        // butees
    else b = 0x24;                                // cadre vide
    d->ssd1306WriteRam(b);
  }
}

// lignes 2-5 : position en gros chiffres, centree
static void draw_position(SSD1306AsciiWire* d, long fposition) {
  char buf[12];
  ltoa(fposition, buf, 10);
  uint8_t n = strlen(buf);
  uint8_t w = n * 16 - 1;
  uint8_t x = (w < 128) ? (128 - w) / 2 : 0;
  d->setFont(fixednums_15x31);
  if (x > 0) d->clear(0, x - 1, 2, 5);
  d->setCursor(x, 2);
  d->print(buf);
  if (x + w < 127) d->clear(x + w, 127, 2, 5);
  d->setFont(Adafruit5x7);
}

// ligne 6 : cible ou course maxi + micro-pas
static void draw_info(SSD1306AsciiWire* d) {
  char buf[24];
  d->setFont(Adafruit5x7);
  d->setCursor(0, 6);
  if (moving_now()) {
    snprintf(buf, sizeof(buf), "Cible %ld", ftargetPosition);
  } else {
    snprintf(buf, sizeof(buf), "Max %ld", ControllerData->get_maxstep());
  }
  d->print(buf);
  d->clearToEOL();
  if (moving_now()) {
    snprintf(buf, sizeof(buf), "1/%d", ControllerData->get_brdstepmode());
  } else if (!ASTRO_JOYSTICK) {   // joystick desactive : micro-pas seul
    snprintf(buf, sizeof(buf), "1/%d", ControllerData->get_brdstepmode());
  } else {   // au repos : vitesse du joystick (clic pour changer)
    snprintf(buf, sizeof(buf), "%s 1/%d", astro_joyspeed_name(), ControllerData->get_brdstepmode());
  }
  text_right(d, 6, buf);
}

// ligne 7 : temperature + adresse IP
static void draw_footer(SSD1306AsciiWire* d) {
  char buf[16];
  d->setFont(Adafruit5x7);
  d->setCursor(0, 7);
  if (tempprobe_status == STATUS_RUNNING) {
    float t = temp;
    bool c = (ControllerData->get_tempmode() == CELSIUS);
    if (!c) t = t * 9.0 / 5.0 + 32.0;
    dtostrf(t, 4, 1, buf);
    d->print(buf);
    raw(d, d->col() + 1, 7, ICO_DEG, 4);
    d->setCursor(d->col() + 1, 7);
    d->print(c ? "C" : "F");
  } else {
    d->print("T --.-");
  }
  d->clearToEOL();
  text_right(d, 7, Controller_IP);
}

static void track_move(long fposition) {
  if (ftargetPosition != s_lasttarget) {
    s_lasttarget = ftargetPosition;
    s_startpos = fposition;
  }
}

// -------------------------------------------------------
// CLASSE
// -------------------------------------------------------
TEXT_DISPLAY::TEXT_DISPLAY(uint8_t addr, int sdapin, int sclpin)
  : _addr(addr), _sda(sdapin), _scl(sclpin) {
  _found = NOT_FOUND;
}

bool TEXT_DISPLAY::start() {
  if (display_status == STATUS_RUNNING) {
    return true;
  }
  if (ControllerData->get_display_enable() == STATE_DISABLED) {
    return false;
  }
  _found = NOT_FOUND;
  Wire.beginTransmission(_addr);
  if (Wire.endTransmission() != 0) {
    return false;
  }
  _display = new SSD1306AsciiWire();
  _display->begin(&Adafruit128x64, _addr);
  _found = FOUND;
  _display->setFont(Adafruit5x7);
  _display->clear();
  _display->Display_Normal();
  _display->Display_On();
  _display->Display_Rotate(0);
  _display->setContrast(ControllerData->get_display_brightness());
  _display_screen_status = DisplayOn;
  // ecran d'accueil pendant le demarrage
  _display->setCursor(31, 0);
  _display->print("AstrOlivier");
  _display->setCursor(31, 1);
  _display->print("  FOCUSER");
  _display->setCursor(0, 2);
  s_cleared = false;
  return true;
}

void TEXT_DISPLAY::stop(void) {
  display_status = STATUS_STOPPED;
  _found = NOT_FOUND;
  delete _display;
}

void TEXT_DISPLAY::clear(void) {
  if (display_status == STATUS_RUNNING) {
    _display->clear();
    s_cleared = false;
  }
}

void TEXT_DISPLAY::off(void) {
  if (display_status == STATUS_RUNNING) {
    _display->clear();
    _display->Display_Off();
    _display_screen_status = DisplayOff;
    s_cleared = false;
  }
}

void TEXT_DISPLAY::on(void) {
  if (display_status == STATUS_RUNNING) {
    _display->Display_On();
    _display_screen_status = DisplayOn;
  }
}

void TEXT_DISPLAY::display_setbrightness(uint8_t level) {
  if (display_status == STATUS_RUNNING) {
    _display->setContrast(level);
  }
}

// ecran complet (au repos, toutes les "page time" secondes)
void TEXT_DISPLAY::update(long fposition) {
  draw_main_update(fposition);
}

// pendant un mouvement : seulement ce qui change
void TEXT_DISPLAY::update_position(long fposition) {
  if (!s_cleared) {
    draw_main_update(fposition);
    return;
  }
  track_move(fposition);
  draw_header(_display, fposition);
  draw_bar(_display, fposition);
  draw_position(_display, fposition);
  draw_info(_display);
}

void TEXT_DISPLAY::draw_main_update(long fposition) {
  if (!s_cleared) {
    _display->setScroll(false);
    _display->clear();
    s_cleared = true;
  }
  track_move(fposition);
  draw_header(_display, fposition);
  draw_bar(_display, fposition);
  draw_position(_display, fposition);
  draw_info(_display);
  draw_footer(_display);
}

void TEXT_DISPLAY::bright(void) {
  if (display_status == STATUS_RUNNING) _display->Display_Bright();
}

void TEXT_DISPLAY::dim(void) {
  if (display_status == STATUS_RUNNING) _display->Display_Dim();
}

void TEXT_DISPLAY::normal(void) {
  if (display_status == STATUS_RUNNING) _display->Display_Normal();
}

// messages de demarrage (sous l'ecran d'accueil)
void TEXT_DISPLAY::showmsg(const char* txtmsg) {
  if (s_cleared) return;          // une fois l'ecran principal affiche, plus de messages
  if (_display->row() > 7) {
    _display->clear(0, 127, 2, 7);
    _display->setCursor(0, 2);
  }
  _display->setFont(Adafruit5x7);
  _display->println(txtmsg);
}

void TEXT_DISPLAY::scroll(bool state) {
  _display->setScroll(state);
}

#endif  // #if (DISPLAYTYPE == TEXT_OLED12864)
#endif  // #if defined(DISPLAYTYPE)

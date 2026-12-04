// -------------------------------------------------------
// myFP2E32Dev DISPLAY CLASS (GRAPHICS) DEFINITIONS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2021. All Rights Reserved.
// display_graphics.h
// -------------------------------------------------------

#if !defined(_display_graphic_h_)
#define _display_graphic_h_

// requires esp8266-oled-ssd1306 library
// https://github.com/ThingPulse/esp8266-oled-ssd1306


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>
#include "config.h"

#if defined(DISPLAYTYPE)
#if (DISPLAYTYPE == GRAPHIC_OLED12864)

// assume SSH1106 display
#if (DRIVERTYPE == _SSH1106_)
// for OLED 128x64 1.3" display with SSH1106 driver
#include <SH1106Wire.h>
#endif


// -------------------------------------------------------
// DEFINITIONS
// -------------------------------------------------------
#define SCREEN_WIDTH 128  // OLED display width, in pixels
#define SCREEN_HEIGHT 64  // OLED display height, in pixels
// OLED_ADDR found in defines.h
#define HEARTBEAT1 0x7C  //  |
#define HEARTBEAT2 0x2F  //  /
#define HEARTBEAT3 0x97  //  - but wider
#define HEARTBEAT4 0x5C  //  \

// Note: TEXT/GRAPHICS use the exact same class definition, 
// but private members can be different.


// -------------------------------------------------------
// CLASS
// -------------------------------------------------------
class GRAPHIC_DISPLAY {
public:
  GRAPHIC_DISPLAY(uint8_t addr, int sdapin, int sclpin);

  bool start(void);
  void stop(void);
  void update(long);
  void update_position(long);

  void clear(void);
  void on(void);
  void off(void);

  void showmsg(const char *);

private:
  void draw_main_update(long);
  void page1(long);
  void page2(void);

  uint8_t _addr;  // I2C address of display
  bool _found;    // true if display is found, else false
  int  _sda;
  int  _scl;

  byte _count_hb = 0;  // heart beat counter
  const char _heartbeat[4] = { HEARTBEAT1, HEARTBEAT2, HEARTBEAT3, HEARTBEAT4 };

#if (DRIVERTYPE == _SSH1106_)
// for OLED 128x64 1.3" display with SSH1106 driver
  SH1106Wire *_display;
#endif
};

#endif
#endif
#endif  // #if !defined(_display_graphic_h_)

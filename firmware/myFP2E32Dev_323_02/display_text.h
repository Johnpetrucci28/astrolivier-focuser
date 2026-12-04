// -------------------------------------------------------
// myFP2E32Dev DISPLAY CLASS (TEXT) DEFINITIONS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2021. All Rights Reserved.
// display_text.h
// -------------------------------------------------------

#if !defined(_text_display_h_)
#define _text_display_h_

// requires myoled library


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>
#include "config.h"

#if defined(DISPLAYTYPE)
#if (DISPLAYTYPE == TEXT_OLED12864)

// for OLED TEXT 128x64 0.96" display with SSD1306 driver
#if (DRIVERTYPE == _SSD1306_)
#include <mySSD1306Ascii.h>
#include <mySSD1306AsciiWire.h> 
#endif

// Note: TEXT/GRAPHICS use the exact same class definition, but
// private members can be different.


// -------------------------------------------------------
// CLASS
// -------------------------------------------------------
class TEXT_DISPLAY {
public:
  TEXT_DISPLAY(uint8_t addr, int sdapin, int sclpin);

  bool start(void);
  void stop(void);
  void update(long);
  void update_position(long);
  
  void clear(void);
  void on(void);
  void off(void);

  void showmsg(const char *);
  void scroll(bool);
  void display_setbrightness(uint8_t);

private:
  void draw_main_update(long);
  void printpagenumber(byte);
  void page1(long);
  void page2(void);
  void page3(void);
  void page4(void);
  void page5(void);
  void page6(void);
  void page7(void);
  void page8(void);
  void bright(void);
  void dim(void);
  void normal(void);

  uint8_t _addr;  // I2C address of display
  bool _found;    // true if display is found, else false
  int  _sda;
  int  _scl;

  String _images;
// for OLED TEXT 128x64 0.96" display with SSD1306 driver
#if (DRIVERTYPE == _SSD1306_)
  SSD1306AsciiWire *_display;
#endif
};


#endif  // #if (DISPLAYTYPE == TEXT_OLED12864)
#endif  // #if defined(DISPLAYTYPE)
#endif  // _text_display_h_

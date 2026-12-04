// -------------------------------------------------------
// myFP2E32Dev GRAPHICS DISPLAY CLASS METHODS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2021. All Rights Reserved.
// Optional, not part of default configuration
// display_graphic.cpp
// -------------------------------------------------------

// -------------------------------------------------------
// REQUIRES THE FOLLOWING LIBRARY
// -------------------------------------------------------
// Download and install the library from
// https://github.com/ThingPulse/esp8266-oled-ssd1306


#include <Arduino.h>
#include <Wire.h>
#include "config.h"

#if defined(DISPLAYTYPE)
#if (DISPLAYTYPE == GRAPHIC_OLED12864)


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
// must come before "display_graphic.h"
// for GRAPHICS OLED 128x64 1.3" display with SSH1106 driver
#if (DRIVERTYPE == _SSH1106_)
#include <SH1106Wire.h>
#endif


// -------------------------------------------------------
// EXTERN CLASSES
// -------------------------------------------------------
#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

#include "temp_probe.h"
extern TEMP_PROBE *tempprobe;

#include "tcpip_server.h"
extern TCPIP_SERVER *tcpipsrvr;


// ------------------------------------------------------
// DEBUGGING
// CAUTION: DO NOT ENABLE DEBUGGING INFORMATION
// ------------------------------------------------------
// To see debug messages
//    uncomment DRVBRD_PRINT 1 below
//    reprogram controller
//    Enable and Start Debug Server
//    If output is to Port,
//        Use myDebugLogger (app) set to TCP/IP interface
//    If output is to Serial,
//        Use myDebugLogger set to Serial interface
// ------------------------------------------------------
// Remove comment below to enable messages
// ------------------------------------------------------
// Remove comment below to enable messages
//#define DISPLAYGRAPHICS_PRINT 1

#ifdef DISPLAYGRAPHICS_PRINT
#define displaymsg_print(fmt) dbgsrvr_print(fmt)
#define displaymsg_println(fmt) dbgsrvr_println(fmt)
#else
#define displaymsg_print(fmt)
#define displaymsg_println(fmt)
#endif


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
// bitmaps for display : boot, wifi, reboot, temp etc

#include "display_graphics.h"

//#include "boot.xbm"
//#include "duck.xbm"
//#include "halt.xbm"
//#include "motor0.xbm"
//#include "motor1.xbm"
//#include "reboot.xbm"
//#include "stop.xbm"
#include "temp.xbm"
//#include "wifi.xbm"


// -------------------------------------------------------
// DEFINES
// -------------------------------------------------------
#define MAX_WIDTH 127
#define MAX_HEIGHT 63


// -------------------------------------------------------
// I2C defined in defines.h
// OLED_ADDR
// I2CDATAPIN
// I2CCLKPIN


// -------------------------------------------------------
// Determine the number of connected clients to the focuser
// -------------------------------------------------------
// If one wants to find if there are any clients connected,
// so the display can be turned off, use
//
// if( tcpipsrvr->get_clients() == true) { // yes there is } else { // no }
//
// see below in - void GRAPHIC_DISPLAY::draw_main_update(DisplayStatus oledstate)


// -------------------------------------------------------
// DISPLAY CLASS
// -------------------------------------------------------
GRAPHIC_DISPLAY::GRAPHIC_DISPLAY(uint8_t addr, int sdapin, int sclpin)
  : _addr(addr), _sda(sdapin), _scl(sclpin) {
  _found = NOT_FOUND;
}

// -------------------------------------------------------
// START DISPLAY
// -------------------------------------------------------
bool GRAPHIC_DISPLAY::start(void) {
  bootmsg_print("GRAPHIC_DISPLAY ");
  bootmsg_println(__func__);

  // prevent any attempt to start if already started
  if (display_status == STATUS_RUNNING) {
    displaymsg_println(T_RUNNING);
    return STATUS_RUNNING;
  }

  // if disabled then do not start
  if (ControllerData->get_display_enable() == STATE_DISABLED) {
    displaymsg_println(T_DISABLED);
    return STATE_DISABLED;
  }

  _found = NOT_FOUND;

  // check if display is present
  Wire.beginTransmission(_addr);
  if (Wire.endTransmission() != 0) {
    displaymsg_println(T_NOTFOUND);
    _found = NOT_FOUND;
    return _found;
  } else {
#if defined(DRIVERTYPE)
#if (DRIVERTYPE == _SSH1106_)
    _display = new SH1106Wire(_addr, _sda, _scl, GEOMETRY_128_64);
#endif
#endif
    _found = FOUND;
    _display->init();
    delay(1000);
    _display->flipScreenVertically();
    _display->setFont(ArialMT_Plain_10);
    _display->setTextAlignment(TEXT_ALIGN_LEFT);
    _display->clear();
    _display->setTextAlignment(TEXT_ALIGN_CENTER);
    _display->setFont(ArialMT_Plain_10);
    String tmpstr = String(Project_Name) + ", " + String(Project_Version);
    _display->drawString(0, 0, tmpstr);
    // correction: Kenichi Aihara, 10-Oct-2025
    if (myfp2esp32mode == ACCESSPOINT) {
      _display->drawString(0, 12, T_SSID + String(myAPSSID));
    } else {
      _display->drawString(0, 12, T_SSID + String(mySSID));
    }
    _display->display();
    _display_screen_status = DisplayOn;
    displaymsg_println(T_RUNNING);
  }
  return _found;
}


// --------------------------------------------------------
// STOP DISPLAY
// --------------------------------------------------------
void GRAPHIC_DISPLAY::stop(void) {
  bootmsg_print("GRAPHIC_DISPLAY ");
  bootmsg_println(__func__);

  if (display_status == STATUS_RUNNING) {
    stop();
  }
  display_status = STATUS_STOPPED;
  _found = NOT_FOUND;
  delete _display;
}


// --------------------------------------------------------
// DISPLAY CLEAR
// --------------------------------------------------------
void GRAPHIC_DISPLAY::clear(void) {
  if (display_status == STATUS_RUNNING) {
    _display->clear();
  }
}


// --------------------------------------------------------
// DISPLAY OFF
// --------------------------------------------------------
void GRAPHIC_DISPLAY::off(void) {
  if (display_status == STATUS_RUNNING) {
    _display->displayOff();
    _display_screen_status = DisplayOff;
  }
}

// --------------------------------------------------------
// DISPLAY ON
// --------------------------------------------------------
void GRAPHIC_DISPLAY::on(void) {
  if (display_status == STATUS_RUNNING) {
    _display->displayOn();
    _display_screen_status = DisplayOn;
  }
}

// --------------------------------------------------------
// UPDATE DISPLAY PAGE
// --------------------------------------------------------
void GRAPHIC_DISPLAY::update(long fposition) {
  draw_main_update(fposition);
}

// --------------------------------------------------------
// UPDATE POSITION
// writes focuser position at specific location
// on display when the focuser is moving.
// --------------------------------------------------------
void GRAPHIC_DISPLAY::update_position(long fposition) {
  char buffer[10];
  char dir = (ControllerData->get_focuserdirection() == moving_in) ? '<' : '>';
  // Eric H, May 2026
  _display->setColor(BLACK);
  _display->fillRect(0,28,128,24); // clear the line before drawing
  _display->setColor(WHITE);

  snprintf(buffer, sizeof(buffer), "%ld:%i %c", fposition, (int)(fposition % ControllerData->get_brdstepmode()), dir);
  _display->drawString(64, 28, buffer);
  _display->display();
}

// --------------------------------------------------------
// UPDATE DISPLAY PAGES
// --------------------------------------------------------
void GRAPHIC_DISPLAY::draw_main_update(long fposition) {
  static int pg = 1;

  switch (pg) {
    case 1: page1(fposition); break;
    case 2: page2(); break;
    default: pg = 0; break;
  }
  pg++;
  if (pg > 2) {
    pg = 1;
  }
}

// --------------------------------------------------------
// SHOW PAGE 1
// --------------------------------------------------------
void GRAPHIC_DISPLAY::page1(long fposition) {
  char buffer[80];

  _display->clear();
  _display->setTextAlignment(TEXT_ALIGN_CENTER);
  _display->setFont(ArialMT_Plain_24);

  // check if there is a client connected
  if (tcpipsrvr->get_clients() == false) {
    // no client connected
    _display->drawString(64, 28, "offline");
    _display->setFont(ArialMT_Plain_10);
    String tmp = String(Project_Name) + ", " + String(Project_Version);
    _display->drawString(64, 0, tmp);
    snprintf(buffer, sizeof(buffer), "IP= %s", Controller_IP);
    _display->drawString(64, 14, buffer);
  } else {
    // TCP/IP client is connected
    char dir = (ControllerData->get_focuserdirection() == moving_in) ? '<' : '>';
    snprintf(buffer, sizeof(buffer), "%ld:%i %c", fposition, (int)(fposition % ControllerData->get_brdstepmode()), dir);
    _display->drawString(64, 28, buffer);
    _display->setFont(ArialMT_Plain_10);
    snprintf(buffer, sizeof(buffer), "µSteps: %i MaxPos: %ld", ControllerData->get_brdstepmode(), ControllerData->get_maxstep());
    _display->drawString(64, 0, buffer);
    snprintf(buffer, sizeof(buffer), "TargetPos:  %ld", ftargetPosition);
    _display->drawString(64, 12, buffer);
  }
  _display->setTextAlignment(TEXT_ALIGN_LEFT);
  if (ControllerData->get_tempmode() == CELSIUS) {
    snprintf(buffer, sizeof(buffer), "TEMP: %.2f C", temp);
  } else {
    float tempf = (temp * 9.0) / 5.0;
    snprintf(buffer, sizeof(buffer), "TEMP: %.2f F", tempf);
  }
  _display->drawString(54, 54, buffer);
  snprintf(buffer, sizeof(buffer), "BL: %i", ControllerData->get_backlashsteps_out());
  _display->drawString(0, 54, buffer);
  snprintf(buffer, sizeof(buffer), "%c", _heartbeat[++_count_hb % 4]);
  _display->drawString(8, 14, buffer);
  _display->display();
}

// --------------------------------------------------------
// SHOW PAGE 2
// --------------------------------------------------------
void GRAPHIC_DISPLAY::page2(void) {
  char buffer[80];

  _display->clear();
  // check if there is a client connected
  if (tcpipsrvr->get_clients() == false) {
    // no client connected
    _display->drawString(64, 28, "offline");
    _display->setFont(ArialMT_Plain_10);
    String tmp = String(Project_Name) + ", " + String(Project_Version);
    _display->drawString(64, 0, tmp);
    snprintf(buffer, sizeof(buffer), "IP= %s", Controller_IP);
    _display->drawString(64, 14, buffer);
  } else {
    // tcpip client is connected
    _display->drawXbm(0, 0, itemp1_width, itemp1_height, itemp1);
    if (ControllerData->get_tempmode() == CELSIUS) {
      snprintf(buffer, sizeof(buffer), "TEMP: %.2f C", temp);
    } else {
      float tempf = (temp * 9.0) / 5.0;
      snprintf(buffer, sizeof(buffer), "TEMP: %.2f F", tempf);
    }
    _display->drawString(16, 16, buffer);
  }
}


// --------------------------------------------------------
// HANDLER FOR BOOT MESSAGES
// Graphics display does not have a scroll method
// --------------------------------------------------------
void GRAPHIC_DISPLAY::showmsg(const char *txtmsg) {
  _display->clear();
  _display->drawString(0, 0, txtmsg);
  _display->display();  
}

#endif  // #if (DISPLAYTYPE == GRAPHIC_OLED12864)
#endif  // #if defined(DISPLAYTYPE)

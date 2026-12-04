// -------------------------------------------------------
// myFP2E32Dev TEXT_DISPLAY CLASS METHODS
// OLED 0.96", 128x64, 16 chars by 8 lines
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2021. All Rights Reserved.
// Optional, Enable/Disable in config.h
// display_text.cpp
// -------------------------------------------------------


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>
#include <Wire.h>
#include "config.h"

#if defined(DISPLAYTYPE)
#if (DISPLAYTYPE == TEXT_OLED12864)


// -------------------------------------------------------
// EXTERN CLASSES
// -------------------------------------------------------
#include "controller_data.h"
extern CONTROLLER_DATA* ControllerData;

#include "driver_board.h"
extern DRIVER_BOARD* driverboard;

// must come before "display_text.h"
#if (DRIVERTYPE == _SSD1306_)
#include <mySSD1306Ascii.h>
#include <mySSD1306AsciiWire.h>
#endif  // #if (DRIVERTYPE == _SSD1306_)

#include "display_text.h"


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
//#define DISPLAYTEXT_PRINT 1

#ifdef DISPLAYTEXT_PRINT
#define displaymsg_print(fmt) dbgsrvr_print(fmt)
#define displaymsg_println(fmt) dbgsrvr_println(fmt)
#else
#define displaymsg_print(fmt)
#define displaymsg_println(fmt)
#endif  // #ifdef DISPLAYTEXT_PRINT


// -------------------------------------------------------
// DATA
// -------------------------------------------------------
// E - Enable(d)
// D - Disable(d)
// R - Running
// S - Stopped

// pg1
const char* DT_POSITION         = "Pos   : ";  //
const char* DT_TARGETPOSITION   = "Target: ";  //
const char* DT_ISMOVING         = "Moving: ";  //
const char* DT_TEMPERATURE      = "Temp  : ";  //
const char* DT_MAXSTEPS         = "MaxPos: ";  //
const char* DT_MOTORSPEED       = "Speed : ";  //
const char* DT_STEPMODE         = "SMode : ";  //
// pg2 Heading=10
const char* DT_COILPOWER        = "Coil pwr: ";  // ON | OFF
const char* DT_REVERSE          = "Reverse : ";  // ON | OFF
const char* DT_BACKLASHIN       = "BL In   : ";  // E | D 
const char* DT_BACKLASHOUT      = "BL Out  : ";  // E | D 
const char* DT_BACKLASHINSTEPS  = "BL In # : ";  //
const char* DT_BACKLASHOUTSTEPS = "BL Out #: ";  //
// pg3
const char* DT_STEPSIZE         = "Stepsz   : ";  //
const char* DT_STEPSIZESTATE    = "Stepsz en: ";  // E | D 
const char* DT_HPSWSTATE        = "hpsw en  : ";  // E | D 
const char* DT_INOUTLEDSTATE    = "LED  en  : ";  // E | D 
const char* DT_INOUTLEDMODE     = "LED Mode : ";  // Pulse | Move
const char* DT_PBSTATE          = "PB en    : ";  // E | D 
const char* DT_PBSTEPS          = "PB Steps : ";
const char* DT_PULSEMODE        = "Pul";          //
const char* DT_MOVEMODE         = "Mov";          //
//pg4
const char* DT_TEMPMODE          = "Temp C/F : "; //
const char* DT_TEMPPROBESTATUS   = "TProbe en: "; //
const char* DT_TEMPCOMPSTATE     = "TComp en : "; //
const char* DT_TEMPCOMPSTEPS     = "TComp #  : "; //
const char* DT_TEMPCOMPDIRECTION = "TComp Dir: "; //
// pg5
const char* DT_PAGETIME          = "Pg time: ";   //
const char* DT_SHOWPOSONMOVE     = "ShowPos: ";   //
const char* DT_DRIVERBOARD       = "DrvBrd : ";   //
const char* DT_FIRMWAREVERSION   = "Firm # : ";   //
// pg6
const char* DT_PRESETS = "Presets";   //
const char* DT_PRESET1 = "1: ";       //
const char* DT_PRESET2 = "2: ";       //
const char* DT_PRESET3 = "3: ";       //
const char* DT_PRESET4 = "4: ";       //
const char* DT_PRESET5 = "5: ";       //
const char* DT_PRESET6 = "6: ";       //
// pg7
const char* DT_ALPACASRVRSTATUS      = "ALPACASrvr:";  //
const char* DT_SRVRPORT              = "Port      :";  //
const char* DT_MANAGEMENTSRVRSTATUS  = "MNGNT Srvr:";  //
const char  DT_SRVRSTATUSRUN         = 'R';            //
const char  DT_SRVRSTATUSSTOP        = 'S';            //
// pg8
const char* DT_TCPIPSRVRSTATUS       = "TCPIP Srvr:";  //
const char* DT_WEBSRVRSTATUS         = "WEB   Srvr:";  //
const char* DT_PAGENUMBER            = "Pg ";          //


// -------------------------------------------------------
// CLASS
// -------------------------------------------------------
TEXT_DISPLAY::TEXT_DISPLAY(uint8_t addr, int sdapin, int sclpin)
  : _addr(addr), _sda(sdapin), _scl(sclpin) {
  _found = NOT_FOUND;
}


// -------------------------------------------------------
// START DISPLAY
// -------------------------------------------------------
bool TEXT_DISPLAY::start() {
  bool result = false;
  
  displaymsg_print("TEXT_DISPLAY ");
  displaymsg_println(__func__);

  // prevent any attempt to start if already started
  if (display_status == STATUS_RUNNING) {
    displaymsg_println(T_RUNNING);
    result = true;
    return result;
  }

  // if disabled then do not start
  if (ControllerData->get_display_enable() == STATE_DISABLED) {
    displaymsg_println(T_DISABLED);
    result = false;
    return result;
  }

  // set defaults, if display is found then these will change
  _found = NOT_FOUND;

  // check if display is present
  Wire.beginTransmission(_addr);
  if (Wire.endTransmission() != 0) {
    displaymsg_println(T_NOTFOUND);
    _found = NOT_FOUND;
    result = false;
    return result;
  } else {
#if defined(DRIVERTYPE)
#if (DRIVERTYPE == _SSD1306_)
    //_display = new SSD1306Wire(_addr, _sda, _scl, GEOMETRY_128_64);
    _display = new SSD1306AsciiWire();
    result = true;
#endif  // #if (DRIVERTYPE == _SSD1306_)
#endif  // 
    _display->begin(&Adafruit128x64, _addr);
    _found = FOUND;
    //_display->set400kHz();
    _display->setFont(Adafruit5x7);
    _display->clear();            // clear also sets cursor at 0,0
    _display->Display_Normal();   // black on white
    _display->Display_On();       // 
    _display->Display_Rotate(0);  // portrait, not rotated
    _display->setContrast(ControllerData->get_display_brightness());
    _display_screen_status == DisplayOn;
    displaymsg_println(T_RUNNING);
  }
  return true;
}

// --------------------------------------------------------
// STOP DISPLAY
// --------------------------------------------------------
void TEXT_DISPLAY::stop(void) {
  displaymsg_print("TEXT_DISPLAY ");
  displaymsg_println(__func__);

  if (display_status == STATUS_RUNNING) {
    stop();
  }
  displaymsg_println(TUC_STOP);
  displaymsg_println(TextDisplaymsg);
  display_status == STATUS_STOPPED;
  _found = NOT_FOUND;
  delete _display;
}

// --------------------------------------------------------
// DISPLAY CLEAR
// --------------------------------------------------------
void TEXT_DISPLAY::clear(void) {
  if (display_status == STATUS_RUNNING) {
    _display->clear();
  }
}

// --------------------------------------------------------
// DISPLAY OFF
// --------------------------------------------------------
void TEXT_DISPLAY::off(void) {
  if (display_status == STATUS_RUNNING) {
    _display->clear();
    _display->Display_Off();
    _display_screen_status = DisplayOff;
  }
}

// --------------------------------------------------------
// DISPLAY ON
// --------------------------------------------------------
void TEXT_DISPLAY::on(void) {
  if (display_status == STATUS_RUNNING) {
    _display->Display_On();
    _display_screen_status = DisplayOn;
  }
}

// --------------------------------------------------------
// DISPLAY BRIGHTNESS
// --------------------------------------------------------
void TEXT_DISPLAY::display_setbrightness(uint8_t level) {
  if (display_status == STATUS_RUNNING) {
    _display->setContrast(level);
  }
}

// --------------------------------------------------------
// UPDATE DISPLAY PAGE
// --------------------------------------------------------
void TEXT_DISPLAY::update(long fposition) {
  draw_main_update(fposition);
}

// --------------------------------------------------------
// UPDATE POSITION
// --------------------------------------------------------
void TEXT_DISPLAY::update_position(long fposition) {
  _display->setCursor(0, 0);
  _display->print(DT_POSITION);
  _display->print(fposition);
  _display->clearToEOL();
  _display->println();

  _display->print(DT_TARGETPOSITION);
  _display->print(ftargetPosition);
  _display->clearToEOL();
  _display->println();
}

// --------------------------------------------------------
// UPDATE DISPLAY PAGE
// void draw_main_update(long);
// controlled by task timer
// --------------------------------------------------------
void TEXT_DISPLAY::draw_main_update(long fposition) {
  static int displaybitmask = 1;
  _display->clear();
  static int page = 0;
  String mypage = ControllerData->get_display_pageoption();
  for (int i = 0; i < mypage.length(); i++) {
    page *= 2;
    if (mypage[i] == '1') {
      page++;
    }
  }

  // find the next page to display
  // mask off one bit at a time, skip page if not enabled
  while ((page & displaybitmask) == 0) {
    displaybitmask *= 2;
    // 255 = B11111111
    if (displaybitmask > 255) {
      break;
    }
  }  // while ( (page & displaybitmask) == 0 )

  // bitmask stopped at page indicating 1 in page option string
  // ensure that mask does not exceed page value
  // 255 = B111111111
  if (displaybitmask > 255) {
    // reset bitmask
    displaybitmask = 1;
  }

  // displaybitmask is the page to display
  // 1=pg1, 2=pg2, 4=pg3, 8=pg4 etc
  switch (displaybitmask) {
    case 1: page1(fposition); break;
    case 2: page2(); break;
    case 4: page3(); break;
    case 8: page4(); break;
    case 16: page5(); break;
    case 32: page6(); break;
    case 64: page7(); break;
    case 128: page8(); break;
    default: page1(fposition); break;
  }
  // next page
  displaybitmask *= 2;
}

// --------------------------------------------------------
// Print page number at bottom of display
// --------------------------------------------------------
void TEXT_DISPLAY::printpagenumber(byte pagenum) {
  _display->setCursor(0, 7);
  _display->print(DT_PAGENUMBER);
  _display->print(pagenum);
}

// --------------------------------------------------------
// void page1(long, float);
// Position, Target, isMoving, Temperature, temp mode,
// MaxStep, Motor speed, Step mode
// --------------------------------------------------------
void TEXT_DISPLAY::page1(long fposition) {
  char tempString[20];
  bool imstate;

  // L1 Position
  _display->home();
  _display->print(DT_POSITION);
  _display->print(fposition);
  _display->clearToEOL();

  // L2 Target
  _display->println();
  _display->print(DT_TARGETPOSITION);
  _display->print(ftargetPosition);
  _display->clearToEOL();
  _display->println();

  // L3 ismoving
  _display->print(DT_ISMOVING);
  portENTER_CRITICAL(&isMovingMux);
  imstate = isMoving;
  portEXIT_CRITICAL(&isMovingMux); 
  if (imstate == true) {
    _display->print(T_TRUE);
  } else {
    _display->print(T_FALSE);
  }
  _display->clearToEOL();
  _display->println();

  // L4 Temperature
  _display->print(DT_TEMPERATURE);
  // C or F
  if (ControllerData->get_tempmode() == CELSIUS) {
    _display->print(String(temp, 2));
    _display->print(" c");
  } else {
    float tempf = (temp * 9.0) / 5.0;
    _display->print(String(tempf, 2));
    _display->print(" f");
  }
  _display->clearToEOL();
  _display->println();

  // L5 MaxSteps
  _display->print(DT_MAXSTEPS);
  ltoa(ControllerData->get_maxstep(), tempString, 10);
  _display->print(tempString);
  _display->clearToEOL();
  _display->println();

  // L6 Motor speed
  _display->print(DT_MOTORSPEED);
  _display->print(motor_speed[ControllerData->get_motorspeed()][0]);
  _display->clearToEOL();
  _display->println();

  // L7 Step mode
  _display->print(DT_STEPMODE);
  _display->print(ControllerData->get_brdstepmode());
  _display->clearToEOL();
  _display->println();

  printpagenumber(1);
}

// --------------------------------------------------------
// void page2(void);
// Coil Power, Reverse, 
// Backlash State In, Backlash State Out, 
// Backlash Steps In, Backlash Steps Out
// --------------------------------------------------------
void TEXT_DISPLAY::page2(void) {
  // L1 Coil power
  _display->print(DT_COILPOWER);
  if (ControllerData->get_coilpower_enable() == STATE_ENABLED) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L2 Reverse direction
  _display->print(DT_REVERSE);
  if (ControllerData->get_reverse_enable() == STATE_ENABLED) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L3 backlash in state
  _display->print(DT_BACKLASHIN);
  if (ControllerData->get_backlash_in_enable() == STATE_ENABLED) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L4 backlash out state
  _display->print(DT_BACKLASHOUT);
  if (ControllerData->get_backlash_out_enable() == STATE_ENABLED) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L5 backlash in steps
  _display->print(DT_BACKLASHINSTEPS);
  _display->print(ControllerData->get_backlashsteps_in());
  _display->clearToEOL();
  _display->println();

  // L6 backlash out steps
  _display->print(DT_BACKLASHOUTSTEPS);
  _display->print(ControllerData->get_backlashsteps_out());
  _display->clearToEOL();
  _display->println();

  printpagenumber(2);
}

// --------------------------------------------------------
// void page3(void);
// Step size, StepSize Enable status, HPSW Enable status,
// InOut LED Enable status, InOut LED mode, 
// PushButton Enable status, PushButton Steps
// --------------------------------------------------------
void TEXT_DISPLAY::page3(void) {
  // L1 Step Size
  _display->print(DT_STEPSIZE);
  _display->print(ControllerData->get_stepsize(), 2);
  _display->clearToEOL();
  _display->println();

  // L2 Step Size state
  _display->print(DT_STEPSIZESTATE);
  if (ControllerData->get_stepsize_enable() == STATE_ENABLED) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L3 HPSW Enable State
  _display->print(DT_HPSWSTATE);
  if (ControllerData->get_hpswitch_enable() == STATE_ENABLED) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L4 IN-OUT LED state
  _display->print(DT_INOUTLEDSTATE);
  if (ControllerData->get_inoutled_enable() == STATE_ENABLED) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L5 IN-OUT LED mode, Pulse or Move
  _display->print(DT_INOUTLEDMODE);
  if (ControllerData->get_inoutled_mode() == LEDPULSE) {
    _display->print(DT_PULSEMODE);
  } else {
    _display->print(DT_MOVEMODE);
  }
  _display->clearToEOL();
  _display->println();

  // L6 Push Button state
  _display->print(DT_PBSTATE);
  if (driverboard->get_pushbuttons_loaded() == STATE_ENABLED) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L7 Push Button steps
  _display->print(DT_PBSTEPS);
  _display->print(String(ControllerData->get_pushbutton_steps()));
  _display->clearToEOL();
  _display->println();
  printpagenumber(3);
}

// --------------------------------------------------------
// void page4(void);
// Temp Probe State, temperature compensation enable state,
// temperature compensation coefficient #steps, 
// temperature compensation direction
// --------------------------------------------------------
void TEXT_DISPLAY::page4(void) {
  // L1 Temp Probe Status
  _display->print(DT_TEMPPROBESTATUS);
  if (tempprobe_status == STATUS_RUNNING) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L2 temperature compensation enable state
  _display->print(DT_TEMPCOMPSTATE);
  if (tempcomp_state == STATE_ENABLED) {
    _display->print(T_ON);
  } else {
    _display->print(T_OFF);
  }
  _display->clearToEOL();
  _display->println();

  // L3 temperature compensation coefficient #steps
  _display->print(DT_TEMPCOMPSTEPS);
  _display->print(ControllerData->get_tempcoefficient());
  _display->clearToEOL();
  _display->println();

  // L4 temperature compensation direction
  _display->print(DT_TEMPCOMPDIRECTION);
  _display->print(ControllerData->get_tcdirection());
  _display->clearToEOL();
  _display->println();

  printpagenumber(4);
}

// --------------------------------------------------------
// void page5(void);
// Display Page Time, Update Position when moving, 
// Driver Board, Firmware Version
// --------------------------------------------------------
void TEXT_DISPLAY::page5(void) {
  // L1 diaplay page time
  _display->print(DT_PAGETIME);
  _display->print(ControllerData->get_display_pagetime());
  _display->clearToEOL();
  _display->println();
  // L2 update position when moving
  _display->print(DT_SHOWPOSONMOVE);
  _display->print(ControllerData->get_display_updateonmove());
  _display->clearToEOL();
  _display->println();
  // L3 Driver Board
  _display->print(DT_DRIVERBOARD);
  _display->print(ControllerData->get_brddrv());
  _display->clearToEOL();
  _display->println();
  // L4 Firmware Version
  _display->print(DT_FIRMWAREVERSION);
  _display->print(Project_Version);
  _display->clearToEOL();
  _display->println();

  printpagenumber(5);
}

// --------------------------------------------------------
// void page6(void);
// Focuser Presets 1-6
// --------------------------------------------------------
void TEXT_DISPLAY::page6(void) {
  // L1 Header Presets
  _display->print(DT_PRESETS);
  _display->clearToEOL();
  _display->println();
  // L2 Preset 1
  _display->print(DT_PRESET1);
  _display->print(ControllerData->get_focuserpreset(0));
  _display->clearToEOL();
  _display->println();
  // L3 Preset 2
  _display->print(DT_PRESET2);
  _display->print(ControllerData->get_focuserpreset(1));
  _display->clearToEOL();
  _display->println();
  // L4 Preset 3
  _display->print(DT_PRESET3);
  _display->print(ControllerData->get_focuserpreset(2));
  _display->clearToEOL();
  _display->println();
  // L5 Preset 4
  _display->print(DT_PRESET4);
  _display->print(ControllerData->get_focuserpreset(3));
  _display->clearToEOL();
  _display->println();
  // L6 Preset 5
  _display->print(DT_PRESET5);
  _display->print(ControllerData->get_focuserpreset(4));
  _display->clearToEOL();
  _display->println();
  // L7 Preset 6
  _display->print(DT_PRESET6);
  _display->print(ControllerData->get_focuserpreset(5));
  _display->clearToEOL();
  _display->println();

  printpagenumber(6);
}

// --------------------------------------------------------
// void page7(void);
// SSID, IP Address, AccessPoint || Station, 
// Alpaca Server Status, 
// --------------------------------------------------------
void TEXT_DISPLAY::page7(void) {
  // L1 SSID
  _display->setCursor(0, 0);
  _display->print(T_SSID);
  // correction: Kenichi Aihara, 10-Oct-2025
  if (myfp2esp32mode == ACCESSPOINT) {
    _display->println(myAPSSID);
  } else {
    _display->println(mySSID);
  }
  _display->clearToEOL();
  _display->println();
  // L2 IP Address
  _display->print(T_IPADDRESS);
  _display->print(Controller_IP);
  _display->clearToEOL();
  _display->println();
  // L3 Controller Mode AP or Station
  if (myfp2esp32mode == ACCESSPOINT) {
    _display->print(T_ACCESSPOINT);
    _display->clearToEOL();
    _display->println();
  } else {
    _display->print(T_STATION);
    _display->clearToEOL();
    _display->println();
  }
  // L4 ALPACA Server Status
  _display->print(DT_ALPACASRVRSTATUS);
  (alpacasrvr_status == STATUS_RUNNING) ? _display->print(DT_SRVRSTATUSRUN) : _display->print(DT_SRVRSTATUSSTOP);
  _display->clearToEOL();
  _display->println();
  // L5 ALPACA Port
  _display->print(DT_SRVRPORT);
  _display->print(ControllerData->get_alpacasrvr_port());
  _display->clearToEOL();
  _display->println();
  // L6 Management Server Status
  _display->print(DT_MANAGEMENTSRVRSTATUS);
  (mngsrvr_status == STATUS_RUNNING) ? _display->print(DT_SRVRSTATUSRUN) : _display->print(DT_SRVRSTATUSSTOP);
  _display->clearToEOL();
  _display->println();
  // L7 Management Server Port
  _display->print(DT_SRVRPORT);
  _display->print(ControllerData->get_mngsrvr_port());
  _display->clearToEOL();
  _display->println();

  printpagenumber(7);
}


// --------------------------------------------------------
// DISPLAY PAGE 8: TCPIP, Web server
// void page8(void);
// --------------------------------------------------------
void TEXT_DISPLAY::page8(void) {
  // L1 TCPIP Server Status
  _display->print(DT_TCPIPSRVRSTATUS);
  (tcpipsrvr_status == STATUS_RUNNING) ? _display->print(DT_SRVRSTATUSRUN) : _display->print(DT_SRVRSTATUSSTOP);
  _display->clearToEOL();
  _display->println();
  // L2 TCPIP Server Port
  _display->print(DT_SRVRPORT);
  _display->print(ControllerData->get_tcpipsrvr_port());
  _display->clearToEOL();
  _display->println();
  // L3 Web Server Status
  _display->print(DT_WEBSRVRSTATUS);
  (websrvr_status == STATUS_RUNNING) ? _display->print(DT_SRVRSTATUSRUN) : _display->print(DT_SRVRSTATUSSTOP);
  _display->clearToEOL();
  _display->println();
  // L4 Web Server Port
  _display->print(DT_SRVRPORT);
  _display->print(ControllerData->get_websrvr_port());
  _display->clearToEOL();
  _display->println();

  printpagenumber(8);
}

// --------------------------------------------------------
// DISPLAY bright() set display brightness to high
// --------------------------------------------------------
void TEXT_DISPLAY::bright(void) {
  if (display_status == STATUS_RUNNING) {
    _display->Display_Bright();
  }
}

// --------------------------------------------------------
// DISPLAY dim() set display brightness to low
// --------------------------------------------------------
void TEXT_DISPLAY::dim(void) {
  if (display_status == STATUS_RUNNING) {
    _display->Display_Dim();
  }
}

// --------------------------------------------------------
// DISPLAY normal() set display brightness to normal
// --------------------------------------------------------
void TEXT_DISPLAY::normal(void) {
  if (display_status == STATUS_RUNNING) {
    _display->Display_Normal();
  }
}

// --------------------------------------------------------
// DISPLAY showmsg(char *)
// Show Text Message on display
// --------------------------------------------------------
void TEXT_DISPLAY::showmsg(const char *txtmsg) {
  _display->println(txtmsg);
}

// --------------------------------------------------------
// DISPLAY scroll(bool)
// Show Text Message on display
// --------------------------------------------------------
void TEXT_DISPLAY::scroll(bool state) {
  _display->setScroll(state);
}


#endif  // #if (DISPLAYTYPE == TEXT_OLED12864)
#endif  // #if defined(DISPLAYTYPE)


// -------------------------------------------------------
// myFP2E32Dev BOARD DRIVER CLASS DEFINITIONS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// © Paul P, 2021-2022. All Rights Reserved. TMC22xx code
// Default Configuration
// driver_board.h
// -------------------------------------------------------
#ifndef _driver_board_h
#define _driver_board_h

// required for FOCUSER
#include "config.h"  // includes boarddefs.h and defines.h

// HALF STEPPER Boards
// include myHalfStepperESP32.h, myStepperESP32.h
#if ((FOCUSER == PRO2ESP32ULN2003) \
  || (FOCUSER == PRO2ESP32L298N) \
  || (FOCUSER == PRO2ESP32L293DMINI) \
  || (FOCUSER == PRO2ESP32L9110S) \
  || (FOCUSER == PRO2ESP32DIY38PL298N) \
  || (FOCUSER == PRO2ESP32DIY38PULN2003))
#include <myHalfStepperESP32.h>  
#endif

// TMCSTEPPER Boards
// library https://github.com/teemuatlut/TMCStepper
#if ((FOCUSER == PRO2ESP32TMC2209) \
|| (FOCUSER == PRO2ESP32TMC2225) \
|| (FOCUSER == PRO2ESP32TMC2209P) \
|| (FOCUSER == PRO2ESP32TMC2209LGTM) \
|| (FOCUSER == PRO2ESP32TMC2209XIAOC3))
#define SERIAL_PORT2 Serial2
#include <TMCStepper.h>
#endif


// -------------------------------------------------------
// JOYSTICK1
// 2-AXIS Analog Thumb Joystick for Arduino
// -------------------------------------------------------
// https://www.ebay.com/itm/1PCS-New-PSP-2-Axis-Analog-Thumb-GAME-Joystick-Module-3V-5V-For-arduino-PSP/401236361097
// https://www.ebay.com/itm/1PCS-New-PSP-2-Axis-Analog-Thumb-GAME-Joystick-Module-3V-5V-For-arduino-PSP/232426858990
// PBIN and PBOUT need to be analog pins
// ESP32 analog input is 0-4095. GND=GND, VCC=3.3V
// -------------------------------------------------------


// -------------------------------------------------------
// JOYSTICK2
// Keyes KY-023 PS2 style 2-Axis Joystick with Switch
// -------------------------------------------------------
// https://www.ebay.com/sch/i.html?_from=R40&_trksid=p2510209.m570.l1313&_nkw=Keyes+KY-023+PS2+style+2-Axis+Joystick+with+Switch&_sacat=0
//
// On ESP32 analog input is 0-4095. GND=GND, VCC=3.3V
// If using JOYSTICK TYPE2 WITH SWITCH
//      Wire SW to J1-y HEADER ON PCB
//      install jumper on J3-PB0EN
// -------------------------------------------------------


// -------------------------------------------------------
// DRIVER BOARD CLASS : DO NOT CHANGE
// -------------------------------------------------------
class DRIVER_BOARD {
public:
  DRIVER_BOARD();       // constructor
  ~DRIVER_BOARD(void);  // destructor
  void start(long);
  void initmove(bool, long);   // prepare to move
  void movemotor(byte, bool);  // move the motor
  bool init_hpsw(void);        // init home position switch
  void init_tmc2209(void);     // init TMC2209
  void init_tmc2225(void);     // init TMC2225
  bool hpsw_alert(void);       // check HPSW, TMC2209 stall guard or physical switch
  void end_move(void);         // end a move

  bool set_leds(bool);  // set LEDs logic state
  bool get_leds_loaded(void);

  bool set_pushbuttons(bool);
  bool get_pushbuttons_loaded(void); // return state of LEDs
  void update_pushbuttons(void);     // update LEDs state
  bool set_joystick1(bool);          // set Joystick1 state
  bool get_joystick1_loaded(void);   // joystick1 initialized?
  void update_joystick1(void);       // update joystick1
  bool set_joystick2(bool);          // set Joystick2 state
  bool get_joystick2_loaded(void);   // Joystick2 initialized?
  void update_joystick2(void);       // update joystick2
  bool get_joystick2_swstate(void);  // read joystick1 switch state
  void set_joystick2_swstate(bool);  // needed by ISR to set the switch flag, joystick2

  // get
  long getposition(void);
  byte getstallguardvalue(void);
  bool getdirection(void);

  // set
  void enablemotor(void);
  void releasemotor(void);
  void setposition(long);
  void setstepmode(int);  // set the driver board pins or s/w

  // tmc
  void setstallguardvalue(byte);
  void settmc2225current(int);
  void settmc2209current(int);
  void setinterpolation(bool);

private:
  // HALF STEPPER Boards (SM 1..2)
#if ((FOCUSER == PRO2ESP32ULN2003) \
  || (FOCUSER == PRO2ESP32L298N) \
  || (FOCUSER == PRO2ESP32L293DMINI) \
  || (FOCUSER == PRO2ESP32L9110S) \
  || (FOCUSER == PRO2ESP32DIY38PL298N) \
  || (FOCUSER == PRO2ESP32DIY38PULN2003))
  HalfStepper* myhstepper;
  Stepper* mystepper;
#endif
  // TMC2225
#if (FOCUSER == PRO2ESP32TMC2225)
  // protect mytmcstepper - it is not defined if not using tmc2225
  TMC2208Stepper* mytmcstepper;
#endif
  // TMC2209
#if ((FOCUSER == PRO2ESP32TMC2209) \
|| (FOCUSER == PRO2ESP32TMC2209P) \
|| (FOCUSER == PRO2ESP32TMC2209LGTM) \
|| (FOCUSER == PRO2ESP32TMC2209XIAOC3))
  // protect mytmcstepper - it is not defined if not using tmc2209
  TMC2209Stepper* mytmcstepper;
#endif

  unsigned int _clock_frequency;  // clock frequency used to generate 2us delay for ESP32 160Mhz/240Mhz
  long _focuserposition;  // current focuser position
  int _inputpins[4];      // input pins for driving stepper boards

  int _motorspeed;
  int _reverse;       // ControllerData->get_reverse_enable()
  byte _sgval;        // ControllerData->get_stallguard_value()
  int _dirpin;        // ControllerData->get_brddirpin()
  int _enablepin;     // ControllerData->get_brdenablepin()
  int _steppin;       // ControllerData->get_brdsteppin()
  int _brdinledpin;   // ControllerData->get_brdinledpin()
  int _brdoutledpin;  // ControllerData->get_brdoutledpin()
  int _brdhpswpin;    // ControllerData->get_brdhpswpin()

  byte _ledmode;      // ControllerData->get_inoutled_mode()
  int _stepmode;     // ControllerData->get_brdstepmode()

  bool _leds_loaded = STATE_NOTLOADED;
  bool _pushbuttons_loaded = STATE_NOTLOADED;
  bool _joystick1_loaded = STATE_NOTLOADED;
  bool _joystick2_loaded = STATE_NOTLOADED;
  bool _joystick2_swstate = STATE_DISABLED;
};


#endif  // _driverboards_h

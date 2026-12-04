// --------------------------------------------------------
// myFP2E32Dev BOARD DRIVER CLASS METHODS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// © Paul P, 2021-2022. All Rights Reserved. TMC22xx code
// Default Configuration
// driver_board.cpp
// myFP2E32Dev_323_02
// --------------------------------------------------------


// --------------------------------------------------------
// INCLUDES
// --------------------------------------------------------
#include <Arduino.h>
#include "config.h"

// DEFAULT CONFIGURATION
// Driverboard
// Home Position Switch
// In-Out LEDs
// Joystick1 and Joystick2
// Pushbuttons
// Step Mode


// -------------------------------------------------------
// DEBUGGING
// CAUTION: DO NOT ENABLE DEBUGGING INFORMATION
// To see debug messages
//   uncomment FOCUSER_PRINT 1 below
//   reprogram controller
//   Enable and Start Debug Server
//   If output is to Port
//      use app myDebugLogger set to TCP/IP interface
//   If output is to Serial
//      use app myDebugLogger set to Serial interface
// -------------------------------------------------------
// Remove comment to send debug msg's to Debug Server
#define DRIVERBOARD_PRINT 1

#ifdef DRIVERBOARD_PRINT
#define drvbrd_print(fmt) Serial.print(fmt)
#define drvbrd_println(fmt) Serial.println(fmt)
#else
#define drvbrd_print(fmt)
#define drvbrd_println(fmt)
#endif


// --------------------------------------------------------
// CLASSES
// --------------------------------------------------------
#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

// import defines for stall guard and current (amps) settings
// for all TMC driver boards
// #if  >>> use FOCUSER and DRVCHIP
// if() >>> use BoardID

// TMC DRIVER CHIPS
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2225) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
#include "defines/tmcstepper_defines.h"
#endif

// DRIVER BOARD
#include "driver_board.h"
extern DRIVER_BOARD *driverboard;


// --------------------------------------------------------
// EXTERNS
// --------------------------------------------------------
extern volatile bool timerSemaphore;
extern uint32_t stepcount;  // number of move steps for timer ISR
extern portMUX_TYPE timerSemaphoreMux;
extern portMUX_TYPE stepcountMux;


// --------------------------------------------------------
// JOYSTICK DEFINITIONS
// joystick pin definitions come from the Board config
// --------------------------------------------------------
// other joystick settings
#define JZEROPOINT 1837  // value read when joystick is centered
#define JTHRESHOLD 300   // margin of error around center position
#define JMAXVALUE 4095   // maximum value reading of joystick
#define JMINVALUE 0      // minimum value reading of joystick


// --------------------------------------------------------
// DEFINES
// --------------------------------------------------------


// --------------------------------------------------------
// DATA
// --------------------------------------------------------
// shared between interrupt handler and driverboard class
// direction of steps to move
bool stepdir;


// --------------------------------------------------------
// TIMER INTERRUPT
// --------------------------------------------------------
// required for get CPU frequency
#include "esp32-hal-cpu.h"
// use a unique name for the timer
hw_timer_t *movetimer = NULL;

/*
  if (stepcount && !(driverboard->hpsw_alert() && stepdir == moving_in))

  stepcount   stepdir        hpsw_alert     action
  ----------------------------------------------------
    0           x             x             stop
    >0          moving_out    x             step
    >0          moving_in     False         step
    >0          moving_in     True          stop
*/

//inline void asm2uS() __attribute__((always_inline));

// On esp32 with 240mHz clock a nop takes ? 1/240000000
// second or 0.000000004166 of a second, or 0.00416667
// micro-seconds. To get 1us we need 240 nop instructions.

// This is 40 NOP instructions, Called 6 times would
// give 1uS, and for 2uS we would call it 12 times.
inline void asm1uS() {
  asm volatile(
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t"
    "nop \n\t" ::);
}


// --------------------------------------------------------
// timer ISR  Interrupt Service Routine
// STEP MOTOR
// --------------------------------------------------------
void IRAM_ATTR onTimer() {
  static bool mjob = false;  // motor job is running or not

  // if stepcount > 0
  // AND NOT(hpsw alert AND direction = move in)
  // then step motor

  if (stepcount && !(driverboard->hpsw_alert() && stepdir == moving_in)) {
    driverboard->movemotor(stepdir, true);
    portENTER_CRITICAL(&stepcountMux);
    stepcount--;
    portEXIT_CRITICAL(&stepcountMux);
    // job is running
    mjob = true;
  } else {
    // stepcount = 0, OR hpsw alert, OR
    if (mjob == true) {
      // just in case hps_alert was fired up
      portENTER_CRITICAL(&stepcountMux);
      stepcount = 0;
      portEXIT_CRITICAL(&stepcountMux);
      // wait, and do nothing
      mjob = false;
      portENTER_CRITICAL(&timerSemaphoreMux);
      timerSemaphore = true;
      portEXIT_CRITICAL(&timerSemaphoreMux);
    }
  }
}


// --------------------------------------------------------
// JOYSTICK2
// Keyes KY-023 PS2 style 2-Axis Joystick
// --------------------------------------------------------
// This must be outside of class
void IRAM_ATTR joystick2sw_isr() {
  // The pin is an input, with the internal pullup holding
  // the pin state high. When the switch is pressed, the
  // pin is taken to ground (hence falling).

  // The pin is monitored by an interrupt which looks for
  // a falling pulse. When a fall is detected, the ISR
  // sets the switch state by using the pointer to the
  // driverboard class.

  // NOTE: true means switch has been pressed
  // (not the logic state of the pin)
  driverboard->set_joystick2_swstate(true);
}


// --------------------------------------------------------
// DRIVER_BOARD CLASS
// --------------------------------------------------------
DRIVER_BOARD::DRIVER_BOARD() {
  // ControllerData
  // When class starts, the board file .json is handled
  // and pins assigned, intialised, set
  // that includes I2C pins
}


// --------------------------------------------------------
// START
// --------------------------------------------------------
void DRIVER_BOARD::start(long startposition) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  if (filesystemloaded == STATE_NOTLOADED) {
    drvbrd_print(T_ERROR);
    drvbrd_println(T_NOFILESYSTEM);
    reboot_esp32(ControllerData->get_rebootdelay(), false);
  }

  do {
    // set timersemaphore false when DRIVER_BOARD created
    portENTER_CRITICAL(&timerSemaphoreMux);
    timerSemaphore = false;
    portEXIT_CRITICAL(&timerSemaphoreMux);
    // set stepcount to 0 when DRIVER_BOARD created
    portENTER_CRITICAL(&stepcountMux);
    stepcount = 0;
    portEXIT_CRITICAL(&stepcountMux);
    // set halt_alert false when DRIVER_BOARD created
    portENTER_CRITICAL(&halt_alertMux);
    halt_alert = false;
    portEXIT_CRITICAL(&halt_alertMux);

    // returns CPU frequency in MHz as unsigned 8-bit
    _clock_frequency = ESP.getCpuFreqMHz();

    // Initialise all board pins
    // extern myfixedstepmode
    // extern mystepsperrev
    drvbrd_println("Init pins");
    _enablepin = ControllerData->get_brdenablepin();
    _dirpin = ControllerData->get_brddirpin();
    _steppin = ControllerData->get_brdsteppin();
    _brdinledpin = ControllerData->get_brdinledpin();
    _brdoutledpin = ControllerData->get_brdoutledpin();
    _ledmode = ControllerData->get_inoutled_mode();
    // get board pins
    for (int pinnum = 0; pinnum < 4; pinnum++) {
      _inputpins[pinnum] = ControllerData->get_brdboardpins(pinnum);
    }
    _brdhpswpin = ControllerData->get_brdhpswpin();

    // Echo Board Name and Driver Chip Name
    drvbrd_print(DrvBrdmsg);
    drvbrd_print(ControllerData->get_brdname());
    drvbrd_print(DrvChipmsg);
    drvbrd_println(ControllerData->get_brddrv());

    drvbrd_print("Enable pin: ");
    drvbrd_print(_enablepin);
    drvbrd_print(", Dir pin: ");
    drvbrd_print(_dirpin);
    drvbrd_print(", Step pin: ");
    drvbrd_print(_steppin);
    drvbrd_print(", InLED pin: ");
    drvbrd_print(_brdinledpin);
    drvbrd_print(", OutLED pin: ");
    drvbrd_println(_brdoutledpin);

    drvbrd_print("Board pin1: MS1-IN1: ");
    drvbrd_println(_inputpins[0]);
    drvbrd_print(", Board pin2: MS2-IN2: ");
    drvbrd_println(_inputpins[1]);
    drvbrd_print(", Board pin3: MS3-IN3: ");
    drvbrd_println(_inputpins[2]);
    drvbrd_print(", Board pin4: IN4: ");
    drvbrd_println(_inputpins[3]);


    // ---------------------------------
    // DRV8825
    // All boards using DRV8825 driver
    // ---------------------------------
#if ((FOCUSER == PRO2ESP32DRV8825) \
     || (FOCUSER == PRO2ESP32R3WEMOS) \
     || (FOCUSER == PRO2ESP32WEMOSDRV8825H) \
     || (FOCUSER == PRO2ESP32LOLINS2MINI) \
     || (FOCUSER == PRO2ESP32DIY38PDRV8825))
    // set board pins as output
    pinMode(_enablepin, OUTPUT);
    pinMode(_dirpin, OUTPUT);
    pinMode(_steppin, OUTPUT);
    // write enable and step pins to their default state
    digitalWrite(_enablepin, 1);
    digitalWrite(_steppin, 0);
    // Handle FixedStepMode for all DRV8825+FSM Boards
    // PRO2ESP32R3WEMOS,     PRO2ESP32WEMOSDRV8825H
    // PRO2ESP32LOLINS2MINI, PRO2ESP32DIY38PDRV8825
    // MS1, MS2, MS3 sets step mode
    if (myfixedstepmode != -1) {
      for (int pinnum = 0; pinnum < 4; pinnum++) {
        if (_inputpins[pinnum] != -1) {
          pinMode(_inputpins[pinnum], OUTPUT);
        }
      }
    }
    // restore step mode
    setstepmode(ControllerData->get_brdstepmode());
    // END OF DRV8825

    // ---------------------------------
    // HALF STEPPER BOARDS
    // L293DMINI, L298N, L9110S, ULN2003
    // ---------------------------------
#elif ((FOCUSER == PRO2ESP32ULN2003) \
       || (FOCUSER == PRO2ESP32L298N) \
       || (FOCUSER == PRO2ESP32L293DMINI) \
       || (FOCUSER == PRO2ESP32L9110S) \
       || (FOCUSER == PRO2ESP32DIY38PL298N) \
       || (FOCUSER == PRO2ESP32DIY38PULN2003))
    // set the Board Pins  IN1, IN2, IN3, IN4
    for (int i = 0; i < 4; i++) {
      pinMode(_inputpins[i], OUTPUT);
    }
    // protect myhstepper
    myhstepper = new HalfStepper(ControllerData->get_brdstepsperrev(), _inputpins[0], _inputpins[1], _inputpins[2], _inputpins[3]);  // ok
    setstepmode(ControllerData->get_brdstepmode());

// ---------------------------------
// Fixed Step Mode boards using other driver chips
// PRO2ESP32DIY38PCL42T, PRO2ESP32DIY38PST6128,
// PRO2ESP32CL42T,       PRO2ESP32ST6128
// ---------------------------------
#elif ((FOCUSER == PRO2ESP32DIY38PCL42T) \
       || (FOCUSER == PRO2ESP32DIY38PST6128) \
       || (FOCUSER == PRO2ESP32CL42T) \
       || (FOCUSER == PRO2ESP32ST6128))
    pinMode(_enablepin, OUTPUT);
    pinMode(_dirpin, OUTPUT);
    pinMode(_steppin, OUTPUT);
    digitalWrite(_enablepin, 1);
    digitalWrite(_steppin, 0);
    // restore step mode
    setstepmode(ControllerData->get_brdstepmode());
// #elif ((FOCUSER == PRO2ESP32DIY38PCL42T) || ...

// ---------------------------------
// TMC2209
// ---------------------------------
#elif ((FOCUSER == PRO2ESP32TMC2209) \
       || (FOCUSER == PRO2ESP32TMC2209P) \
       || (FOCUSER == PRO2ESP32TMC2209LGTM) \
       || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
    // init tmc2209
    pinMode(_enablepin, OUTPUT);
    pinMode(_dirpin, OUTPUT);
    pinMode(_steppin, OUTPUT);
    // high disables the driver chip
    digitalWrite(_enablepin, 1);
    digitalWrite(_steppin, 0);
    // set microsteps using register, not MS1. MS2
    // set step mode handled by init_tmc2209()
    init_tmc2209();
// #elif ((FOCUSER == PRO2ESP32TMC2209)

// ---------------------------------
// TMC2225
// ---------------------------------
#elif (FOCUSER == PRO2ESP32TMC2225)
    // init tmc2225
    pinMode(_enablepin, OUTPUT);
    pinMode(_dirpin, OUTPUT);
    pinMode(_steppin, OUTPUT);
    // high disables the driver chip
    digitalWrite(_enablepin, 1);
    digitalWrite(_steppin, 0);
    ;
    // set microsteps using registor, not MS1. MS2
    // set step mode handled by init_tmc2225
    init_tmc2225();
#endif  // #elif (FOCUSER == PRO2ESP32TMC2225)
  } while (0);
  drvbrd_println("OK");
}

// --------------------------------------------------------
// CLASS DESTRUCTOR
// --------------------------------------------------------
DRIVER_BOARD::~DRIVER_BOARD() {
// ALL HALF STEPPER BOARDS
#if ((FOCUSER == PRO2ESP32ULN2003) \
     || (FOCUSER == PRO2ESP32L298N) \
     || (FOCUSER == PRO2ESP32L293DMINI) \
     || (FOCUSER == PRO2ESP32L9110S) \
     || (FOCUSER == PRO2ESP32DIY38PL298N) \
     || (FOCUSER == PRO2ESP32DIY38PULN2003))
  delete myhstepper;
#endif
}


// --------------------------------------------------------
// INITIALISE HOME POSITION SWITCH
// if( driverboard->init_hpsw() == true)
// If BRD HPSW Pin = -1 then HPSW not supported - return false
// If BRD HPSW Pin != -1, HPSW En = 0; initialise HPSWPin
// If BRD HPSW Pin != -1, HPSW En = 1; initialise HPSWPin
// --------------------------------------------------------
bool DRIVER_BOARD::init_hpsw(void) {
  // Check if this board supports HPSW option
  // All Rev2+ boards support HPSW
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  if (_brdhpswpin == -1) {
    drvbrd_println(T_NOTSUPPORTED);
    // all DIY, BRKOUT and GPIO boards
    return false;
  }

  if (ControllerData->get_hpswitch_enable() == STATE_DISABLED) {
    drvbrd_println(T_DISABLED);
    return false;
  } else {
    drvbrd_println(T_ENABLED);
  }

  bool state = false;

  // BRD supports a HPSW, initialise the HPSW Pin
  // tmc2209 stall guard etc is a special case
  // BoardID         is runtime of FOCUSER
  // mystepsperrev   is STEPSPERREVOLUTION
  // myfixedstepmode is FIXEDSTEPMODE
  if ((BoardID == PRO2ESP32TMC2209)
      || (BoardID == PRO2ESP32TMC2209P)
      || (BoardID == PRO2ESP32TMC2209LGTM)
      || (BoardID == PRO2ESP32TMC2209XIAOC3)) {
    state = false;
    // determe what the hpsw setting is,
    // stall guard, physical switch or none
    tmc2209stallguard sgstate = ControllerData->get_stallguard_state();
    switch (sgstate) {
      case Use_Stallguard:
        // StallGuard4 threshold [0... 255] level for stall detection.
        // It compensates for motor specific characteristics and
        // controls sensitivity. A higher value gives a higher
        // sensitivity. A higher value makes StallGuard4 more
        // sensitive and requires less torque to  indicate a stall.
        // The double of this value is compared to SG_RESULT.
        // The stall output becomes active if SG_RESULT falls below
        // this value.
        drvbrd_println(T_Use_Stallguard);
        // initialize the pin
        pinMode(_brdhpswpin, INPUT_PULLUP);
        // All TMC2209/TMC2225 boards
        // protect mytmcstepper
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
        mytmcstepper->SGTHRS(ControllerData->get_stallguard_value());
#endif
        state = true;
        break;

      case Use_Physical_Switch:
        // if using a physical switch then hpsw in
        // controller data must also be enabled
        drvbrd_println(T_Use_Physical_Switch);
        // initialize the pin
        pinMode(_brdhpswpin, INPUT_PULLUP);
        // All TMC2209 boards
        // protect mytmcstepper, stall guard threshold
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
        mytmcstepper->SGTHRS(0);
#endif
        state = true;
        break;

      case Use_None:
        // All TMC2209 boards
        // protect mytmcstepper, stall guard threshold
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
        mytmcstepper->SGTHRS(0);
#endif
        drvbrd_println(T_Use_None);
        state = true;
        break;
    }  // end switch
    return state;
  }  // end if

  // for all other boards, initialize the HPSW pin
  if (ControllerData->get_hpswitch_enable() == STATE_ENABLED) {
    pinMode(_brdhpswpin, INPUT_PULLUP);
    return true;
  }
  return false;
}


// --------------------------------------------------------
// INITIALISE TMC2209 STEPPER DRIVER
// driverboard->init_tmc2209()
// All references to "mytmcstepper" must be protected
// because it is only "loaded" if boards are defined,
// which means if not defined, references will generate
// errors.
// --------------------------------------------------------
void DRIVER_BOARD::init_tmc2209(void) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  // protect calls to mytmcstepper
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))

  // PRO2ESP32TMC2209LGTM PRO2ESP32TMC2209XIAOC3 
  // use different serial port pins for these boards
#if ((FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
  drvbrd_println("create instance of TMC2209Stepper");
  mytmcstepper = new TMC2209Stepper(&SERIAL_PORT2, R_SENSE, DRIVER_ADDRESSLGTM);
  drvbrd_println("OK");
  drvbrd_println("Start Serial2");
  Serial2.begin(TMC2209SPEED, SERIAL_8N1, LGTM_SW_RX, LGTM_SW_TX);
  bootmsg_println("OK");
#elif ((FOCUSER == PRO2ESP32TMC2209) \
       || (FOCUSER == PRO2ESP32TMC2209P))
  // Specify Serial2 interface and chip address 
  // to the TMC22xx PCBs
  drvbrd_println("create instance of TMC2209Stepper");
  mytmcstepper = new TMC2209Stepper(&SERIAL_PORT2, R_SENSE, DRIVER_ADDRESS);  
  drvbrd_println("OK");
  drvbrd_println("Start Serial2");
  Serial2.begin(TMC2209SPEED);
  drvbrd_println("OK");
#endif  // #if ((FOCUSER == PRO2ESP32TMC2209LGTM) ... 

  // start driver
  drvbrd_println("Start TMC driver");
  mytmcstepper->begin();
  drvbrd_println("OK");

  // Use PDN/UART pin for communication
  drvbrd_println("Use PDN/UART pin for communication");
  mytmcstepper->pdn_disable(1);
  drvbrd_println("OK");

  // test if Serial port communication with TMC is working
  drvbrd_print("IOIN(): ");
  uint32_t text = mytmcstepper->IOIN();
  drvbrd_println(text);
  uint32_t status = mytmcstepper->test_connection();
  drvbrd_print("TMC Stepper Connection ");
  if  (status == 0) {
    drvbrd_println("OK");
  }
  else {
    drvbrd_println("ERROR");
    // cannot communicate with TMC via Serial port.
    // Choices are 
    //    Show error message then reboot
    //    ignore and continue
    drvbrd_println("ERROR: Serial2 connection to TMC failure.");

    //drvbrd_println("Rebooting");
    //reboot_esp32(2000, false);
    drvbrd_println("Continuing");  
  }

  // Adjust stepMode from the registers not MS1-MS2
  mytmcstepper->mstep_reg_select(1);

  // Adjust motor current from the registers
  mytmcstepper->I_scale_analog(0);

  // Comparator blank time select
  // use TMC22xx Calculations sheet to get these
  mytmcstepper->tbl(2);

  // set driver current mA
  mytmcstepper->rms_current(ControllerData->get_tmc2209current());

  // stall guard settings
  mytmcstepper->semin(0);

  // lower threshold velocity for switching on
  // smart energy CoolStep and StallGuard to
  // DIAG output, 20bit max
  mytmcstepper->TCOOLTHRS(0xFFFFF);

  // use TMC22xx Calculations sheet to get these
  mytmcstepper->hysteresis_end(0);

  // use TMC22xx Calculations sheet to get these
  mytmcstepper->hysteresis_start(0);

  // STEP MODE
  // from ControllerData->get_brdstepmode()
  int sm = ControllerData->get_brdstepmode();

  // handle full steps (full steps for tmc is 0 not 1)
  sm = (sm == STEP1) ? 0 : sm;
  drvbrd_print(T_STEPMODE);
  drvbrd_println(sm);

  // set microsteps to stepmode
  mytmcstepper->microsteps(sm);

  // v317, September 2025
  // Interpolation
  drvbrd_println(Interpolationmsg);
  if (ControllerData->get_tmcinterpolation_state() == true) {
    mytmcstepper->intpol(1);  // see CHOPCONF, intpol
    drvbrd_println(T_TRUE);
  } else {
    mytmcstepper->intpol(0);
    drvbrd_println(T_FALSE);
  }

  // 0: Driver disable; 2 ... 15: Duration of slow decay phase
  // use TMC22xx Calculations sheet to get these
  mytmcstepper->toff(TOFF_VALUE);
#endif  // #if ((FOCUSER == PRO2ESP32TMC2209)
}


// --------------------------------------------------------
// INITIALISE TMC2225 STEPPER DRIVER
// driverboard->init_tmc2225()
// --------------------------------------------------------
void DRIVER_BOARD::init_tmc2225(void) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  // provide protection around mytmcstepper code
  // all tmc2225 boards
#if (FOCUSER == PRO2ESP32TMC2225)
  // specify Serial2 interface to TMCxxxx PCB
  mytmcstepper = new TMC2208Stepper(&SERIAL_PORT2, R_SENSE);
  Serial2.begin(TMC2225SPEED);

  // start driver
  mytmcstepper->begin();

  // use PDN/UART pin for communication
  mytmcstepper->pdn_disable(1);

  // test if Serial port communication is working
  drvbrd_print("IOIN(): ");
  uint32_t text = mytmcstepper->IOIN();
  drvbrd_println(text);

  uint32_t status = mytmcstepper->test_connection();
  drvbrd_print("TMC Stepper Connection ");
  if  (status == 0) {
    drvbrd_println("OK");
  }
  else {
    drvbrd_println("ERROR");
    // cannot communicate with TMC via Serial port.
    // Choices are 
    //    Show error message then reboot
    //    ignore and continue
    drvbrd_println("ERROR: Serial2 connection to TMC failure.");

    //drvbrd_println("Rebooting");
    //reboot_esp32(2000, false);
    drvbrd_println("Continuing");  
  }

  // Adjust stepMode from the registers not MS1-MS2
  mytmcstepper->mstep_reg_select(1);

  // Adjust current from the registers
  mytmcstepper->I_scale_analog(0);

  // set driver current [recommended NEMA = 400mA, set to 300mA]
  mytmcstepper->rms_current(ControllerData->get_tmc2225current());

  // use TMC22xx Calculations sheet to get these
  mytmcstepper->hysteresis_end(0);
  // use TMC22xx Calculations sheet to get these
  mytmcstepper->hysteresis_start(0);

  // STEP MODE
  // from ControllerData->get_brdstepmode()
  int sm = ControllerData->get_brdstepmode();

  // handle full steps (full steps for tmc is 0 not 1)
  sm = (sm == STEP1) ? 0 : sm;
  drvbrd_print(T_STEPMODE);
  drvbrd_println(sm);

  // set microsteps to stepmode
  mytmcstepper->microsteps(sm);

  // v317, September 2025
  // Interpolation
  drvbrd_println(Interpolationmsg);
  if (ControllerData->get_tmcinterpolation_state() == true) {
    mytmcstepper->intpol(1);  // see CHOPCONF, intpol
    drvbrd_println(T_TRUE);
  } else {
    mytmcstepper->intpol(0);
    drvbrd_println(T_FALSE);
  }

  // enable driver
  mytmcstepper->toff(2);
#endif  // #if (FOCUSER == PRO2ESP32TMC2225)
}

// --------------------------------------------------------
// CHECK HOME POSITION SWITCH
// if( driverboard->hpsw_alert() == true )
// --------------------------------------------------------
// check hpsw state
// physical switch or stall guard for tmc2209
// 1: physical switch uses internal pullup,
//    if hpsw is closed = low,
//    so invert state, to return high when
//    switch is closed.
//
// 2: tmc2209 stall guard
//    HIGH = activated
//    if stall guard high then stall guard
//    has been detected on DIAG pin
//
//    hps_alert must return high
//       if hpsw closed or
//       stall guard is activated
//    so return state (no invert needed).
// --------------------------------------------------------
bool DRIVER_BOARD::hpsw_alert(void) {
  // if moving out, return
  if (stepdir == moving_out) {
    return false;
  }

  // if hpsw is not enabled then return false
  if (ControllerData->get_hpswitch_enable() == STATE_DISABLED) {
    return false;
  } else {
    // hpsw is enabled
    // check TMC2209 boards
    if ((BoardID == PRO2ESP32TMC2209)
        || (BoardID == PRO2ESP32TMC2209P)
        || (BoardID == PRO2ESP32TMC2209LGTM)
        || (BoardID == PRO2ESP32TMC2209XIAOC3)) {
      // is a tmc2209 board
      // Diag > J18 TMC2209 > brdhpswpin D4 (input pullup)
      if (ControllerData->get_stallguard_state() == Use_Stallguard) {
        // diag pin = HIGH if stall guard found,
        // return high if DIAG asserted, low otherwise
        drvbrd_println(T_Use_Stallguard);
        return (bool)digitalRead(_brdhpswpin);
      } else if (ControllerData->get_stallguard_state() == Use_Physical_Switch) {
        drvbrd_println(T_Use_Physical_Switch);
        // Physical switch, if closed switch returns low,
        // so invert state on return
        return !((bool)digitalRead(_brdhpswpin));
      } else {
        // Use None
        drvbrd_println(T_Use_None);
        return false;
      }
    } else {
      // not a TMC2209 board, for all other boards check
      // the physical HOMEPOSITIONSWITCH. Switch uses
      // internal pullup, if hpsw closed State=low, so
      // invert state and return high when switch is closed
      return !((bool)digitalRead(_brdhpswpin));
    }
  }
}

// --------------------------------------------------------
// ENABLE MOTOR
// Must be done whenever the motor is required to step
// driverboard->enablemotor()
// For all driver boards that have an Enable pin
// --------------------------------------------------------
void DRIVER_BOARD::enablemotor(void) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  // All boards that have an enable pin
#if ((FOCUSER == PRO2ESP32DRV8825) \
     || (FOCUSER == PRO2ESP32CL42T) \
     || (FOCUSER == PRO2ESP32ST6128) \
     || (FOCUSER == PRO2ESP32R3WEMOS) \
     || (FOCUSER == PRO2ESP32WEMOSDRV8825H) \
     || (FOCUSER == PRO2ESP32LOLINS2MINI) \
     || (FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2225) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3) \
     || (FOCUSER == PRO2ESP32DIY38PDRV8825) \
     || (FOCUSER == PRO2ESP32DIY38PCL42T) \
     || (FOCUSER == PRO2ESP32DIY38PST6128))
  if (_enablepin != -1) {
    digitalWrite(_enablepin, 0);
    // boards require 1ms before stepping can occur
    delay(1);
  } else {
    drvbrd_println("DB:enablemotor: Error: Incorrect Driver Board");
    bool flag = false;
    for (int idx = 0; idx < MAXBOARDS; idx++) {
      if (_AllBoards[idx].id == BoardID) {
        drvbrd_println(_AllBoards[idx].name);
        flag = true;
        break;
      }
    }
    if (!flag) {
      drvbrd_print("ID: ");
      drvbrd_println(BoardID);
    }
  }
#endif
}

// --------------------------------------------------------
// RELEASE MOTOR
// Turns off coil power current to the motor.
// driverboard->releasemotor()
// --------------------------------------------------------
void DRIVER_BOARD::releasemotor(void) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  // all boards that have an enable pin
#if ((FOCUSER == PRO2ESP32DRV8825) \
     || (FOCUSER == PRO2ESP32CL42T) \
     || (FOCUSER == PRO2ESP32ST6128) \
     || (FOCUSER == PRO2ESP32R3WEMOS) \
     || (FOCUSER == PRO2ESP32WEMOSDRV8825H) \
     || (FOCUSER == PRO2ESP32LOLINS2MINI) \
     || (FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2225) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3) \
     || (FOCUSER == PRO2ESP32DIY38PDRV8825) \
     || (FOCUSER == PRO2ESP32DIY38PCL42T) \
     || (FOCUSER == PRO2ESP32DIY38PST6128))

  if (_enablepin != -1) {
    digitalWrite(_enablepin, 1);
  }
#else
  // the board has enable pin set to -1, disabled
  // which means the board does not use an enable pin
  // boards L298N, L9110S, L293DMINI, ULN2003
  digitalWrite(_inputpins[0], 0);
  digitalWrite(_inputpins[1], 0);
  digitalWrite(_inputpins[2], 0);
  digitalWrite(_inputpins[3], 0);
#endif
}

// --------------------------------------------------------
// INIT MOVE
// arg1 direction
// arg2 steps to move
// This enables the move timer and sets the leds for the required mode
// --------------------------------------------------------
void DRIVER_BOARD::initmove(bool mdir, long steps) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  stepdir = mdir;
  // make sure stepcount is 0 when DRIVER_BOARD created
  portENTER_CRITICAL(&stepcountMux);
  stepcount = steps;
  portEXIT_CRITICAL(&stepcountMux);

  enablemotor();

  portENTER_CRITICAL(&timerSemaphoreMux);
  timerSemaphore = false;
  portEXIT_CRITICAL(&timerSemaphoreMux);

  portENTER_CRITICAL(&halt_alertMux);
  halt_alert = false;
  portEXIT_CRITICAL(&halt_alertMux);

  drvbrd_print("drvbrd:initmove:dir=");
  if (stepdir == moving_in) {
    drvbrd_print(" in, steps=");
  } else {
    drvbrd_print(" Out, steps=");
  }
  drvbrd_println(steps);

  // read values which are subject to change by user
  _reverse = ControllerData->get_reverse_enable();
  _ledmode = ControllerData->get_inoutled_mode();
  _motorspeed = ControllerData->get_motorspeed();
  _sgval = ControllerData->get_stallguard_value();

  // if ledmode == ledmove then turn on leds now
  if (_ledmode == LEDMOVE) {
    (stepdir == moving_in) ? digitalWrite(_brdinledpin, 1) : digitalWrite(_brdoutledpin, 1);
  }

  // get current board speed delay value
  unsigned long curspd = ControllerData->get_brdmsdelay();

  // handle the board step delays for TMC22xx steppers differently
  if ((BoardID == PRO2ESP32TMC2209)
      || (BoardID == PRO2ESP32TMC2225)
      || (BoardID == PRO2ESP32TMC2209P)
      || (BoardID == PRO2ESP32TMC2209LGTM)
      || (BoardID == PRO2ESP32TMC2209XIAOC3)) {
    switch (ControllerData->get_brdstepmode()) {
      case STEP1:
        //curspd = curspd;
        break;
      case STEP2:
        curspd = curspd / 2;
        break;
      case STEP4:
        curspd = curspd / 4;
        break;
      case STEP8:
        curspd = curspd / 8;
        break;
      case STEP16:
        curspd = curspd / 16;
        break;
      case STEP32:
        curspd = curspd / 32;
        break;
      case STEP64:
        curspd = curspd / 64;
        break;
      case STEP128:
        curspd = curspd / 128;
        break;
      case STEP256:
        curspd = curspd / 256;
        break;
      default:
        curspd = curspd / 4;
        break;
    }
  }

  // drvbrd_print("MSDELAY=");
  // drvbrd_println(curspd);

  // for TMC2209 stall guard, setting varies with speed setting
  // so we need to adjust sgval for best results.
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
  if (ControllerData->get_stallguard_state() == Use_Stallguard) {
    switch (_motorspeed) {
      case 0:  // slow, 1/3rd the speed
        curspd *= 3;
        // no need to change stall guard
        break;
      case 1:  // med, 1/2 the speed
        curspd *= 2;
        _sgval = _sgval / 2;
        break;
      case 2:  // fast, 1/1 the speed
        // curspd obviously not needed
        // curspd *= 1;
        _sgval = _sgval / 6;
        break;
    }  // end switch
    // don't change the value in ControllerData:this is a speed calculation

    // protect
    mytmcstepper->SGTHRS(_sgval);
  }
#endif
  // Set move timer frequency 1MHz
  movetimer = timerBegin(1000000);
  // Check if timer begin was a success
  if (movetimer) {
    // handler name, address of function int handler
    dbgsrvr_println("move timer frequency set OK");
    timerAttachInterrupt(movetimer, &onTimer);

    // Set alarm to call onTimer function every interval value
    // curspd (value in microseconds). This will also start
    // the timer if parameters are correct
    timerAlarm(movetimer, curspd, true, 0);
  } else {
    dbgsrvr_println("Error timerBegin(). Move timer");
  }  // if (movetimer) {
}


// --------------------------------------------------------
// MOVE MOTOR ONE STEP
// arg1 byte direction
// arg2 bool update position when moving
// --------------------------------------------------------
void DRIVER_BOARD::movemotor(byte ddir, bool updatefpos) {
  // only ESP32 boards have in out leds
  stepdir = ddir;

  // Board Enable Pin
  // initmove() enables the board using enablemotor();

  // Basic assumption rule : If associated pin is -1 then cannot set

  // turn on leds
  if ((_leds_loaded == STATE_ENABLED) && (_ledmode == LEDPULSE)) {
    (stepdir == moving_in) ? digitalWrite(_brdinledpin, 1) : digitalWrite(_brdoutledpin, 1);
  }

  // all boards that have _enablepin, _dirpin, _steppin
  // all boards that have an enable pin
#if ((FOCUSER == PRO2ESP32DRV8825) \
     || (FOCUSER == PRO2ESP32CL42T) \
     || (FOCUSER == PRO2ESP32ST6128) \
     || (FOCUSER == PRO2ESP32R3WEMOS) \
     || (FOCUSER == PRO2ESP32WEMOSDRV8825H) \
     || (FOCUSER == PRO2ESP32LOLINS2MINI) \
     || (FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2225) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3) \
     || (FOCUSER == PRO2ESP32DIY38PDRV8825) \
     || (FOCUSER == PRO2ESP32DIY38PCL42T) \
     || (FOCUSER == PRO2ESP32DIY38PST6128))

  // SET DIRECTION OF MOVE
  if (_reverse) {
    digitalWrite(_dirpin, !stepdir);
  } else {
    digitalWrite(_dirpin, stepdir);
  }  // if (_reverse)

  // PULSE (STEP) MOTOR
  if (ControllerData->get_brdenablepin() != -1) {
    // step motor 1 step, turn Step pin ON
    digitalWrite(_steppin, 1);

    // Assume clock frequency is 240mHz
    // Delay of 2uS minimum delay for DRV8825 chip
    // There is nothing to be gained by setting to 0
    // or not using this for other Driver chips.
    asm1uS();
    asm1uS();
    asm1uS();
    asm1uS();
    asm1uS();
    asm1uS();  // 1uS (6 iterations of 40 nops = 240 nops
    asm1uS();
    asm1uS();
    asm1uS();
    asm1uS();
    asm1uS();
    asm1uS();  // 2uS

    // Step pin (OFF)
    digitalWrite(_steppin, 0);
  }
#endif

  // All Other Boards, L298N, L293DMINI, L9110S, ULN2003
#if ((FOCUSER == PRO2ESP32ULN2003) \
     || (FOCUSER == PRO2ESP32L298N) \
     || (FOCUSER == PRO2ESP32L293DMINI) \
     || (FOCUSER == PRO2ESP32L9110S) \
     || (FOCUSER == PRO2ESP32DIY38PL298N) \
     || (FOCUSER == PRO2ESP32DIY38PULN2003))
  if (stepdir == moving_in) {
    if (_reverse == STATE_ENABLED) {
      myhstepper->step(1);
    } else {
      myhstepper->step(-1);
    }
  } else {
    if (_reverse == STATE_ENABLED) {
      myhstepper->step(-1);
    } else {
      myhstepper->step(1);
    }
  }
  // delayMicroseconds(2);
  asm1uS();
  asm1uS();
  asm1uS();
  asm1uS();
  asm1uS();
  asm1uS();  // 1uS
#endif

  // turn off leds
  if ((_leds_loaded == STATE_ENABLED) && (_ledmode == LEDPULSE)) {
    (stepdir == moving_in) ? digitalWrite(_brdinledpin, 0) : digitalWrite(_brdoutledpin, 0);
  }

  // update position
  if (updatefpos) {
    (stepdir == moving_in) ? _focuserposition-- : _focuserposition++;
  }
}


// --------------------------------------------------------
// END MOVE
// when a move has completed [or halted], we need to
// detach/disable movetimer
// --------------------------------------------------------
void DRIVER_BOARD::end_move(void) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  // Stop and Free timer
  timerEnd(movetimer);
  movetimer = NULL;
}

// --------------------------------------------------------
// SET STEP MODE
// Set the physical pins (if not fixed step mode)
// Set the step mode from ControllerData->set_brdstepmode(xx);
// --------------------------------------------------------
void DRIVER_BOARD::setstepmode(int smode) {
  do {
    _stepmode = smode;

    // Fixed step mode, set by hardware jumpers
    int fsm = ControllerData->get_brdfixedstepmode();
    if (fsm != -1) {
      // stepmode is set in hardware jumpers,
      // cannot set by software
      // ignore request
      return;
    }

    // HALF STEPPERS, L298N, ULN2003
#if ((FOCUSER == PRO2ESP32ULN2003) \
     || (FOCUSER == PRO2ESP32L298N) \
     || (FOCUSER == PRO2ESP32L293DMINI) \
     || (FOCUSER == PRO2ESP32L9110S) \
     || (FOCUSER == PRO2ESP32DIY38PL298N) \
     || (FOCUSER == PRO2ESP32DIY38PULN2003))
    // myhstepper must be protected
    switch (_stepmode) {
      case STEP1:
        myhstepper->SetSteppingMode(SteppingMode::FULL);
        break;
      case STEP2:
        myhstepper->SetSteppingMode(SteppingMode::HALF);
        break;
      default:
        _stepmode = STEP1;
        myhstepper->SetSteppingMode(SteppingMode::FULL);
        break;
    }
    // save stepmode in cntlr_board.json
    ControllerData->set_brdstepmode(_stepmode);
#endif  // #if (DRVCHIP == ULN2003) || (DRVCHIP == L298N)

#if (FOCUSER == PRO2ESP32DRV8825)
    // 1-32 step mode DRV8825)
    switch (_stepmode) {
      case STEP1:
        digitalWrite(ControllerData->get_brdboardpins(0), 0);
        digitalWrite(ControllerData->get_brdboardpins(1), 0);
        digitalWrite(ControllerData->get_brdboardpins(2), 0);
        break;
      case STEP2:
        digitalWrite(ControllerData->get_brdboardpins(0), 1);
        digitalWrite(ControllerData->get_brdboardpins(1), 0);
        digitalWrite(ControllerData->get_brdboardpins(2), 0);
        break;
      case STEP4:
        digitalWrite(ControllerData->get_brdboardpins(0), 0);
        digitalWrite(ControllerData->get_brdboardpins(1), 1);
        digitalWrite(ControllerData->get_brdboardpins(2), 0);
        break;
      case STEP8:
        digitalWrite(ControllerData->get_brdboardpins(0), 1);
        digitalWrite(ControllerData->get_brdboardpins(1), 1);
        digitalWrite(ControllerData->get_brdboardpins(2), 0);
        break;
      case STEP16:
        digitalWrite(ControllerData->get_brdboardpins(0), 0);
        digitalWrite(ControllerData->get_brdboardpins(1), 0);
        digitalWrite(ControllerData->get_brdboardpins(2), 1);
        break;
      case STEP32:
        digitalWrite(ControllerData->get_brdboardpins(0), 1);
        digitalWrite(ControllerData->get_brdboardpins(1), 0);
        digitalWrite(ControllerData->get_brdboardpins(2), 1);
        break;
      default:
        digitalWrite(ControllerData->get_brdboardpins(0), 0);
        digitalWrite(ControllerData->get_brdboardpins(1), 0);
        digitalWrite(ControllerData->get_brdboardpins(2), 0);
        _stepmode = STEP1;
        break;
    }
    // update /cntlr_board.json
    ControllerData->set_brdstepmode(_stepmode);
#endif  // #if (FOCUSER == PRO2ESP32DRV8825)

    // 1-256 step modes
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2225) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
    // all tmc2209, tmc2225 boards
    RangeCheck(&_stepmode, STEP1, STEP256);
    ControllerData->set_brdstepmode(_stepmode);
    // handle full stepmode
    _stepmode = (_stepmode == STEP1) ? 0 : _stepmode;

    // tmc2209, tmc2225
    // protect tmcstepper
    // protect mytmcstepper
    mytmcstepper->microsteps(_stepmode);
    // controller uses 1 as full step mode
    if (_stepmode == 0) {
      _stepmode = STEP1;
    }
    // update /cntlr_board.json
    ControllerData->set_brdstepmode(_stepmode);
#endif  // #if ((FOCUSER == PRO2ESP32TMC2209)
  } while (0);
}


// --------------------------------------------------------
// GET DIRECTION OF MOVE
// --------------------------------------------------------
bool DRIVER_BOARD::getdirection(void) {
  return stepdir;
}


// --------------------------------------------------------
// GET POSITION
// --------------------------------------------------------
long DRIVER_BOARD::getposition(void) {
  return _focuserposition;
}


// --------------------------------------------------------
// SET POSITION
// --------------------------------------------------------
void DRIVER_BOARD::setposition(long newpos) {
  _focuserposition = newpos;
}


// --------------------------------------------------------
// SET LED STATE
// if( driverboard->set_leds(true) == true)
// return true if the led state was set correctly
// --------------------------------------------------------
bool DRIVER_BOARD::set_leds(bool state) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  if (state == true) {
    // check if already enabled
    if (_leds_loaded == STATE_LOADED) {
      return true;
    }
    // leds are not enabled, so enable them
    // check if they are permitted for this board
    if ((ControllerData->get_brdinledpin() == -1) || (ControllerData->get_brdoutledpin() == -1)) {
      // not permitted for this board
      drvbrd_println(T_ERROR);
      _leds_loaded = STATE_NOTLOADED;
      ControllerData->set_inoutled_enable(STATE_DISABLED);
      return false;
    }
    ControllerData->set_inoutled_enable(STATE_ENABLED);
    pinMode(ControllerData->get_brdinledpin(), OUTPUT);
    pinMode(ControllerData->get_brdoutledpin(), OUTPUT);
    _leds_loaded = STATE_LOADED;
    return true;
  } else {
    // state is false; disable leds
    // no need to check if it is already stopped/notenabled
    _leds_loaded = STATE_NOTLOADED;
    ControllerData->set_inoutled_enable(STATE_DISABLED);
    return true;
  }
  return _leds_loaded;
}


// --------------------------------------------------------------------
// ARE LEDS LOADED?
// --------------------------------------------------------------------
bool DRIVER_BOARD::get_leds_loaded(void) {
  return _leds_loaded;
}



// --------------------------------------------------------------------
// SET PUSHBUTTONS STATE
// if( driverboard->set_pushbuttons(bool) == true)
// return true if the pushbuttons state was set correctly
// --------------------------------------------------------------------
bool DRIVER_BOARD::set_pushbuttons(bool state) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  // check if they are permitted for this board
  if ((ControllerData->get_brdpb1pin() == -1) || (ControllerData->get_brdpb2pin() == -1)) {
    drvbrd_println(T_NOTSUPPORTED);
    ControllerData->set_pushbutton_enable(STATE_DISABLED);
    _pushbuttons_loaded = STATE_DISABLED;
    return STATE_DISABLED;
  }

  if (state == true) {
    // check if already enabled
    if (_pushbuttons_loaded == STATE_ENABLED) {
      return STATE_ENABLED;
    }

    // pushbuttons are not enabled
    // check if joystick1 is enabled
    if (_joystick1_loaded == STATE_LOADED) {
      drvbrd_println(T_ERRORJ1);
      _pushbuttons_loaded = STATE_NOTLOADED;
      ControllerData->set_pushbutton_enable(STATE_DISABLED);
      return STATE_DISABLED;
    }

    // check if joystick2 is enabled
    if (_joystick2_loaded == STATE_LOADED) {
      drvbrd_println(T_ERRORJ2);
      _pushbuttons_loaded = STATE_NOTLOADED;
      ControllerData->set_pushbutton_enable(STATE_DISABLED);
      return STATE_DISABLED;
    }
    // pushbuttons is permitted, enable pushbuttons
    drvbrd_println(T_OK);
    ControllerData->set_pushbutton_enable(STATE_ENABLED);
    pinMode(ControllerData->get_brdpb2pin(), INPUT);
    pinMode(ControllerData->get_brdpb1pin(), INPUT);
    _pushbuttons_loaded = STATE_LOADED;
  } else {
    // state = false;
    if (_pushbuttons_loaded == STATE_ENABLED) {
      // interrupts not used
    }

    // no need to check if it is already stopped/notenabled
    ControllerData->set_pushbutton_enable(STATE_DISABLED);
    _pushbuttons_loaded = STATE_NOTLOADED;
    drvbrd_println(T_DISABLED);
  }
  return _pushbuttons_loaded;
}


// --------------------------------------------------------------------
// IS PUSHBUTTONS LOADED
// if( driverboard->get_pushbuttons_loaded() == true)
// --------------------------------------------------------------------
bool DRIVER_BOARD::get_pushbuttons_loaded(void) {
  return _pushbuttons_loaded;
}


// --------------------------------------------------------------------
// UPDATE PUSHBUTTONS
// driverboard->update_pushbuttons()
// --------------------------------------------------------------------
void DRIVER_BOARD::update_pushbuttons(void) {
  if (_pushbuttons_loaded == true) {
    static long newpos;

    // PB are active high - pins are low by virtue of pull down resistors through J16 and J17 jumpers
    // read from the board pin number, and compare the return pin value - if 1 then button is pressed
    if (digitalRead(ControllerData->get_brdpb1pin()) == 1) {
      newpos = ftargetPosition - ControllerData->get_pushbutton_steps();
      newpos = (newpos < 0) ? 0 : newpos;
      ftargetPosition = newpos;
    }
    if (digitalRead(ControllerData->get_brdpb2pin()) == 1) {
      newpos = ftargetPosition + ControllerData->get_pushbutton_steps();
      // an unsigned long range is 0 to 4,294,967,295
      // when an unsigned long decrements from 0-1 it goes to largest +ve value, ie 4,294,967,295
      // which would in likely be much much greater than maxstep
      newpos = (newpos > ControllerData->get_maxstep()) ? ControllerData->get_maxstep() : newpos;
      ftargetPosition = newpos;
    }
  }
}


// --------------------------------------------------------------------
// SET JOYSTICK1 STATE
// if( driverboard->set_joystick1() == true)
// --------------------------------------------------------------------
bool DRIVER_BOARD::set_joystick1(bool state) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  // check if joystick1 is permitted for this board
  if ((ControllerData->get_brdpb1pin() == -1) || (ControllerData->get_brdpb2pin() == -1)) {
    drvbrd_println(T_NOTSUPPORTED);
    _joystick1_loaded = STATE_NOTLOADED;
    ControllerData->set_joystick1_enable(STATE_DISABLED);
    return STATE_DISABLED;
  }

  // permitted - check for clash with PB and J2
  // if this is SET TRUE
  if (state == true) {
    // check if already enabled
    if (_joystick1_loaded == STATE_LOADED) {
      return STATE_ENABLED;
    }

    // joystick1 is not enabled, check if push buttons is enabled
    if (_pushbuttons_loaded == STATE_LOADED) {
      drvbrd_println(T_ERRORPB);
      _joystick1_loaded = STATE_NOTLOADED;
      ControllerData->set_joystick1_enable(STATE_DISABLED);
      return STATE_DISABLED;
    }

    // check if joystick2 is enabled
    if (_joystick2_loaded == STATE_LOADED) {
      drvbrd_println(T_ERRORJ2);
      _joystick1_loaded = STATE_NOTLOADED;
      ControllerData->set_joystick1_enable(STATE_DISABLED);
      return STATE_DISABLED;
    }

    // pb and joy2 are not enabled, so try enable joy1
    // joystick1 is permitted
    // enable joystick1
    drvbrd_println(T_OK);
    // enable joystick1, joystick 1 does not use brdpb2pin
    pinMode(ControllerData->get_brdpb2pin(), INPUT);
    pinMode(ControllerData->get_brdpb1pin(), INPUT);
    ControllerData->set_joystick1_enable(STATE_ENABLED);
    _joystick1_loaded = STATE_LOADED;
  } else {
    // state is false
    drvbrd_println(T_DISABLED);
    // disable joystick1
    ControllerData->set_joystick1_enable(STATE_DISABLED);
    _joystick1_loaded = STATE_NOTLOADED;
  }
  return _joystick1_loaded;
}


// --------------------------------------------------------------------
// IS JOYSTICK1 LOADED?
// if ( driverboard->get_joystick1_loaded() == true)
// --------------------------------------------------------------------
bool DRIVER_BOARD::get_joystick1_loaded(void) {
  return _joystick1_loaded;
}


// --------------------------------------------------------------------
// UPDATE JOYSTICK1
// driverboard->update_joystick1()
// --------------------------------------------------------------------
void DRIVER_BOARD::update_joystick1(void) {
  if (_joystick1_loaded == STATE_LOADED) {
    static int joyval;
    static long newpos;

    joyval = analogRead(ControllerData->get_brdpb1pin());
    //drvbrd_print("j1 ");
    //drvbrd_println(joyval);
    if (joyval < (JZEROPOINT - JTHRESHOLD)) {
      newpos = ftargetPosition - 1;
      newpos = (newpos < 0) ? 0 : newpos;
      ftargetPosition = newpos;
      //drvbrd_print(T_IN);
      //drvbrd_println(joyval);
    } else if (joyval > (JZEROPOINT + JTHRESHOLD)) {
      newpos = ftargetPosition + 1;
      // an unsigned long range is 0 to 4,294,967,295
      // when an unsigned long decrements from 0-1 it goes to largest +ve value, ie 4,294,967,295
      // which would in likely be much much greater than maxstep
      newpos = (newpos > ControllerData->get_maxstep()) ? ControllerData->get_maxstep() : newpos;
      ftargetPosition = newpos;
      //drvbrd_print(T_OUT);
      //drvbrd_println(joyval);
    }
  }
}


// --------------------------------------------------------------------
// SET JOYSTICK2 ENABLED STATE
// if( driverboard->set_joystick2() == true)
// --------------------------------------------------------------------
bool DRIVER_BOARD::set_joystick2(bool state) {
  bootmsg_print("DRIVER_BOARD ");
  bootmsg_println(__func__);

  // check if joystick is permitted for this board
  if ((ControllerData->get_brdpb1pin() == -1) || (ControllerData->get_brdpb2pin() == -1)) {
    drvbrd_println(T_NOTSUPPORTED);
    _joystick2_loaded = STATE_NOTLOADED;
    ControllerData->set_joystick2_enable(STATE_DISABLED);
  }

  // permitted - check for clash with PB and J1
  // if this is SET TRUE
  if (state == true) {
    // check if already enabled
    if (_joystick2_loaded == STATE_LOADED) {
      return STATE_ENABLED;
    }

    // joystick2 is not enabled
    // check if push buttons is enabled
    if (_pushbuttons_loaded == STATE_LOADED) {
      drvbrd_println(T_ERRORPB);
      _joystick2_loaded = STATE_NOTLOADED;
      ControllerData->set_joystick2_enable(STATE_DISABLED);
      return STATE_DISABLED;
    }

    // check if joystick1 is enabled
    if (_joystick1_loaded == STATE_LOADED) {
      drvbrd_println(T_ERRORJ1);
      _joystick2_loaded = STATE_NOTLOADED;
      ControllerData->set_joystick2_enable(STATE_DISABLED);
      return STATE_DISABLED;
    }

    // joystick2 is permitted
    // enable joystick2
    drvbrd_println(T_ENABLED);
    ControllerData->set_joystick2_enable(STATE_ENABLED);
    _joystick2_swstate = STATE_DISABLED;
    pinMode(ControllerData->get_brdpb2pin(), INPUT);
    pinMode(ControllerData->get_brdpb1pin(), INPUT);
    // setup interrupt, falling edge, pin state = HIGH and falls to GND (0) when pressed
    attachInterrupt(ControllerData->get_brdpb2pin(), joystick2sw_isr, FALLING);
    _joystick2_loaded = STATE_LOADED;
  } else {
    // state is false
    drvbrd_println(T_DISABLED);
    // disable joystick2
    if (_joystick2_loaded == STATE_LOADED) {
      // detach interrupt for switch
      detachInterrupt(ControllerData->get_brdpb2pin());
    }
    _joystick2_swstate = STATE_DISABLED;
    _joystick2_loaded = STATE_NOTLOADED;
    ControllerData->set_joystick2_enable(STATE_DISABLED);
  }
  return _joystick2_loaded;
}


// --------------------------------------------------------------------
// IS JOYSTICK2 LOADED
// if( driverboard->get_joystick2_loaded() == true)
// --------------------------------------------------------------------
bool DRIVER_BOARD::get_joystick2_loaded(void) {
  return _joystick2_loaded;
}


// --------------------------------------------------------------------
// UPDATE JOYSTICK2
// driverboard->update_joystick2()
// --------------------------------------------------------------------
void DRIVER_BOARD::update_joystick2(void) {
  if (_joystick2_loaded == STATE_LOADED) {
    static int joyval;
    static long newpos;

    analogRead(ControllerData->get_brdpb1pin());
    //drvbrd_print("j2 ");
    //drvbrd_println(joyval);
    if (joyval < (JZEROPOINT - JTHRESHOLD)) {
      newpos = ftargetPosition - 1;
      newpos = (newpos < 0) ? 0 : newpos;
      ftargetPosition = newpos;
      //drvbrd_print(T_IN);
      //drvbrd_println(joyval);
    } else if (joyval > (JZEROPOINT + JTHRESHOLD)) {
      newpos = ftargetPosition + 1;
      // an unsigned long range is 0 to 4,294,967,295
      // when an unsigned long decrements from 0-1 it goes to largest +ve value, ie 4,294,967,295
      // which would in likely be much much greater than maxstep
      newpos = (newpos > ControllerData->get_maxstep()) ? ControllerData->get_maxstep() : newpos;
      ftargetPosition = newpos;
      //drvbrd_print(T_OUT);
      //drvbrd_println(joyval);
    }

    // handle switch
    if (_joystick2_swstate == STATE_ENABLED) {
      // switch is pressed

      // user defined code here to handle switch pressed down
      // could be a halt
      // could be a home
      // could be a preset
      // insert code here

      // OR

      // use driverboard->get_joystick2_swstate()

      // finally reset joystick switch state to allow more pushes
      _joystick2_swstate = STATE_DISABLED;
    }
  } else {
    // SET False
    // state is false
    //drvbrd_println(T_DISABLED);
    // disable joystick2
    if (_joystick2_loaded == STATE_LOADED) {
      // detach interrupt
      detachInterrupt(ControllerData->get_brdpb2pin());
    }
    _joystick2_swstate = STATE_DISABLED;
    _joystick2_loaded = STATE_NOTLOADED;
    ControllerData->set_joystick2_enable(STATE_DISABLED);
  }
}


// --------------------------------------------------------------------
// GET JOYSTICK2 SWSTATE
// returns true if the switch was pressed
// reading the switch state clears the switch state to false, allowing
// further button presses.
// --------------------------------------------------------------------
bool DRIVER_BOARD::get_joystick2_swstate(void) {
  bool _state = _joystick2_swstate;
  _joystick2_swstate = STATE_DISABLED;
  return _state;
}


// --------------------------------------------------------------------
// void driverboard->set_joystick2_swstate(bool);
// Used by the ISR routine to set the switch state
// --------------------------------------------------------------------
void DRIVER_BOARD::set_joystick2_swstate(bool state) {
  _joystick2_swstate = state;
  update_joystick2();
}


// --------------------------------------------------------
// GET STALL GUARD VALUE TMC2209
// --------------------------------------------------------
byte DRIVER_BOARD::getstallguardvalue(void) {
  // for all tmc2209 + legacy boards
  // protect mytmcstepper
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
  // read sgthreshold
  _sgval = mytmcstepper->SGTHRS();
  ControllerData->set_stallguard_value(_sgval);
#endif
  return _sgval;
}


// --------------------------------------------------------
// SET STALL GUARD VALUE TMC2209
// --------------------------------------------------------
void DRIVER_BOARD::setstallguardvalue(byte newval) {
  // for all tmc2209 + legacy boards
  // protect mytmcstepper
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
  // write sgthreshold
  mytmcstepper->SGTHRS(newval);
#endif
  _sgval = newval;
  ControllerData->set_stallguard_value(newval);
}


// --------------------------------------------------------
// SET TMC2209 CURRENT
// --------------------------------------------------------
void DRIVER_BOARD::settmc2209current(int newval) {
  ControllerData->set_tmc2209current(newval);
  // for all tmc2209 + legacy boards
  // protect mytmcstepper
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
  // Set driver current
  mytmcstepper->rms_current(ControllerData->get_tmc2209current());
#endif
}


// --------------------------------------------------------
// SET TMC2225 CURRENT
// --------------------------------------------------------
void DRIVER_BOARD::settmc2225current(int newval) {
  ControllerData->set_tmc2225current(newval);
  // for all tmc2235
#if (FOCUSER == PRO2ESP32TMC2225)
  // protection around mytmcstepper - it is not defined if not using tmc2209 or tmc2225
  // Set driver current
  mytmcstepper->rms_current(ControllerData->get_tmc2225current());
#endif
}


// --------------------------------------------------------
// SET TMC INTERPOLATION
// applies to all tmc chips
// must be 1 if tmc chip is needed to use 256 micro-stepping
// --------------------------------------------------------
void DRIVER_BOARD::setinterpolation(bool newval) {
  // tmc2209 tmx2225 + legacy boards
#if ((FOCUSER == PRO2ESP32TMC2209) \
     || (FOCUSER == PRO2ESP32TMC2225) \
     || (FOCUSER == PRO2ESP32TMC2209P) \
     || (FOCUSER == PRO2ESP32TMC2209LGTM) \
     || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
  if (newval) {
    mytmcstepper->intpol(1);
    drvbrd_println("DRIVER_BOARD::setinterpolation:1");
  } else {
    mytmcstepper->intpol(0);
    drvbrd_println("DRIVER_BOARD::setinterpolation:0");
  }
#endif
}

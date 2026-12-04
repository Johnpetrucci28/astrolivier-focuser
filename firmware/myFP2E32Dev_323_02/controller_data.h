// -------------------------------------------------------
// myFP2E32Dev FOCUSER CONFIGURATION CLASS DEFINITIONS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// controller_data.h
// -------------------------------------------------------
#include <Arduino.h>
#include "defines.h"
#include "boarddefs.h"
#include "config.h"


// -------------------------------------------------------
// METHODS NOT SUPPORTED BY MYFP2ESP32
// -------------------------------------------------------
// DelayedDisplayUpdate, JoggingState, JoggingDirection,
// StepperPower


// -------------------------------------------------------
// CONTROLLER_DATA CLASS
// -------------------------------------------------------
class CONTROLLER_DATA {
public:
  CONTROLLER_DATA(void);

  // attempt to load board config file [FOCUSER] immediately
  // after a firmware reprogram
  void Start(void);
  bool LoadConfiguration(void);
  bool LoadBoardConfig(String);

  void SetFocuser_Defaults(void);
  void SetBoard_flags(void);
  void SetFocuser_flags(void);

  // CREATE
  void CreateDefaultBoardData(void);
  // Create a board config from a json string - used by Management Server
  // DO NOT USE: TO BE DEPRECATED
  bool CreateBoardConfigfromjson(String);
  void CreateDefaultFocuserData(void);
  void CreateDefaultVariableData(void);

  // SAVE
  bool SaveConfiguration(long, byte);
  bool SaveNow(long, bool);
  bool SaveBoardConfiguration(void);
  bool SaveFocuserConfiguration(void);
  bool SaveVariableConfiguration(long, bool);

  // --------------------------------------
  // FOCUSER DATA METHODS
  // --------------------------------------
  long get_fposition(void);
  void set_fposition(long);
  long get_maxstep(void);
  void set_maxstep(long);
  long get_focuserpreset(byte);
  void set_focuserpreset(byte, long);
  byte get_focuserdirection(void);
  void set_focuserdirection(byte);

  // SERVERS AND SERVICES
  bool get_alpacasrvr_enable(void);
  void set_alpacasrvr_enable(bool);
  bool get_debugsrvr_enable(void);
  void set_debugsrvr_enable(bool);
  bool get_debugsrvr_out(void);  // Debug Server Output to Serial | Port
  void set_debugsrvr_out(bool);  // Debug Server Output to Serial | Port
  bool get_duckdns_enable(void);
  void set_duckdns_enable(bool);
  bool get_mngsrvr_enable(void);
  void set_mngsrvr_enable(bool);
  bool get_tcpipsrvr_enable(void);
  void set_tcpipsrvr_enable(bool);
  bool get_websrvr_enable(void);
  void set_websrvr_enable(bool);
  // SERVER PORTS
  unsigned long get_alpacasrvr_port(void);
  void set_alpacasrvr_port(unsigned long);
  unsigned long get_debugsrvr_port();
  void set_debugsrvr_port(unsigned long);
  unsigned long get_mngsrvr_port(void);
  void set_mngsrvr_port(unsigned long);
  unsigned long get_tcpipsrvr_port(void);
  void set_tcpipsrvr_port(unsigned long);
  unsigned long get_websrvr_port(void);
  void set_websrvr_port(unsigned long);

  // ALPACA
  bool get_alpaca_trace(void);
  void set_alpaca_trace(bool);

  // BACKLASH
  bool get_backlash_in_enable(void);
  void set_backlash_in_enable(bool);
  bool get_backlash_out_enable(void);
  void set_backlash_out_enable(bool);
  byte get_backlashsteps_in(void);
  void set_backlashsteps_in(byte);
  byte get_backlashsteps_out(void);
  void set_backlashsteps_out(byte);

  // COIL POWER
  bool get_coilpower_enable(void);
  void set_coilpower_enable(bool);

  // DELAY AFTER MOVE
  bool get_delayaftermove_enable(void);
  void set_delayaftermove_enable(bool);
  byte get_delayaftermove_time(void);
  void set_delayaftermove_time(byte);

  // DEVICE NAME
  String get_devicename(void);
  void set_devicename(String);

  // DISPLAY
  byte get_display_brightness(void);
  void set_display_brightness(byte);
  bool get_display_enable(void);
  void set_display_enable(bool);
  String get_display_pageoption(void);
  void set_display_pageoption(String);
  int get_display_pagetime(void);
  void set_display_pagetime(int);
  bool get_display_updateonmove(void);
  void set_display_updateonmove(bool);

  // DUCKDNS
  String get_duckdns_domain(void);
  void set_duckdns_domain(String);
  String get_duckdns_token(void);
  void set_duckdns_token(String);
  unsigned int get_duckdns_refreshtime(void);
  void set_duckdns_refreshtime(unsigned int);

  // HPSW
  bool get_hpswitch_enable(void);
  void set_hpswitch_enable(bool);

  // JOYSTICKS
  bool get_joystick1_enable(void);
  void set_joystick1_enable(bool);
  bool get_joystick2_enable(void);
  void set_joystick2_enable(bool);

  // LEDS
  bool get_inoutled_enable(void);
  void set_inoutled_enable(bool);
  bool get_inoutled_mode(void);
  void set_inoutled_mode(bool);

  // LOCK
  byte get_updatelock(void);
  void set_updatelock(byte);  

  // MDNS Name
  String get_mdnsname(void);
  void set_mdnsname(String);

  // MOTORSPEED
  byte get_motorspeed(void);
  void set_motorspeed(byte);

  // PARK
  bool get_park_enable(void);
  void set_park_enable(bool);
  int get_parktime(void);
  void set_parktime(int);

  // PUSHBUTTONS
  bool get_pushbutton_enable(void);
  void set_pushbutton_enable(bool);
  int get_pushbutton_steps(void);
  void set_pushbutton_steps(int);

  // REBOOT DELAY
  int get_rebootdelay(void);
  void set_rebootdelay(int);

  // REVERSE
  bool get_reverse_enable(void);
  void set_reverse_enable(bool);

  // STEPSIZE
  bool get_stepsize_enable(void);
  void set_stepsize_enable(bool);
  float get_stepsize(void);
  void set_stepsize(float);

  // TEMPERATURE PROBE
  bool get_tempprobe_enable(void);
  void set_tempprobe_enable(bool);
  bool get_tempmode(void);  // C or F
  void set_tempmode(bool);
  int get_tempcoefficient(void);
  void set_tempcoefficient(int);
  byte get_tempresolution(void);
  void set_tempresolution(byte);
  bool get_tcdirection(void);
  void set_tcdirection(bool);
  bool get_tempcomp_onload(void);
  void set_tempcomp_onload(bool);

  // TMC2209-2225 DRIVER CHIPS
  tmc2209stallguard get_stallguard_state(void);
  void set_stallguard_state(tmc2209stallguard);
  byte get_stallguard_value(void);
  void set_stallguard_value(byte);
  bool get_tmcinterpolation_state(void);
  void set_tmcinterpolation_state(bool);
  int get_tmc2209current(void);
  void set_tmc2209current(int);
  int get_tmc2225current(void);
  void set_tmc2225current(int);

  // WEB PAGE COLORS
  String get_titlecolor(void);
  void set_titlecolor(String);
  String get_subtitlecolor(void);
  void set_subtitlecolor(String);
  String get_headercolor(void);
  void set_headercolor(String);
  String get_textcolor(void);
  void set_textcolor(String);
  String get_backcolor(void);
  void set_backcolor(String);
  String get_footercolor(void);
  void set_footercolor(String);

  // COLOR SCHEME IN USE
  bool get_colschenable(void);
  void set_colschenable(bool);
  int get_colorscheme(void);
  void set_colorscheme(int);

  // display is a special case, it can be enabled, but the write to the display can be true or false so it has both an enable state and a status. We only need to have enable here, status is a runtime flag

  // --------------------------------------
  // BOARD METHODS
  // --------------------------------------
  // BOARD NAME
  String get_brdname(void);
  void set_brdname(String);
  // BOARD DRIVER CHIP
  String get_brddrv(void);
  void set_brddrv(String);
  // BOARD NUMBER
  int get_brdnum(void);
  void set_brdnum(int);
  // SDA, SCL
  void get_i2cpins(int *, int *);
  void set_i2cpins(int, int);
  // BOARD, STEPS PER MOTOR SHAFT REVOLUTION
  int get_brdstepsperrev(void);
  void set_brdstepsperrev(int);
  // FIXED STEP MODE
  int get_brdfixedstepmode(void);
  void set_brdfixedstepmode(int);
  // MAX STEP MODE FOR THIS BOARD
  int get_brdmaxstepmode(void);
  void set_brdmaxstepmode(int);
  // BOARD STEP MODE
  int get_brdstepmode(void);
  void set_brdstepmode(int);
  // DRIVER BOARD ENABLE PIN
  int get_brdenablepin(void);
  void set_brdenablepin(int);
  // DRIVER BOARD STEP PIN
  int get_brdsteppin(void);
  void set_brdsteppin(int);
  // DRIVER BOARD DIRECTION PIN
  int get_brddirpin(void);
  void set_brddirpin(int);
  // TEMP PROBE PIN
  int get_brdtemppin(void);
  void set_brdtemppin(int);
  // HPSW PIN
  int get_brdhpswpin(void);
  void set_brdhpswpin(int);
  // INLED PIN
  int get_brdinledpin(void);
  void set_brdinledpin(int);
  // OUTLED PIN
  int get_brdoutledpin(void);
  void set_brdoutledpin(int);
  // PUSH BUTTON 1 PIN
  int get_brdpb1pin(void);
  void set_brdpb1pin(int);
  // PUSH BUTTON 2 PIN
  int get_brdpb2pin(void);
  void set_brdpb2pin(int);
  // IR REMOTE PIN
  int get_brdirpin(void);
  void set_brdirpin(int);
  // BOARD PINS, MS1/MS2/MS3 OR IN1, IN2, IN3, IN4
  int get_brdboardpins(int);
  void set_brdboardpins(int);
  // MOTOR SPEED DELAY TIME
  unsigned long get_brdmsdelay(void);
  void set_brdmsdelay(unsigned long);
  bool checkbrdnumber_inuse(int);

private:
  // SAVE FOCUSER DATA UPDATE
  void StartDelayedUpdate(bool &, bool);
  void StartDelayedUpdate(byte &, byte);
  void StartDelayedUpdate(int &, int);
  void StartDelayedUpdate(unsigned int &, unsigned int);
  void StartDelayedUpdate(long &, long);
  void StartDelayedUpdate(unsigned long &, unsigned long);
  void StartDelayedUpdate(float &, float);
  void StartDelayedUpdate(tmc2209stallguard &, tmc2209stallguard);
  void StartDelayedUpdate(String &, String);
  // SAVE BOARD DATA UPDATE
  void StartBoardDelayedUpdate(unsigned long &, unsigned long);
  void StartBoardDelayedUpdate(float &, float);
  void StartBoardDelayedUpdate(byte &, byte);
  void StartBoardDelayedUpdate(int &, int);
  void StartBoardDelayedUpdate(String &, String);

  // CONTROLLER DATA FILES
  // Cntlr Board Data
  const String file_board_config = "/cntlr_board.json";
  // Cntlr Focuser Data
  const String file_focuser_config = "/cntlr_focuser.json";
  // Cntlr Position/Direction
  const String file_var_config = "/cntlr_var.json";


  // --------------------------------------
  // FOCUSER VAR DATA
  // --------------------------------------

  // LAST FOCUSER POSITION
  long fposition;
  // LAST FOCUSER MOVE DIRECTION
  byte focuserdirection;


  // --------------------------------------
  // FOCUSER PERSISTANT DATA
  // --------------------------------------
  // MAX STEPS
  long maxstep;
  // FOCUSER PRESETS, WINDOWS, IR-REMOTE CONTROLLER
  long focuserpreset[10];

  // Server Enable states checked at boot time, if enabled
  // is 1 then an attempt will be made to "start" and "run"

  // ALPACA
  bool alpacasrvr_enable;
  unsigned long alpacasrvr_port;
  bool alpaca_trace;

  // BACKLASH
  // if backlash enabled for IN movements (lower= -ve move)
  bool backlash_in_enable;
  // if backlash enabled for OUT movements (higher= +ve move)
  bool backlash_out_enable;
  // steps to apply for IN moves
  byte backlashsteps_in;
  // steps to apply for OUT moves
  byte backlashsteps_out;

  // COIL POWER
  // if 1, CP is enabled/ON. If 0 then CPr is off
  bool coilpower_enable;

  // DEBUG SERVER
  bool debugsrvr_enable;
  bool debugsrvr_out;  // port or serial
  unsigned long debugsrvr_port;

  // DELAY AFTER MOVE
  bool delayaftermove_enable;
  // number of milliseconds to wait after a move
  byte delayaftermove_time;

  // DEVICE NAME OF CONTROLLER
  String devicename;

  // DISPLAY
  bool display_enable;
  // length of time (seconds) a display page is shown for, 2-10
  int display_pagetime;
  // 0-255
  byte display_brightness;
  // which display pages to show/hide
  String display_pageoption;
  // update position on display when moving
  bool display_updateonmove;

  // DUCKDNS
  bool duckdns_enable;
  unsigned int duckdns_refreshtime;  // default 60s
  String duckdns_domain;
  String duckdns_token;

  // HOME POSITION SWITCH HPSW
  bool hpswitch_enable;

  // INFRA-RED REMOTE
  //bool irremote_enable;

  // JOYSTICKS
  bool joystick1_enable;
  bool joystick2_enable;

  // LEDS
  // if 1, in-out leds are enabled
  // [only if board supports them]
  bool inoutled_enable;
  // 0=blink every stepper pulse,
  // 1=stay on whilst motor moving
  bool inoutled_mode;

  // LOCK
  byte lockupdate;

  // MANAGEMENT SERVER
  bool mngsrvr_enable;
  unsigned long mngsrvr_port;

  // MDNS NAME
  String mdnsname;

  // MOTOR SPEED
  // speed of motor, slow, medium or fast
  byte motorspeed;

  // PARK
  bool park_enable;
  // time in seconds that elapses after the end of
  // a move, used to put the display to sleep
  int park_time;

  // PUSHBUTTONS
  bool pushbutton_enable;
  // for each button press, how many steps to move
  int pushbutton_steps;

  // REBOOT
  int rebootdelay;

  // REVERSE
  // if 1, motor direction is reversed
  bool reverse_enable;

  // STEPSIZE
  // if 1, controller returns step size
  bool stepsize_enable;
  // Default 50.0, Max 100.0, Min 0.0
  // Value is microns
  float stepsize;

  // TCPIP SERVER
  bool tcpipsrvr_enable;
  unsigned long tcpipsrvr_port;

  // TEMPERATURE
  bool tempprobe_enable;
  byte tempmode;        // Celcius=1, Fahrenheit=0
  int tempcoefficient;  // steps per degree
  byte tempresolution;  // 9 - 12
  // direction in which to apply temperature compensation
  byte tcdirection;
  // start tempcompensation when controller starts
  byte tempcomp_onload;

  // TMC2209/2225 CHIP SETTINGS
  // see defines/tmcstepper_defines.h
  bool interpolation_state;  // default enabled
  tmc2209stallguard stallguard_state;
  // stall guard TMC2209 only, defined in boardefs.h,
  byte stallguard_value;  // default 100
  int tmc2209current;     // default 600mA
  int tmc2225current;     // default 300mA

  // WEB PAGE COLORS
  String backcolor;
  String headercolor;
  String subtitlecolor;
  String textcolor;
  String titlecolor;
  String footercolor;

  // WEB PAGE COLOR SCHEME ENABLE + IN USE
  // Enable Color Schemes, reload last used CS on bootup
  bool cs_enable;
  int color_scheme;

  // WEB SERVER
  bool websrvr_enable;
  unsigned long websrvr_port;


  // --------------------------------------
  // BOARD CONFIGURATION DATA
  // --------------------------------------
  // Each board has a JSON file that defines
  // all the pins and board capability. Any
  // pin set to -1 is ignored.

  // Board files are in /data/boards folder
  // BoardID numbers are defined in boarddefs.h
  // and must be unique

  String brdname;         // Board Name, unique
  String brddrv;          // Driver chip
  int brdnum;             // Board number, unique
  int sdapin;             // I2C SDA pin
  int sclpin;             // I2C SCL pin
  int stepsperrev;        // # of steps-per-revolution (halfstepper brds)
  int fixedstepmode;      // true if stepmode is set by jumpers
  int maxstepmode;        // maximum step mode
  int stepmode;           // step mode setting
  int enablepin;          // enable
  int steppin;            // pulse to move stepper 1 pulse
  int dirpin;             // direction
  int temppin;            // temperature probe
  int hpswpin;            // home position switch
  int inledpin;           // led IN pin
  int outledpin;          // led OUT pin
  int pb1pin;             // push button 1
  int pb2pin;             // push button 2
  int irpin;              // infra-red remote
  int boardpins[4];       // driver board pins
  unsigned long msdelay;  // delay between motor steps (millseconds)
};

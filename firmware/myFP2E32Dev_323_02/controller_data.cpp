// -------------------------------------------------------
// myFP2E32Dev FOCUSER CONFIGURATION CLASS METHODS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// Default Configuration
// controller_data.cpp
// -------------------------------------------------------


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>
#include "config.h"
#include <ArduinoJson.h>
#include "FS.h"
#include <LittleFS.h>


// -------------------------------------------------------
// DEFAULT CONFIGURATION FILES
// -------------------------------------------------------
// Cntlr Focuser Data         cntlr_focuser.json
// Cntlr Position/Direction   cntlr_var.json
// Cntlr Board Data           cntlr_board.json


// --------------------------------------------------------
// DEBUGGING
// Uses bootmsg_print because nothing else is running
// bootmsg_print msgs are written to the Serial port
// --------------------------------------------------------


// -------------------------------------------------------
// CLASSES
// -------------------------------------------------------
#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

#include "driver_board.h"
extern DRIVER_BOARD *driverboard;

// FIRMWARE APP SETTINGS
#include "defines/app_defines.h"

// WEB PAGE COLORS
#include "defines/pagecolors_defines.h"

// TMC STEPPER SETTINGS
#include "defines/tmcstepper_defines.h"


// -------------------------------------------------------
// EXTERNS
// -------------------------------------------------------
extern char duckdnsdomain[];
extern char duckdnstoken[];

extern int _display_type;

// task timer
extern volatile int save_var_flag;
extern portMUX_TYPE varMux;
extern volatile int save_board_flag;
extern portMUX_TYPE boardMux;
extern volatile int save_focuser_flag;
extern portMUX_TYPE cntlrMux;
extern unsigned int display_maxcount;
extern portMUX_TYPE displaytimeMux;
extern unsigned int duckdns_maxcount;
extern portMUX_TYPE duckdnsTimeMux;


// -------------------------------------------------------
// CONTROLLER_DATA CLASS
// -------------------------------------------------------
CONTROLLER_DATA::CONTROLLER_DATA(void) {
}

// -------------------------------------------------------
// CONTROLLER_DATA CLASS
// Start
// -------------------------------------------------------
void CONTROLLER_DATA::Start(void) {
  // task timer not started yet, so this is safe
  save_var_flag = -1;
  save_board_flag = -1;
  save_focuser_flag = -1;

  bootmsg_print("CONTROLLER_DATA ");
  bootmsg_println(__func__);
  
  // mount LittleFS
  if (!LittleFS.begin()) {
    bootmsg_println(FormatFSmsg);
    LittleFS.format();
    if (!LittleFS.begin()) {
      // error
      bootmsg_println();
      bootmsg_println("-----------------------------");
      bootmsg_print(T_ERROR);
      bootmsg_println("Format LittleFS failed.");
      bootmsg_println("-----------------------------");
      reboot_esp32(2000, false);
    }
  }
  bootmsg_print("CD::");
  bootmsg_println("LittleFS Started");
  filesystemloaded = STATE_LOADED;

  bootmsg_print("CD::");
  bootmsg_println(">> LoadConfiguration");
  if (!LoadConfiguration()) {
    bootmsg_println("-----------------------------");
    bootmsg_print("CD::");
    bootmsg_println("ERROR LoadConfiguration Failed");
    bootmsg_println("-----------------------------");
    reboot_esp32(2000, false);
  } else {
    bootmsg_println(T_OK);
  }

  // Cache Project_Name, Author, Version here
  // char [] from String();
  bootmsg_print("CD::");
  bootmsg_println("Start:Cache Settings");
  String tmp;
  tmp = String(DEFAULT_PROJECTAUTHOR);
  tmp.toCharArray(Project_Author, tmp.length() + 1);
  tmp = String(DEFAULT_PROJECTNAME);
  tmp.toCharArray(Project_Name, tmp.length() + 1);
  tmp = String(DEFAULT_PROJECTVERSION);
  tmp.toCharArray(Project_Version, tmp.length() + 1);
}


// -------------------------------------------------------
// LOADS THE CONFIGURATION FILES (focuser, board, var)
// If configuration files are not found, or cannot be
// deserialised, then create Default Configurations
// for each
// -------------------------------------------------------
bool CONTROLLER_DATA::LoadConfiguration() {

  // LOAD CONFIGURATION DATA
  bootmsg_print(TUC_START);
  bootmsg_println("LoadConfiguration");

  // LOAD FOCUSER DATA
  // Check if there is a cntlr_focuser.json file
  if (LittleFS.exists(file_focuser_config) == FILE_NOTFOUND) {
    // cntlr_focuser.json not found, create a
    // default cntlr_focuser.json file
    bootmsg_print("CD::");
    bootmsg_println("ERROR cntlr_focuser.json not found");
    bootmsg_print("CD::");
    bootmsg_println(">> CreateDefaultFocuserData");
    CreateDefaultFocuserData();
  } else {
    // cntlr_focuser.json exists so open it
    bootmsg_print(Loadmsg);
    bootmsg_println(file_focuser_config);
    File cfile = LittleFS.open(file_focuser_config, "r");

    // Read cntlr_focuser.json file contents
    String cdata;
    cdata.reserve(FOCUSERDATASIZE);
    cdata = cfile.readString();
    cfile.close();

    bootmsg_print(Sizemsg);
    bootmsg_println(String(cdata.length()));

    // Allocate a temporary JsonDocument
    JsonDocument doc;
    // Deserialize the data
    DeserializationError error = deserializeJson(doc, cdata);
    if (error) {
      bootmsg_println(T_DESERIALISEERROR);
      CreateDefaultFocuserData();
    } else {
      bootmsg_println(T_OK);

      // MAXSTEP
      maxstep = doc["maxstep"];

      // PRESETS
      for (int i = 0; i < 10; i++) {
        focuserpreset[i] = doc["preset"][i];
      }

      // ALPACA SERVER
      alpacasrvr_enable = doc["alpaca_en"];
      alpacasrvr_port = doc["alpaca_port"];
      alpaca_trace = doc["alpaca_trace"];

      // BACKLASH
      backlash_in_enable = doc["blin_en"];
      backlashsteps_in = doc["blin_steps"];
      backlash_out_enable = doc["blout_en"];
      backlashsteps_out = doc["blout_steps"];

      // COIL POWER
      coilpower_enable = doc["cp_en"];

      // DEBUG SERVER
      debugsrvr_enable = doc["dbg_en"];
      debugsrvr_port = doc["dbg_port"];
      debugsrvr_out = doc["dbg_out"];

      // DELAY AFTER MOVE
      delayaftermove_enable = doc["dam-en"];
      delayaftermove_time = doc["dam_time"];

      // DEVICE NAME
      devicename = doc["devname"].as<const char *>();

      // DISPLAY
      display_enable = doc["d_en"];
      display_brightness = doc["d_br"];
      display_pageoption = doc["d_pgopt"].as<const char *>();
      display_pagetime = doc["d_pgtime"];
      display_updateonmove = doc["d_updmove"];

      // DUCKDNS
      duckdns_enable = doc["ddns_en"];
      duckdns_domain = doc["ddns_d"].as<const char *>();
      duckdns_refreshtime = doc["ddns_r"];
      duckdns_token = doc["ddns_t"].as<const char *>();

      // HPSW
      hpswitch_enable = doc["hpsw_en"];
      interpolation_state = doc["ipol_en"];
      stallguard_state = doc["stall_st"];
      stallguard_value = doc["stall_val"];
      tmc2209current = doc["tmc2209mA"];
      tmc2225current = doc["tmc2225mA"];

      // LEDS
      inoutled_enable = doc["led_en"];
      inoutled_mode = doc["led_mode"];

      // LOCK-UPDATE-FLAG
      lockupdate = doc["lockupd"];
      bootmsg_print("CD::locku = ");
      bootmsg_println(lockupdate);

      // JOYSTICKS
      joystick1_enable = doc["joy1_en"];
      joystick2_enable = doc["joy2_en"];

      // MANAGEMENT SERVER
      mngsrvr_enable = doc["mngt_en"];
      mngsrvr_port = doc["mngt_port"];

      // MDNS NAME
      mdnsname = doc["mdnsn"].as<const char *>();
      snprintf(MDNSName, sizeof(MDNSName), "%s%c", mdnsname, 0x00);

      // MOTORSPEED SLOW, MED, FAST
      motorspeed = doc["mspeed"];

      // PARK
      park_enable = doc["park_en"];
      park_time = doc["park_time"];

      // PUSHBUTTONS
      pushbutton_enable = doc["pb_en"];
      pushbutton_steps = doc["pb_steps"];

      // REBOOT DELAY
      rebootdelay = doc["bootdelay"];

      // REVERSE
      reverse_enable = doc["rdir_en"];

      // STEPSIZE, if 1, controller returns step size
      stepsize_enable = doc["ss_en"];
      // stepsize in microns. ie 7.2 - value * 10, so real
      // stepsize = stepsize / 10 (maxval = 25.6)
      stepsize = doc["ss_val"];

      // TEMPERATURE PROBE
      tempprobe_enable = doc["t_en"];
      // steps per degree temperature coefficient value
      tempcoefficient = doc["t_coe"];
      // temperature display mode, Celcius=1, Fahrenheit=0
      tempmode = doc["t_mod"];
      // 9 - 12
      tempresolution = doc["t_res"];
      tcdirection = doc["t_tcdir"];
      // temp comp load state
      tempcomp_onload = doc["tc_load"];

      // TCP/IP SERVER
      tcpipsrvr_enable = doc["tcp_en"];
      tcpipsrvr_port = doc["tcp_port"];

      // WEB PAGE COLORS
      titlecolor = doc["tcol"].as<const char *>();
      subtitlecolor = doc["scol"].as<const char *>();
      headercolor = doc["hcol"].as<const char *>();
      textcolor = doc["tcol"].as<const char *>();
      backcolor = doc["bcol"].as<const char *>();
      footercolor = doc["fcol"].as<const char *>();

      // WEB PAGE COLOR SCHEME ENABLE
      cs_enable = doc["csen"];
      // WEB PAGE COLOR SCHEME
      color_scheme = doc["colsch"];

      // WEB SERVER
      websrvr_enable = doc["ws_en"];
      websrvr_port = doc["ws_port"];
    }
  }

  // LOAD BOARD DATA
  // Check if there is a cntlr_board.json file
  if (LittleFS.exists(file_board_config) == FILE_NOTFOUND) {
    // cntlr_board.json not found so create one
    bootmsg_print("CD::");
    bootmsg_println("cntlr_board.json not found");
    bootmsg_println(">> CreateDefaultBoardData");
    CreateDefaultBoardData();
  } else {
    // cntlr_board.json exists so open it
    bootmsg_print("CD::");
    bootmsg_println("cntlr_board.json found");
    bootmsg_print(Loadmsg);
    bootmsg_println(file_board_config);

    File bfile = LittleFS.open(file_board_config, "r");
    if (!bfile) {
      bootmsg_println("Error: Opening cntlr_board.json");
    }

    bootmsg_println("cntlr_board.json open OK");
    // Read cntlr_board.json file contents
    String bdata;
    bdata.reserve(BOARDDATASIZE);
    bdata = bfile.readString();
    bfile.close();

    bootmsg_print(Sizemsg);
    bootmsg_println(String(bdata.length()));

    // Allocate a temporary JsonDocument
    JsonDocument doc_brd;

    // Deserialize cntlr_board.json
    DeserializationError error = deserializeJson(doc_brd, bdata);
    if (error) {
      // Deserialize failed, File corrupted?
      bootmsg_println(T_DESERIALISEERROR);
      CreateDefaultBoardData();
    } else {
      // Deserialization OK
      bootmsg_println(T_OK);
      // Set working vars from /data/boards/###.json document
      brdname = doc_brd["brdname"].as<const char *>();
      brddrv = doc_brd["brddrv"].as<const char *>();
      brdnum = doc_brd["brdnum"];
      sdapin = doc_brd["sdapin"];
      sclpin = doc_brd["sclpin"];
      stepsperrev = doc_brd["stepsrev"];
      fixedstepmode = doc_brd["fixedsmode"];
      maxstepmode = doc_brd["maxstepmode"];
      stepmode = doc_brd["stepmode"];
      enablepin = doc_brd["enpin"];
      steppin = doc_brd["steppin"];
      dirpin = doc_brd["dirpin"];
      temppin = doc_brd["temppin"];
      hpswpin = doc_brd["hpswpin"];
      inledpin = doc_brd["inledpin"];
      outledpin = doc_brd["outledpin"];
      pb1pin = doc_brd["pb1pin"];
      pb2pin = doc_brd["pb2pin"];
      irpin = doc_brd["irpin"];
      for (int i = 0; i < 4; i++) {
        boardpins[i] = doc_brd["brdpins"][i];
      }
      msdelay = doc_brd["msdelay"];
    }
  }

  // LOAD VAR DATA: POSITION, DIRECTION
  // must come after loading the board config
  // Check if cntlr_var.json exists
  if (LittleFS.exists(file_var_config) == FILE_NOTFOUND) {
    // cntlr_var.json not found so create one
    CreateDefaultVariableData();
  } else {
    // cntlr_var.json exists so open it
    bootmsg_print(Loadmsg);
    bootmsg_println(file_var_config);
    File vfile = LittleFS.open(file_var_config, "r");
    String vdata;
    vdata.reserve(BOARDVARDATASIZE);

    // read cntlr_var.json file contents
    vdata = vfile.readString();
    vfile.close();

    bootmsg_print(Sizemsg);
    bootmsg_println(String(vdata.length()));

    // Allocate a temporary JsonDocument
    JsonDocument doc_var;

    // Deserialize the data
    DeserializationError error = deserializeJson(doc_var, vdata);
    if (error) {
      // Deserialize failed, File corrupted?
      bootmsg_println(T_DESERIALISEERROR);
      CreateDefaultVariableData();
    } else {
      // Deserialization OK
      bootmsg_println(T_OK);
      // get last focuser position and last focuser move direction
      fposition = doc_var["fpos"];
      focuserdirection = doc_var["fdir"];
      if (_display_type == GRAPHIC_OLED12864) {
        // round position to fullstep motor position, holgers code
        // only applicable if using a GRAPHICS Display
        fposition = (fposition + stepmode / 2) / stepmode * stepmode;
      }
    }
  }
  return true;
}

// -------------------------------------------------------
// CHECK BOARD NUMBER IN USE
// -------------------------------------------------------
bool CONTROLLER_DATA::checkbrdnumber_inuse(int brdnum) {
  for (int idx = 0; idx < MAXBOARDS; idx++) {
    if (_AllBoards[idx].id == brdnum) {
      return true;
    }
  }
  return false;
}

// -------------------------------------------------------
// LOAD BOARD CONFIG DATA
// arg brdfile is path to /data/boards/xx.json file
// -------------------------------------------------------
bool CONTROLLER_DATA::LoadBoardConfig(String brdfile) {
  bootmsg_print(TUC_START);
  bootmsg_print("LoadBoardConfig: ");
  bootmsg_println(brdfile);

  // This is a ONE TIME ONLY
  // After a FileSystem upload, the board json file is
  // read and board settings are generated from the
  // board file AND from config.h
  File bfile = LittleFS.open(brdfile, "r");
  if (!bfile) {
    bootmsg_print(T_NOTFOUND);
    return false;
  }  // if (!bfile)
  else {
    // there is a /boards/xxx.json file
    // read file and deserialize
    String fdata;
    fdata.reserve(BOARDDATASIZE);
    fdata = bfile.readString();
    bfile.close();

    bootmsg_print("Board data: ");
    bootmsg_println(fdata);

    // Captured Board info from config.h
    // int BoardID = FOCUSER;
    // int mystepsperrev = STEPSPERREVOLUTION;
    // bool myfixedstepmode = FIXEDSTEPMODE;

    // Allocate a temporary JsonDocument
    JsonDocument doc_brd;

    // Deserialize the JSON document
    DeserializationError jerror = deserializeJson(doc_brd, fdata);
    if (jerror) {
      bootmsg_println(T_DESERIALISEERROR);
      return false;
    } else {
      bootmsg_println(T_OK);

      bootmsg_println("ControllerData: Read board config json file");

      brdname = doc_brd["brdname"].as<const char *>();
      // String brddrv holds name of driver chip "L298N".
      brddrv = doc_brd["brddrv"].as<const char *>();
      brdnum = doc_brd["brdnum"];
      sdapin = doc_brd["sdapin"];
      sclpin = doc_brd["sclpin"];

      bootmsg_print("Board Name : ");
      bootmsg_println(brdname);
      bootmsg_print("Board Driver : ");
      bootmsg_println(brddrv);
      bootmsg_print("Board Number : ");
      bootmsg_println(brdnum);

      // mystepsperrev is captured from config.h
      // over-ride doc_brd["stepsrev"]
      stepsperrev = mystepsperrev;

      // over-ride fixedstepmode
      // is possible that the board.json file has an
      // invalid value.

      // if this is a fixedstepmode board then override
      // fixedstepmode and also set stepmode to fsm value

      if (myfixedstepmode != -1) {
        fixedstepmode = myfixedstepmode;
        stepmode = fixedstepmode;
      } else {
        // all other boards, use brd.json values
        // doc_brd["fixedsmode"] should be -1
        // fixedstepmode = doc_brd["fixedsmode"];
        // hard code to -1
        fixedstepmode = -1;
        stepmode = doc_brd["stepmode"];
      }

      maxstepmode = doc_brd["maxstepmode"];

      bootmsg_print("Steps Per Revolution : ");
      bootmsg_println(stepsperrev);
      bootmsg_print("Fixed Step Mode : ");
      bootmsg_println(fixedstepmode);
      bootmsg_print("Step Mode : ");
      bootmsg_println(stepmode);
      bootmsg_print("Maxium Step Mode : ");
      bootmsg_println(maxstepmode);

      enablepin = doc_brd["enpin"];
      steppin = doc_brd["steppin"];
      dirpin = doc_brd["dirpin"];
      temppin = doc_brd["temppin"];
      hpswpin = doc_brd["hpswpin"];
      inledpin = doc_brd["inledpin"];
      outledpin = doc_brd["outledpin"];
      pb1pin = doc_brd["pb1pin"];
      pb2pin = doc_brd["pb2pin"];
      irpin = doc_brd["irpin"];
      for (int i = 0; i < 4; i++) {
        boardpins[i] = doc_brd["brdpins"][i];
      }
      msdelay = doc_brd["msdelay"];
      return true;
    }  // if (jerror) {
  }    // if (!bfile) {
  return false;
}


// -------------------------------------------------------
// SET FOCUSER SETTINGS TO DEFAULTS
// from tcpip_server.cpp case 42
// -------------------------------------------------------
void CONTROLLER_DATA::SetFocuser_Defaults(void) {
  bootmsg_print(TUC_START);
  bootmsg_println("SetFocuser_Defaults");

  // Delete existing config files
  if (LittleFS.exists(file_focuser_config)) {
    LittleFS.remove(file_focuser_config);
  }
  if (LittleFS.exists(file_board_config)) {
    LittleFS.remove(file_board_config);
  }
  if (LittleFS.exists(file_var_config)) {
    LittleFS.remove(file_var_config);
  }
  // Create new config files
  CreateDefaultBoardData();     // cntlr_board.json
  CreateDefaultFocuserData();   // cntlr_focuser.json
  CreateDefaultVariableData();  // cntlr_var.json
}


// -------------------------------------------------------
//
// -------------------------------------------------------
void CONTROLLER_DATA::SetBoard_flags(void) {
  portENTER_CRITICAL(&boardMux);
  save_board_flag = 0;
  portEXIT_CRITICAL(&boardMux);
}


// -------------------------------------------------------
//
// -------------------------------------------------------
void CONTROLLER_DATA::SetFocuser_flags(void) {
  portENTER_CRITICAL(&cntlrMux);
  save_focuser_flag = 0;
  portEXIT_CRITICAL(&cntlrMux);
}


// -------------------------------------------------------
// CREATE DEFAULT BOARD DATA SETTINGS
// All the hardware settings, pins etc that the
// driver board needs in handling the stepper motor
// -------------------------------------------------------
void CONTROLLER_DATA::CreateDefaultBoardData() {
  bootmsg_print(TUC_START);
  bootmsg_print("CreateDefaultBoardData ");
  bootmsg_println(file_board_config);

  // cntlr_board.json was not found

  // Create a new /cntlr_board.json file from a template file
  // /data/boards/xxx.json

  // Compile Time
  // CONTROLLERMODE
  // FOCUSER (int)
  // FIXEDSTEPMODE (int)
  // STEPSPERREVOLUTION (int)

  // Runtime
  // BoardID          << FOCUSER
  // myfixedstepmode  << FIXEDSTEPMODE
  // mystepsperrev    << STEPSPERREVOLUTION

  // Make path to the board file
  String brdfile = "/boards/" + String(BoardID) + ".json";

  bootmsg_print(Loadmsg);
  bootmsg_println(brdfile);
  if (LoadBoardConfig(brdfile) == false) {
    // a /boards/*.json config file was not found
    bootmsg_println(T_FILENOTFOUND);
    // Should never happen
    // board ID error, not a valid board
    bootmsg_print("CD::BoardID error: ");
    bootmsg_println(BoardID);
    bootmsg_println(Rebootmsg);
    // ERROR: ControllerData has not loaded!!!!!
    reboot_esp32(REBOOTDELAY, false);
  }

  // LoadBoardConfig loaded a brdfile OK
  // all values have been set.

  // Now save it as cntlr_board.json
  SaveBoardConfiguration();
}


// -------------------------------------------------------
// CREATE A BOARD CONFIGURATION FROM A JSON STRING ARG
// LEGACY ORPHANED CODE
// kept here in case I change my mind about something
// WARNING: DO NOT USE THIS
// -------------------------------------------------------
bool CONTROLLER_DATA::CreateBoardConfigfromjson(String jsonstr) {
  bootmsg_print(TUC_START);
  bootmsg_println(CreateBrdJson);

  // Allocate a temporary Json Document
  JsonDocument doc_brd;

  // Deserialize the JSON document
  DeserializationError jerror = deserializeJson(doc_brd, jsonstr);
  if (jerror) {
    bootmsg_println(T_DESERIALISEERROR);
    bootmsg_println(jsonstr);
    CreateDefaultBoardData();
    return false;
  } else {
    bootmsg_println(T_DESERIALISEOK);
    brdname = doc_brd["brdname"].as<const char *>();
    brddrv = doc_brd["brddrv"].as<const char *>();
    brdnum = doc_brd["brdnum"];
    sdapin = doc_brd["sdapin"];
    sclpin = doc_brd["sclpin"];
    stepsperrev = doc_brd["stepsrev"];
    fixedstepmode = doc_brd["fixedsmode"];
    maxstepmode = doc_brd["maxstepmode"];
    stepmode = doc_brd["stepmode"];
    enablepin = doc_brd["enpin"];
    steppin = doc_brd["steppin"];
    dirpin = doc_brd["dirpin"];
    temppin = doc_brd["temppin"];
    hpswpin = doc_brd["hpswpin"];
    inledpin = doc_brd["inledpin"];
    outledpin = doc_brd["outledpin"];
    pb1pin = doc_brd["pb1pin"];
    pb2pin = doc_brd["pb2pin"];
    irpin = doc_brd["irpin"];
    for (int i = 0; i < 4; i++) {
      boardpins[i] = doc_brd["brdpins"][i];
    }
    msdelay = doc_brd["msdelay"];

    SaveBoardConfiguration();
    return true;
  }
}

// -------------------------------------------------------
// CREATE DEFAULT FOCUSER PERSISTANT DATA Settings
// (when no config file exists eg; after an upload)
// Creates a default config setting file and saves it to LittleFS
// "Persistant" because these settings hold the focuser settings
// which do not change that often (or shouldn't)
// -------------------------------------------------------
void CONTROLLER_DATA::CreateDefaultFocuserData() {
  bootmsg_print(Createmsg);
  bootmsg_println(file_focuser_config);

  // Set the initial defaults for a controller
  maxstep = DEFAULTMAXSTEPS;

  for (int i = 0; i < 10; i++) {
    focuserpreset[i] = 0;
  }

  // ALPACA SERVICE
  alpacasrvr_enable = STATE_DISABLED;
  alpacasrvr_port = ALPACASERVERPORT;
  alpaca_trace = STATE_DISABLED;

  // BACKLASH
  backlash_in_enable = STATE_DISABLED;
  backlashsteps_in = 0;
  backlash_out_enable = STATE_DISABLED;
  backlashsteps_out = 0;

  // COIL POWER
  coilpower_enable = STATE_DISABLED;

  // DEBUG SERVER
  debugsrvr_enable = STATE_DISABLED;
  debugsrvr_port = DEBUGSERVERPORT;
  debugsrvr_out = DEBUGSERVEROUTPUTSERIAL;  // destination serial or port

  // DELAY AFTER MOVE
  delayaftermove_enable = STATE_DISABLED;
  delayaftermove_time = DEFAULTDELAYAFTERMOVETIME;

  // DEVICENAME
  devicename = String(DEFAULT_DEVICENAME);

  // DISPLAY
  display_enable = STATE_DISABLED;
  display_brightness = DISPLAYBRIGHTESS;
  display_pageoption = "11111111";
  display_pagetime = DISPLAYPAGETIMEMIN;
  display_updateonmove = STATE_ENABLED;

  // DUCKDNS from /defines/duckdns_defines.h
  duckdns_enable = STATE_DISABLED;
  duckdns_domain = String(duckdnsdomain);
  duckdns_refreshtime = DUCKDNS_REFRESHRATE;
  duckdns_token = String(duckdnstoken);

  // HPSW
  hpswitch_enable = STATE_DISABLED;

  // TMC Settings
  // see defines/tmcstepper_defines.h
  // tmc interpolation
  interpolation_state = STATE_ENABLED;
  // stall guard
  stallguard_state = Use_None;
  stallguard_value = STALL_VALUE;
  // tmc2209 and tmc2225
  tmc2209current = TMC2209CURRENT;
  tmc2225current = TMC2225CURRENT;

  // LEDs
  inoutled_enable = STATE_DISABLED;
  inoutled_mode = LEDPULSE;

  // lock-update-flag
  lockupdate = STATE_DISABLED;

  // JOYSTICKS
  joystick1_enable = STATE_DISABLED;
  joystick2_enable = STATE_DISABLED;

  // MANAGEMENT SERVER
  mngsrvr_enable = STATE_ENABLED;
  mngsrvr_port = MNGSERVERPORT;

  // MDNS NAME
  mdnsname = String(DEFAULT_MDNSNAME);

  // MOTORSPEED
  motorspeed = FAST;

  // PARK
  park_enable = STATE_DISABLED;
  park_time = DEFAULTPARKTIME;

  // PUSHBUTTONS
  pushbutton_enable = STATE_DISABLED;
  pushbutton_steps = PUSHBUTTON_STEPS;

  // REBOOT DELAY seconds
  rebootdelay = REBOOTDELAY;

  // REVERSE
  reverse_enable = STATE_DISABLED;

  // STEPSIZE
  stepsize_enable = STATE_DISABLED;
  stepsize = DEFAULTSTEPSIZE;

  // TEMPERATURE PROBE
  tempprobe_enable = STATE_DISABLED;
  tempcoefficient = 0;
  tempmode = CELSIUS;
  tempresolution = DEFAULTTEMPRESOLUTION;
  tcdirection = TC_DIRECTION_IN;
  tempcomp_onload = STATE_DISABLED;

  // TCP/IP SERVER
  tcpipsrvr_enable = STATE_ENABLED;
  tcpipsrvr_port = TCPIPSERVERPORT;

  // WEB PAGE COLORS
  titlecolor = DEFAULT_TITLECOLOR;
  subtitlecolor = DEFAULT_SUBTITLECOLOR;
  headercolor = DEFAULT_HEADERCOLOR;
  textcolor = DEFAULT_TEXTCOLOR;
  backcolor = DEFAULT_BACKCOLOR;
  footercolor = DEFAULT_FOOTERCOLOR;

  // WEB PAGE COLOR SCHEME ENABLE
  cs_enable = STATE_ENABLED;

  // WEB PAGE COLOR SCHEME IN USE
  color_scheme = 0;   // "/colors/colors1.json";

  // WEB SERVER
  websrvr_enable = STATE_DISABLED;
  websrvr_port = WEBSERVERPORT;

  SaveFocuserConfiguration();
}

// -------------------------------------------------------
// CREATE DEFAULT FOCUSER VARIABLE DATA
// Position and Direction
// Called "var" because these two settings are "variable"
// changing all the time
// -------------------------------------------------------
void CONTROLLER_DATA::CreateDefaultVariableData() {
  bootmsg_print(Createmsg);
  bootmsg_println(file_var_config);
  fposition = DEFAULTPOSITION;
  focuserdirection = moving_in;
  SaveVariableConfiguration(fposition, focuserdirection);
}


// -------------------------------------------------------
// SAVES THE CONFIGURATIONS TO FILES
// Called externally from loop() to save config
// files after time elapsed
// -------------------------------------------------------
bool CONTROLLER_DATA::SaveConfiguration(long currentPosition, byte DirOfTravel) {
  bool state = false;

  if (lockupdate == 1) {
    bootmsg_println("CD::Save abort:locku=1");
    return false;
  }

  // only if the focuser is not moving
  if (isMoving == true) {
    state = false;
    return state;
  }
  // not moving, safe to save files.

  // check if focuser position+direction has changed
  // since last save
  if (fposition != currentPosition || focuserdirection != DirOfTravel) {
    fposition = currentPosition;
    focuserdirection = DirOfTravel;
    // set flag to start 30s counter for saving var file
    portENTER_CRITICAL(&varMux);
    save_var_flag = 0;
    portEXIT_CRITICAL(&varMux);
  }

  // set save flags for var, focuser, board if these need to be saved
  int t_mux;

  // "var" settings for Position and Direction
  // check save_var_flag flag, if 1 then save file
  portENTER_CRITICAL(&varMux);
  t_mux = save_var_flag;
  portEXIT_CRITICAL(&varMux);
  if (t_mux == 1) {
    portENTER_CRITICAL(&varMux);
    save_var_flag = -1;
    portEXIT_CRITICAL(&varMux);
    bootmsg_print(T_UPDATING);
    bootmsg_println(file_var_config);
    if (ControllerData->SaveVariableConfiguration(fposition, focuserdirection) == false) {
      bootmsg_println(T_ERROR);
      state = false;
    } else {
      bootmsg_println(T_OK);
      state = true;
    }
  }

  // "focuser" settings check save_focuser_flag
  portENTER_CRITICAL(&cntlrMux);
  t_mux = save_focuser_flag;
  portEXIT_CRITICAL(&cntlrMux);
  if (t_mux == 1) {
    portENTER_CRITICAL(&cntlrMux);
    save_focuser_flag = -1;
    portEXIT_CRITICAL(&cntlrMux);
    bootmsg_print(T_UPDATING);
    bootmsg_println(file_focuser_config);
    if (ControllerData->SaveFocuserConfiguration() == false) {
      bootmsg_println(T_ERROR);
      state = false;
    } else {
      bootmsg_println(T_OK);
      state = true;
    }
  }

  // check board flag
  portENTER_CRITICAL(&boardMux);
  t_mux = save_board_flag;
  portEXIT_CRITICAL(&boardMux);
  if (t_mux == 1) {
    portENTER_CRITICAL(&boardMux);
    save_board_flag = -1;
    portEXIT_CRITICAL(&boardMux);
    bootmsg_print(T_UPDATING);
    bootmsg_println(file_board_config);
    if (ControllerData->SaveBoardConfiguration() == false) {
      bootmsg_println(T_ERROR);
      state = false;
    } else {
      bootmsg_println(T_OK);
      state = true;
    }
  }
  return state;
}

// -------------------------------------------------------
// SAVE CONFIGURATION FILES IMMEDIATELY
// (like in the case for pending reboot()
// -------------------------------------------------------
bool CONTROLLER_DATA::SaveNow(long focuser_position, bool focuser_direction) {
  SaveBoardConfiguration();
  SaveVariableConfiguration(focuser_position, focuser_direction);
  return SaveFocuserConfiguration();
}


// -------------------------------------------------------
// SAVE BOARD DATA TO FILE cntlr_board.json
// --------- ----------------------------------------------
bool CONTROLLER_DATA::SaveBoardConfiguration() {
  if (LittleFS.exists(file_board_config)) {
    LittleFS.remove(file_board_config);
  }
  // Open file for writing
  File bfile = LittleFS.open(file_board_config, "w");
  if (!bfile) {
    bootmsg_print("SaveBoardConfiguration: E writing ");
    bootmsg_println(file_board_config);
    return false;
  } else {
    JsonDocument doc_brd;
    // Set the board values in the document
    doc_brd["brdname"] = brdname;
    doc_brd["brddrv"] = brddrv;
    doc_brd["brdnum"] = brdnum;
    doc_brd["sdapin"] = sdapin;
    doc_brd["sclpin"] = sclpin;
    doc_brd["stepsrev"] = stepsperrev;
    doc_brd["fixedsmode"] = fixedstepmode;
    doc_brd["maxstepmode"] = maxstepmode;
    doc_brd["stepmode"] = stepmode;
    doc_brd["enpin"] = enablepin;
    doc_brd["steppin"] = steppin;
    doc_brd["dirpin"] = dirpin;
    doc_brd["temppin"] = temppin;
    doc_brd["hpswpin"] = hpswpin;
    doc_brd["inledpin"] = inledpin;
    doc_brd["outledpin"] = outledpin;
    doc_brd["pb1pin"] = pb1pin;
    doc_brd["pb2pin"] = pb2pin;
    doc_brd["irpin"] = irpin;
    for (int i = 0; i < 4; i++) {
      doc_brd["brdpins"][i] = boardpins[i];
    }
    doc_brd["msdelay"] = msdelay;

    // Serialize JSON to file
    if (serializeJson(doc_brd, bfile) == 0) {
      bootmsg_println("SaveBoardConfiguration: E Serialise");
      bfile.close();
      return false;
    } else {
      bfile.close();
    }
  }
  return true;
}

// -------------------------------------------------------
// SAVE FOCUSER PERSISTENT DATA
// to file cntlr_focuser.json
// Persistent: Data that must be retained across
// multiple boots
// -------------------------------------------------------
bool CONTROLLER_DATA::SaveFocuserConfiguration() {

  if (LittleFS.exists(file_focuser_config)) {
    LittleFS.remove(file_focuser_config);
  }

  // Open file for writing
  File file = LittleFS.open(file_focuser_config, "w");
  if (!file) {
    return false;
  }

  JsonDocument doc;

  // MAXSTEP
  doc["maxstep"] = maxstep;

  // FOCUSER PRESETS (10)
  for (int i = 0; i < 10; i++) {
    doc["preset"][i] = focuserpreset[i];
  };

  // ALPACA SERVER
  doc["alpaca_en"] = alpacasrvr_enable;
  doc["alpaca_port"] = alpacasrvr_port;
  doc["alpaca_trace"] = alpaca_trace;

  // BACKLASH
  doc["blin_en"] = backlash_in_enable;
  doc["blin_steps"] = backlashsteps_in;
  doc["blout_en"] = backlash_out_enable;
  doc["blout_steps"] = backlashsteps_out;

  // COIL POWER
  doc["cp_en"] = coilpower_enable;

  // DEBUG SERVER
  doc["dbg_en"] = debugsrvr_enable;
  doc["dbg_port"] = debugsrvr_port;
  doc["dbg_out"] = debugsrvr_out;

  // DELAY AFTER MOVE
  doc["dam_en"] = delayaftermove_enable;
  doc["dam_time"] = delayaftermove_time;

  // DEVICENAME
  doc["devname"] = devicename;

  // DISPLAY
  doc["d_en"] = display_enable;
  doc["d_br"] = display_brightness;
  doc["d_pgopt"] = display_pageoption;
  doc["d_pgtime"] = display_pagetime;
  doc["d_updmove"] = display_updateonmove;

  // DUCKDNS
  doc["ddns_en"] = duckdns_enable;
  doc["ddns_d"] = duckdns_domain;
  doc["ddns_r"] = duckdns_refreshtime;
  doc["ddns_t"] = duckdns_token;

  // HPSW
  doc["hpsw_en"] = hpswitch_enable;
  // tmc interpolation
  doc["ipol_en"] = interpolation_state;
  // stall guard
  doc["stall_st"] = stallguard_state;
  doc["stall_val"] = stallguard_value;
  // tmc currents
  doc["tmc2209mA"] = tmc2209current;
  doc["tmc2225mA"] = tmc2225current;

  // IR REMOTE
  //doc["irr_en"] = irremote_enable;

  // LEDS
  doc["led_en"] = inoutled_enable;
  doc["led_mode"] = inoutled_mode;

  // lock-update-flag
  doc["lockupd"] = lockupdate;

  // JOYSTICKS
  doc["joy1_en"] = joystick1_enable;
  doc["joy2_en"] = joystick2_enable;

  // MANAGEMENT SERVER
  doc["mngt_en"] = mngsrvr_enable;
  doc["mngt_port"] = mngsrvr_port;

  // MDNS NAME
  doc["mdnsn"] = mdnsname;

  // MOTORSPEED
  doc["mspeed"] = motorspeed;

  // PARK
  doc["park_en"] = park_enable;
  doc["park_time"] = park_time;

  // PUSHBUTTONS
  doc["pb_en"] = pushbutton_enable;
  doc["pb_steps"] = pushbutton_steps;

  // REBOOT DELAY
  doc["bootdelay"] = rebootdelay;

  // REVERSE
  doc["rdir_en"] = reverse_enable;

  // STEPSIZE
  doc["ss_en"] = stepsize_enable;
  doc["ss_val"] = stepsize;

  // TEMPERATURE PROBE
  doc["t_en"] = tempprobe_enable;
  doc["t_coe"] = tempcoefficient;
  doc["t_mod"] = tempmode;
  doc["t_res"] = tempresolution;
  doc["t_tcdir"] = tcdirection;
  doc["tc_load"] = tempcomp_onload;

  // TCP/IP SERVER
  doc["tcp_en"] = tcpipsrvr_enable;
  doc["tcp_port"] = tcpipsrvr_port;

  // WEB PAGE COLORS
  doc["tcol"] = titlecolor;
  doc["scol"] = subtitlecolor;
  doc["hcol"] = headercolor;
  doc["tcol"] = textcolor;
  doc["bcol"] = backcolor;
  doc["fcol"] = footercolor;

  // WEB SERVER
  doc["ws_en"] = websrvr_enable;
  doc["ws_port"] = websrvr_port;

  // WEB PAGE COLOR SCHEME
  doc["csen"] = cs_enable;
  doc["colsch"] = color_scheme;

  // Serialize JSON to file
  if (serializeJson(doc, file) == 0) {
    file.close();
    return false;
  } else {
    file.close();
    return true;
  }
}

// -------------------------------------------------------
// SAVE VARIABLE DATA
// position, dir travel to cntlr_var.json
// -------------------------------------------------------
bool CONTROLLER_DATA::SaveVariableConfiguration(long focuser_position, bool focuser_direction) {

  // Delete existing file
  if (LittleFS.exists(file_var_config)) {
    LittleFS.remove(file_var_config);
  }

  // Open file for writing
  File vfile = LittleFS.open(file_var_config, "w");
  if (!vfile) {
    return false;
  }

  // Allocate a temporary JsonDocument
  JsonDocument doc;

  // Set the values in the document
  fposition = focuser_position;
  focuserdirection = focuser_direction;

  // Set the values in the document
  doc["fpos"] = fposition;
  doc["fdir"] = focuserdirection;

  // save settings to file
  if (serializeJson(doc, vfile) == 0) {
    vfile.close();
    return false;
  } else {
    vfile.close();
    return true;
  }
  return false;
}


// -------------------------------------------------------
// FOCUSER DATA METHODS
// -------------------------------------------------------

// FOCUSER POSITION
long CONTROLLER_DATA::get_fposition() {
  return fposition;
}

void CONTROLLER_DATA::set_fposition(long newposition) {
  fposition = newposition;
  portENTER_CRITICAL(&varMux);
  save_var_flag = 0;
  portEXIT_CRITICAL(&varMux);
}

// FOCUSER DIRECTION
byte CONTROLLER_DATA::get_focuserdirection() {
  return focuserdirection;
}

void CONTROLLER_DATA::set_focuserdirection(byte newdir) {
  focuserdirection = newdir;
}

// MAXSTEPS
long CONTROLLER_DATA::get_maxstep() {
  return maxstep;
}

void CONTROLLER_DATA::set_maxstep(long newval) {
  StartDelayedUpdate(maxstep, newval);
}

// PRESETS
long CONTROLLER_DATA::get_focuserpreset(byte idx) {
  return focuserpreset[idx % 10];
}

void CONTROLLER_DATA::set_focuserpreset(byte idx, long pos) {
  StartDelayedUpdate(focuserpreset[idx % 10], pos);
}

// ASCOM ALPACA SERVER
bool CONTROLLER_DATA::get_alpacasrvr_enable(void) {
  return alpacasrvr_enable;
}

void CONTROLLER_DATA::set_alpacasrvr_enable(bool newstate) {
  StartDelayedUpdate(alpacasrvr_enable, newstate);
}

unsigned long CONTROLLER_DATA::get_alpacasrvr_port(void) {
  return alpacasrvr_port;
}

void CONTROLLER_DATA::set_alpacasrvr_port(unsigned long newport) {
  StartDelayedUpdate(alpacasrvr_port, newport);
}

bool CONTROLLER_DATA::get_alpaca_trace(void) {
  return alpaca_trace;
}

void CONTROLLER_DATA::set_alpaca_trace(bool newstate) {
  StartDelayedUpdate(alpaca_trace, newstate);
}

// BACKLASH
bool CONTROLLER_DATA::get_backlash_in_enable(void) {
  return backlash_in_enable;
  // apply backlash when moving in [0=!enabled, 1=enabled]
}

void CONTROLLER_DATA::set_backlash_in_enable(bool newstate) {
  StartDelayedUpdate(backlash_in_enable, newstate);
}

bool CONTROLLER_DATA::get_backlash_out_enable(void) {
  return backlash_out_enable;
}

void CONTROLLER_DATA::set_backlash_out_enable(bool newstate) {
  StartDelayedUpdate(backlash_out_enable, newstate);
}

byte CONTROLLER_DATA::get_backlashsteps_in(void) {
  return backlashsteps_in;
}

void CONTROLLER_DATA::set_backlashsteps_in(byte newval) {
  StartDelayedUpdate(backlashsteps_in, newval);
}

byte CONTROLLER_DATA::get_backlashsteps_out(void) {
  return backlashsteps_out;
}

void CONTROLLER_DATA::set_backlashsteps_out(byte newval) {
  StartDelayedUpdate(backlashsteps_out, newval);
}

// COILPOWER
bool CONTROLLER_DATA::get_coilpower_enable(void) {
  return coilpower_enable;
  // state of coil power, 0 = !enabled, 1= enabled
}

void CONTROLLER_DATA::set_coilpower_enable(bool newstate) {
  StartDelayedUpdate(coilpower_enable, newstate);
}

// DELAY AFTER MOVE
bool CONTROLLER_DATA::get_delayaftermove_enable(void) {
  return delayaftermove_enable;
}

void CONTROLLER_DATA::set_delayaftermove_enable(bool newstate) {
  StartDelayedUpdate(delayaftermove_enable, newstate);
}

byte CONTROLLER_DATA::get_delayaftermove_time(void) {
  return delayaftermove_time;
}

void CONTROLLER_DATA::set_delayaftermove_time(byte newtime) {
  StartDelayedUpdate(delayaftermove_time, newtime);
}

// DEBUG SERVER
bool CONTROLLER_DATA::get_debugsrvr_enable(void) {
  return debugsrvr_enable;
}

void CONTROLLER_DATA::set_debugsrvr_enable(bool newstate) {
  StartDelayedUpdate(debugsrvr_enable, newstate);
}

unsigned long CONTROLLER_DATA::get_debugsrvr_port() {
  return debugsrvr_port;
}

void CONTROLLER_DATA::set_debugsrvr_port(unsigned long newport) {
  StartDelayedUpdate(debugsrvr_port, newport);
}

bool CONTROLLER_DATA::get_debugsrvr_out() {
  return debugsrvr_out;
}

void CONTROLLER_DATA::set_debugsrvr_out(bool newout) {
  StartDelayedUpdate(debugsrvr_out, newout);
}

// DEVICENAME
String CONTROLLER_DATA::get_devicename(void) {
  return devicename;
}

void CONTROLLER_DATA::set_devicename(String newname) {
  StartDelayedUpdate(devicename, newname);
}

// DISPLAY
bool CONTROLLER_DATA::get_display_enable(void) {
  return display_enable;
}

void CONTROLLER_DATA::set_display_enable(bool newstate) {
  StartDelayedUpdate(display_enable, newstate);
}

byte CONTROLLER_DATA::get_display_brightness(void) {
  return display_brightness;
}

void CONTROLLER_DATA::set_display_brightness(byte newval) {
  StartDelayedUpdate(display_brightness, newval);
}

int CONTROLLER_DATA::get_display_pagetime(void) {
  return display_pagetime;
}

void CONTROLLER_DATA::set_display_pagetime(int newtime) {
  portENTER_CRITICAL(&displaytimeMux);
  display_maxcount = newtime * 10;
  portEXIT_CRITICAL(&displaytimeMux);
  StartDelayedUpdate(display_pagetime, newtime);
}

String CONTROLLER_DATA::get_display_pageoption(void) {
  String tmp = display_pageoption;
  while (tmp.length() < 8) {
    tmp = tmp + "0";
  }
  tmp = tmp + "";
  display_pageoption = tmp;
  return display_pageoption;
}

void CONTROLLER_DATA::set_display_pageoption(String newoption) {
  String tmp = newoption;
  while (tmp.length() < 8) {
    tmp = tmp + "0";
  }
  tmp = tmp + "";
  display_pageoption = tmp;
  StartDelayedUpdate(display_pageoption, newoption);
}

bool CONTROLLER_DATA::get_display_updateonmove(void) {
  return display_updateonmove;
}

void CONTROLLER_DATA::set_display_updateonmove(bool newstate) {
  StartDelayedUpdate(display_updateonmove, newstate);
}

// DUCKDNS
bool CONTROLLER_DATA::get_duckdns_enable(void) {
  return duckdns_enable;
}

void CONTROLLER_DATA::set_duckdns_enable(bool newstate) {
  StartDelayedUpdate(duckdns_enable, newstate);
}

String CONTROLLER_DATA::get_duckdns_domain(void) {
  return duckdns_domain;
}

void CONTROLLER_DATA::set_duckdns_domain(String newdomain) {
  StartDelayedUpdate(duckdns_domain, newdomain);
}

String CONTROLLER_DATA::get_duckdns_token(void) {
  return duckdns_token;
}

void CONTROLLER_DATA::set_duckdns_token(String newtoken) {
  StartDelayedUpdate(duckdns_token, newtoken);
}

unsigned int CONTROLLER_DATA::get_duckdns_refreshtime(void) {
  return duckdns_refreshtime;
}

void CONTROLLER_DATA::set_duckdns_refreshtime(unsigned int newtime) {
  portENTER_CRITICAL(&duckdnsTimeMux);
  duckdns_maxcount = newtime * 10;
  portEXIT_CRITICAL(&duckdnsTimeMux);
  StartDelayedUpdate(duckdns_refreshtime, newtime);
}

// HOME POSITION SWITCH
bool CONTROLLER_DATA::get_hpswitch_enable(void) {
  return hpswitch_enable;
}

void CONTROLLER_DATA::set_hpswitch_enable(bool newstate) {
  StartDelayedUpdate(hpswitch_enable, newstate);
}

// TMC Interpolation
bool CONTROLLER_DATA::get_tmcinterpolation_state(void) {
  return interpolation_state;
}

void CONTROLLER_DATA::set_tmcinterpolation_state(bool newstate) {
  StartDelayedUpdate(interpolation_state, newstate);
}

// JOYSTICKS
bool CONTROLLER_DATA::get_joystick1_enable(void) {
  return joystick1_enable;
}

void CONTROLLER_DATA::set_joystick1_enable(bool newstate) {
  StartDelayedUpdate(joystick1_enable, newstate);
}

bool CONTROLLER_DATA::get_joystick2_enable(void) {
  return joystick2_enable;
}

void CONTROLLER_DATA::set_joystick2_enable(bool newstate) {
  StartDelayedUpdate(joystick2_enable, newstate);
}

// LEDS
bool CONTROLLER_DATA::get_inoutled_enable(void) {
  return inoutled_enable;
}

void CONTROLLER_DATA::set_inoutled_enable(bool newstate) {
  StartDelayedUpdate(inoutled_enable, newstate);
}

bool CONTROLLER_DATA::get_inoutled_mode(void) {
  return inoutled_mode;
}

void CONTROLLER_DATA::set_inoutled_mode(bool newmode) {
  StartDelayedUpdate(inoutled_mode, newmode);
}

// UPDATE LOCK
byte CONTROLLER_DATA::get_updatelock() {
  return lockupdate;
}

void CONTROLLER_DATA::set_updatelock(byte newval) {
  StartDelayedUpdate(lockupdate, newval);
  if (newval == 1) {
    bootmsg_println("LockU: Config file locked");
    // Delete existing file
    bootmsg_println("LockU: Deleting cntlr_config.json");
    LittleFS.remove(file_focuser_config);
    // Delete existing file
    bootmsg_println("LockU: Deleting cntlr_board.json");
    LittleFS.remove(file_board_config);
    bootmsg_println("LockU: Upload new firmware now");
    bootmsg_println("LockU: then upload the sketch data files");
  }
}

// MANAGEMENT SERVER
bool CONTROLLER_DATA::get_mngsrvr_enable(void) {
  return mngsrvr_enable;
}

void CONTROLLER_DATA::set_mngsrvr_enable(bool newstate) {
  StartDelayedUpdate(mngsrvr_enable, newstate);
}

unsigned long CONTROLLER_DATA::get_mngsrvr_port(void) {
  return mngsrvr_port;
}

void CONTROLLER_DATA::set_mngsrvr_port(unsigned long newport) {
  StartDelayedUpdate(mngsrvr_port, newport);
}

// MDNS Name
String CONTROLLER_DATA::get_mdnsname(void) {
  return mdnsname;
}

void CONTROLLER_DATA::set_mdnsname(String newstr) {
  String sav = newstr.substring(0, 10);
  StartDelayedUpdate(mdnsname, sav);
  // update cached var
  snprintf(MDNSName, sizeof(MDNSName), "%s%c", sav, 0x00);
}

// MOTOR SPEED
byte CONTROLLER_DATA::get_motorspeed(void) {
  return motorspeed;
}

void CONTROLLER_DATA::set_motorspeed(byte newval) {
  StartDelayedUpdate(motorspeed, newval);
}

// PARK
bool CONTROLLER_DATA::get_park_enable(void) {
  return park_enable;
}

void CONTROLLER_DATA::set_park_enable(bool newstate) {
  StartDelayedUpdate(park_enable, newstate);
}

int CONTROLLER_DATA::get_parktime(void) {
  return park_time;
}

void CONTROLLER_DATA::set_parktime(int newtime) {
  StartDelayedUpdate(park_time, newtime);
}

// PUSH BUTTONS
bool CONTROLLER_DATA::get_pushbutton_enable(void) {
  return pushbutton_enable;
}

void CONTROLLER_DATA::set_pushbutton_enable(bool newstate) {
  StartDelayedUpdate(pushbutton_enable, newstate);
}

int CONTROLLER_DATA::get_pushbutton_steps(void) {
  return pushbutton_steps;
}

void CONTROLLER_DATA::set_pushbutton_steps(int newval) {
  StartDelayedUpdate(pushbutton_steps, newval);
}

// REVERSE
bool CONTROLLER_DATA::get_reverse_enable(void) {
  return reverse_enable;
  // state for reverse direction, 0 = !enabled, 1= enabled
}

void CONTROLLER_DATA::set_reverse_enable(bool newstate) {
  StartDelayedUpdate(reverse_enable, newstate);
}

// STEPMODE see


// STEPSIZE
bool CONTROLLER_DATA::get_stepsize_enable(void) {
  return stepsize_enable;
  // if 1, controller returns step size
}

void CONTROLLER_DATA::set_stepsize_enable(bool newstate) {
  StartDelayedUpdate(stepsize_enable, newstate);
}

float CONTROLLER_DATA::get_stepsize(void) {
  return stepsize;
  // this is the actual measured focuser stepsize in
  // microns and is reported to ASCOM, so must be valid.
  // the amount in microns that the focuser tube moves
  // in one step of the motor
}

void CONTROLLER_DATA::set_stepsize(float newval) {
  StartDelayedUpdate(stepsize, newval);
  // the step size in microns, ie 7.2 - value * 10, so
  // real stepsize = stepsize / 10 (maxval = 25.6)
}

// TCPIP SERVER
bool CONTROLLER_DATA::get_tcpipsrvr_enable(void) {
  return tcpipsrvr_enable;
}

void CONTROLLER_DATA::set_tcpipsrvr_enable(bool newstate) {
  StartDelayedUpdate(tcpipsrvr_enable, newstate);
}

unsigned long CONTROLLER_DATA::get_tcpipsrvr_port(void) {
  return tcpipsrvr_port;
}

void CONTROLLER_DATA::set_tcpipsrvr_port(unsigned long newport) {
  StartDelayedUpdate(tcpipsrvr_port, newport);
}

// TEMPERATURE
bool CONTROLLER_DATA::get_tempmode(void) {
  return tempmode;
  // temperature display mode, Celcius=1, Fahrenheit=0
}

void CONTROLLER_DATA::set_tempmode(bool newmode) {
  StartDelayedUpdate(tempmode, newmode);
  // temperature display mode, Celcius=1, Fahrenheit=0
}

bool CONTROLLER_DATA::get_tempprobe_enable(void) {
  return tempprobe_enable;
}

void CONTROLLER_DATA::set_tempprobe_enable(bool newstate) {
  StartDelayedUpdate(tempprobe_enable, newstate);
}

int CONTROLLER_DATA::get_tempcoefficient(void) {
  return tempcoefficient;
  // steps per degree temperature coefficient value
  // (maxval=256)
}

void CONTROLLER_DATA::set_tempcoefficient(int newval) {
  StartDelayedUpdate(tempcoefficient, newval);
  // steps per degree temperature coefficient value
  // (maxval=256)
}

byte CONTROLLER_DATA::get_tempresolution(void) {
  return tempresolution;
  // resolution of temperature measurement 9-12
}

void CONTROLLER_DATA::set_tempresolution(byte newval) {
  StartDelayedUpdate(tempresolution, newval);
}

bool CONTROLLER_DATA::get_tcdirection(void) {
  return tcdirection;
  // indicates the direction in which temperature
  // compensation is applied
}

void CONTROLLER_DATA::set_tcdirection(bool newdirection) {
  StartDelayedUpdate(tcdirection, newdirection);
}

bool CONTROLLER_DATA::get_tempcomp_onload(void) {
  return tempcomp_onload;
}

void CONTROLLER_DATA::set_tempcomp_onload(bool newstate) {
  StartDelayedUpdate(tempcomp_onload, newstate);
}

// TMC STEPPERS
tmc2209stallguard CONTROLLER_DATA::get_stallguard_state(void) {
  return stallguard_state;
}

void CONTROLLER_DATA::set_stallguard_state(tmc2209stallguard newstate) {
  StartDelayedUpdate(stallguard_state, newstate);
}

byte CONTROLLER_DATA::get_stallguard_value(void) {
  return stallguard_value;
}

void CONTROLLER_DATA::set_stallguard_value(byte newval) {
  StartDelayedUpdate(stallguard_value, newval);
}

int CONTROLLER_DATA::get_tmc2225current(void) {
  return tmc2225current;
}

void CONTROLLER_DATA::set_tmc2225current(int newval) {
  StartDelayedUpdate(tmc2225current, newval);
}

int CONTROLLER_DATA::get_tmc2209current(void) {
  return tmc2209current;
}

void CONTROLLER_DATA::set_tmc2209current(int newval) {
  StartDelayedUpdate(tmc2209current, newval);
}

// WEB SERVER
bool CONTROLLER_DATA::get_websrvr_enable(void) {
  return websrvr_enable;
}

void CONTROLLER_DATA::set_websrvr_enable(bool newstate) {
  StartDelayedUpdate(websrvr_enable, newstate);
}

unsigned long CONTROLLER_DATA::get_websrvr_port(void) {
  return websrvr_port;
}

void CONTROLLER_DATA::set_websrvr_port(unsigned long newport) {
  StartDelayedUpdate(websrvr_port, newport);
}

// WEB PAGE COLORS
String CONTROLLER_DATA::get_backcolor(void) {
  return backcolor;
}

void CONTROLLER_DATA::set_backcolor(String newcolor) {
  StartDelayedUpdate(backcolor, newcolor);
}

String CONTROLLER_DATA::get_textcolor(void) {
  return textcolor;
}

void CONTROLLER_DATA::set_textcolor(String newcolor) {
  StartDelayedUpdate(textcolor, newcolor);
}

String CONTROLLER_DATA::get_headercolor(void) {
  return headercolor;
}

void CONTROLLER_DATA::set_headercolor(String newcolor) {
  StartDelayedUpdate(headercolor, newcolor);
}

String CONTROLLER_DATA::get_titlecolor(void) {
  return titlecolor;
}

void CONTROLLER_DATA::set_titlecolor(String newcolor) {
  StartDelayedUpdate(titlecolor, newcolor);
}

String CONTROLLER_DATA::get_subtitlecolor(void) {
  return subtitlecolor;
}

void CONTROLLER_DATA::set_subtitlecolor(String newcolor) {
  StartDelayedUpdate(subtitlecolor, newcolor);
}

String CONTROLLER_DATA::get_footercolor() {
  return footercolor;
}

void CONTROLLER_DATA::set_footercolor(String newstr) {
  StartDelayedUpdate(footercolor, newstr);
}

// COLOR SCHEME ENABLE
bool CONTROLLER_DATA::get_colschenable() {
  return cs_enable;
}

void CONTROLLER_DATA::set_colschenable(bool newstate) {
  StartDelayedUpdate(cs_enable, newstate);
}

// COLOR SCHEME IN USE
int CONTROLLER_DATA::get_colorscheme() {
  return color_scheme;
}

void CONTROLLER_DATA::set_colorscheme(int newscheme) {
  StartDelayedUpdate(color_scheme, newscheme);
}

// reboot delay
int CONTROLLER_DATA::get_rebootdelay() {
  return rebootdelay;
}

void CONTROLLER_DATA::set_rebootdelay(int newvalue) {
  StartDelayedUpdate(rebootdelay, newvalue);
}


// -------------------------------------------------------
// DELAYED UPDATE METHODS
// which update the focuser setting with the
// new value, then sets a flag for when the
// data should be written to file
// -------------------------------------------------------

void CONTROLLER_DATA::StartDelayedUpdate(bool &org_data, bool new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetFocuser_flags();
  }
}

void CONTROLLER_DATA::StartDelayedUpdate(int &org_data, int new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetFocuser_flags();
  }
}

void CONTROLLER_DATA::StartDelayedUpdate(byte &org_data, byte new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetFocuser_flags();
  }
}

void CONTROLLER_DATA::StartDelayedUpdate(unsigned int &org_data, unsigned int new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetFocuser_flags();
  }
}

void CONTROLLER_DATA::StartDelayedUpdate(long &org_data, long new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetFocuser_flags();
  }
}

void CONTROLLER_DATA::StartDelayedUpdate(unsigned long &org_data, unsigned long new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetFocuser_flags();
  }
}

void CONTROLLER_DATA::StartDelayedUpdate(float &org_data, float new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetFocuser_flags();
  }
}

void CONTROLLER_DATA::StartDelayedUpdate(tmc2209stallguard &org_data, tmc2209stallguard new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetFocuser_flags();
  }
}

void CONTROLLER_DATA::StartDelayedUpdate(String &org_data, String new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetFocuser_flags();
  }
}

// -------------------------------------------------------
// BOARD DATA METHODS
// -------------------------------------------------------

// Board Name
String CONTROLLER_DATA::get_brdname(void) {
  return brdname;
}

void CONTROLLER_DATA::set_brdname(String newstr) {
  StartBoardDelayedUpdate(brdname, newstr);
}

// Board Driver
String CONTROLLER_DATA::get_brddrv(void) {
  return brddrv;
}

void CONTROLLER_DATA::set_brddrv(String newstr) {
  StartBoardDelayedUpdate(brddrv, newstr);
}

// Board Number
int CONTROLLER_DATA::get_brdnum(void) {
  return brdnum;
}

void CONTROLLER_DATA::set_brdnum(int newval) {
  StartBoardDelayedUpdate(brdnum, newval);
}

// I2C sda. scl pins
void CONTROLLER_DATA::get_i2cpins(int *sda, int *scl) {
  *sda = sdapin;
  *scl = sclpin;
}

// I2C sda. scl pins
void CONTROLLER_DATA::set_i2cpins(int sda, int scl) {
  StartBoardDelayedUpdate(sdapin, sda);
  StartBoardDelayedUpdate(sclpin, scl);
}

// board, steps per motor shaft revolution
int CONTROLLER_DATA::get_brdstepsperrev(void) {
  return stepsperrev;
}

void CONTROLLER_DATA::set_brdstepsperrev(int stepsrev) {
  StartBoardDelayedUpdate(stepsperrev, stepsrev);
}

// fixed step mode
int CONTROLLER_DATA::get_brdfixedstepmode(void) {
  return fixedstepmode;
}

void CONTROLLER_DATA::set_brdfixedstepmode(int newval) {
  StartBoardDelayedUpdate(fixedstepmode, newval);
}

// max step mode for this board
int CONTROLLER_DATA::get_brdmaxstepmode(void) {
  return maxstepmode;
}

void CONTROLLER_DATA::set_brdmaxstepmode(int newval) {
  StartBoardDelayedUpdate(maxstepmode, newval);
}

// board step mode
int CONTROLLER_DATA::get_brdstepmode(void) {
  return stepmode;
}

void CONTROLLER_DATA::set_brdstepmode(int newval) {
  StartBoardDelayedUpdate(stepmode, newval);
}

// driver board enable pin
int CONTROLLER_DATA::get_brdenablepin(void) {
  return enablepin;
}

void CONTROLLER_DATA::set_brdenablepin(int pinnum) {
  StartBoardDelayedUpdate(enablepin, pinnum);
}

// driver board step pin
int CONTROLLER_DATA::get_brdsteppin(void) {
  return steppin;
}

void CONTROLLER_DATA::set_brdsteppin(int pinnum) {
  StartBoardDelayedUpdate(steppin, pinnum);
}

// driver board direction pin
int CONTROLLER_DATA::get_brddirpin(void) {
  return dirpin;
}

void CONTROLLER_DATA::set_brddirpin(int pinnum) {
  StartBoardDelayedUpdate(dirpin, pinnum);
}

// temp probe pin
int CONTROLLER_DATA::get_brdtemppin(void) {
  return temppin;
}

void CONTROLLER_DATA::set_brdtemppin(int pinnum) {
  StartBoardDelayedUpdate(temppin, pinnum);
}

// hpsw pin
int CONTROLLER_DATA::get_brdhpswpin(void) {
  return hpswpin;
}

void CONTROLLER_DATA::set_brdhpswpin(int pinnum) {
  StartBoardDelayedUpdate(hpswpin, pinnum);
}

// inled pin
int CONTROLLER_DATA::get_brdinledpin(void) {
  return inledpin;
}

void CONTROLLER_DATA::set_brdinledpin(int pinnum) {
  StartBoardDelayedUpdate(inledpin, pinnum);
}

// outled pin
int CONTROLLER_DATA::get_brdoutledpin(void) {
  return outledpin;
}

void CONTROLLER_DATA::set_brdoutledpin(int pinnum) {
  StartBoardDelayedUpdate(outledpin, pinnum);
}

// push button 1 pin
int CONTROLLER_DATA::get_brdpb1pin(void) {
  return pb1pin;
}
void CONTROLLER_DATA::set_brdpb1pin(int newpin) {
  StartBoardDelayedUpdate(pb1pin, newpin);
}

// push button 2 pin
int CONTROLLER_DATA::get_brdpb2pin(void) {
  return pb2pin;
}

void CONTROLLER_DATA::set_brdpb2pin(int newpin) {
  StartBoardDelayedUpdate(pb2pin, newpin);
}

// ir remote pin
int CONTROLLER_DATA::get_brdirpin(void) {
  return irpin;
}

void CONTROLLER_DATA::set_brdirpin(int pinnum) {
  StartBoardDelayedUpdate(irpin, pinnum);
}

// boardpins MS1/MS2/MS3-IN1/IN2/IN3/IN4
int CONTROLLER_DATA::get_brdboardpins(int pinnum) {
  return boardpins[pinnum];
}

void CONTROLLER_DATA::set_brdboardpins(int pinnum) {
  StartBoardDelayedUpdate(boardpins[pinnum], pinnum);
}

// motor speed delay time
unsigned long CONTROLLER_DATA::get_brdmsdelay(void) {
  return msdelay;
}

void CONTROLLER_DATA::set_brdmsdelay(unsigned long newval) {
  StartBoardDelayedUpdate(msdelay, newval);
}


// -------------------------------------------------------
// BOARD DELAYED UPDATE
// -------------------------------------------------------
void CONTROLLER_DATA::StartBoardDelayedUpdate(int &org_data, int new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetBoard_flags();
  }
}

void CONTROLLER_DATA::StartBoardDelayedUpdate(unsigned long &org_data, unsigned long new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetBoard_flags();
  }
}

void CONTROLLER_DATA::StartBoardDelayedUpdate(byte &org_data, byte new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetBoard_flags();
  }
}

void CONTROLLER_DATA::StartBoardDelayedUpdate(String &org_data, String new_data) {
  if (org_data != new_data) {
    org_data = new_data;
    SetBoard_flags();
  }
}

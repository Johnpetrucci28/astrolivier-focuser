// -------------------------------------------------------
// myFP2E32Dev TCP/IP SERVER CLASS METHODS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// Default Configuration
// For ASCOM client via myFP2ESPASCOM driver
// For Windows and Linux applications
// For INDI clients via myFP2 INDI driver using TCP/IP (no serial support)
// tcpip_server.cpp
// -------------------------------------------------------


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>
#include <WiFiServer.h>
#include <NetworkClient.h>
#include <WiFi.h>
#include "FS.h"
#include <LittleFS.h>
#include "config.h"


// -------------------------------------------------------
// CAUTION: DO NOT ENABLE DEBUGGING INFORMATION
// To see debug messages
//    uncomment TCPIPSERVER_PRINT 1 below
//    reprogram controller
//    Enable and Start Debug Server
//    If output is to Port,
//        Use app myDebugLogger set to TCP/IP interface
//    If output is to Serial,
//        Use app myDebugLogger set to Serial interface
// -------------------------------------------------------
// Remove comment below to enable messages
//#define TCPIPSERVER_PRINT 1

#ifdef TCPIPSERVER_PRINT
#define tcpipsrvr_print(fmt) dbgsrvr_print(fmt)
#define tcpipsrvr_println(fmt) dbgsrvr_println(fmt)
#else
#define tcpipsrvr_print(fmt)
#define tcpipsrvr_println(fmt)
#endif


// -------------------------------------------------------
// EXTERNS
// -------------------------------------------------------
// ControllerData
#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

// Driver board
#include "driver_board.h"
extern DRIVER_BOARD *driverboard;

// Temperature probe
#include "temp_probe.h"
extern TEMP_PROBE *tempprobe;

// ALPACA server
#include "alpaca_server.h"
extern ALPACA_SERVER *alpacasrvr;

// MANAGEMENT server
#include "management_server.h"
extern MANAGEMENT_SERVER *mngsrvr;

// web server
#include "web_server.h"
extern WEB_SERVER *websrvr;

#include "tcpip_server.h"

// helpers for optional
extern bool display_on(void);
extern bool display_off(void);
extern void display_brightness(byte);

extern volatile unsigned int park_maxcount;
extern portMUX_TYPE parkMux;

extern volatile unsigned int display_maxcount;
extern portMUX_TYPE displaytimeMux;

extern DisplayStatus _display_screen_status;
extern int _display_type;


// -------------------------------------------------------
// CLASS: TCP/IP Server
// -------------------------------------------------------
TCPIP_SERVER::TCPIP_SERVER() {
}


// -------------------------------------------------------
// CREATE AND START THE TCP/IP SERVER
// -------------------------------------------------------
bool TCPIP_SERVER::start() {
  bootmsg_print("TCPIP_SERVER ");
  bootmsg_println(__func__);
  
  if (filesystemloaded == STATE_NOTLOADED) {
    tcpipsrvr_print(T_ERROR);
    tcpipsrvr_println(T_NOFILESYSTEM);
    reboot_esp32(2000, false);
  }

  // prevent any attempt to start if already started
  if (_loaded == STATE_LOADED) {
    tcpipsrvr_println(T_RUNNING);
    return true;
  }

  // if the server is not enabled then return
  if (ControllerData->get_tcpipsrvr_enable() == STATE_DISABLED) {
    tcpipsrvr_println(T_DISABLED);
    return false;
  }

  // clear lists for client connections
  tcpipsrvr_println("Clear connection table");
  for (int lp = 0; lp < MAXCONNECTIONS; lp++) {
    _myclientsfreeslot[lp] = false;
  }
  _totalclients = 0;

  // cache the presets
  tcpipsrvr_println("Cache presets");
  cachepresets();

  // check if server already created, if not, create one
  if (_loaded == STATE_NOTLOADED) {
    tcpipsrvr_println("Create new TCPIP Server");
    tcpipsrvr_print(Portmsg);
    tcpipsrvr_println(String(ControllerData->get_tcpipsrvr_port()));
    _myserver = new NetworkServer(ControllerData->get_tcpipsrvr_port());
  }

  _myserver->begin(ControllerData->get_tcpipsrvr_port());
  _myserver->setNoDelay(true);
  _loaded = STATE_LOADED;
  tcpipsrvr_println(T_RUNNING);
  return _loaded;
}

// -------------------------------------------------------
// STOP TCP/IP SERVER
// This will stop and delete _myserver
// This must be done because start() creates _myserver
// -------------------------------------------------------
void TCPIP_SERVER::stop(void) {
  bootmsg_print("TCPIP_SERVER ");
  bootmsg_println(__func__);
  // can only stop a server that is _loaded
  if (_loaded == STATE_LOADED) {
    _myserver->stop();
  }
  delete _myserver;
  _loaded = STATE_NOTLOADED;
}

// -------------------------------------------------------
// CHECKS FOR ANY NEW CLIENTS OR EXISTING CLIENT REQUESTS
// -------------------------------------------------------
void TCPIP_SERVER::loop(bool parkstate) {
  // avoid a crash
  if (_loaded == STATE_NOTLOADED) {
    return;
  }

  _parked = parkstate;
  // check if any new connections
  NetworkClient newclient = _myserver->accept();
  // if there is a new client
  if (newclient) {
    tcpipsrvr_println("TCP:newclient connected");
    // search for free slot, return first free slot found
    int lp = 0;
    for (lp = 0; lp < MAXCONNECTIONS; lp++) {
      if (_myclientsfreeslot[lp] == false) {
        break;
      }
    }

    // check if there is a free slot
    if (lp < MAXCONNECTIONS) {
      tcpipsrvr_println("Found free slot");
      // save new client to client list
      _myclients[lp] = new NetworkClient(newclient);
      // get IP Address of client and save it
      tcpipsrvr_print("from ");
      char tmpbuff[BUFFER16LEN];  // IP Address
      IPAddress Client_IPAddress = newclient.remoteIP();
      _myclientsIPAddressList[lp] = Client_IPAddress;
      // convert IPAddress to char[]
      sprintf(tmpbuff, "%s", Client_IPAddress.toString().c_str());
      tcpipsrvr_println(tmpbuff);

      // indicate slot is in use
      _myclientsfreeslot[lp] = true;
      _totalclients++;
      // newClient will dispose at end of loop()
      _display_screen_status = DisplayOn;
    } else {
      tcpipsrvr_println("TCP: No freeslot");
      newclient.stop();
    }
  }

  // cycle through each tcp/ip client connection
  // faster to avoid for loop if there are no clients
  if (_totalclients > 0) {
    // check all connected wifi client slots for data
    for (int lp = 0; lp < MAXCONNECTIONS; lp++) {
      // if there is a client
      if (_myclientsfreeslot[lp]) {
        tcpipsrvr_println("found client");
        // if client is connected
        if (_myclients[lp]->connected()) {
          tcpipsrvr_println("client is connected");
          // if client has send request
          while (_myclients[lp]->available()) {
            tcpipsrvr_println("client has data available");
            // process request and send client number
            tcpipsrvr_println(">> process_command");
            process_command(lp);
          }
        } else {
          // not connected, stop client
          _myclients[lp]->stop();
          // free client space
          _myclientsfreeslot[lp] = false;
          // release client
          delete _myclients[lp];
          _myclients[lp] = NULL;
          _totalclients--;
          if (_totalclients < 0) {
            _totalclients = 0;
          }
        }  // if (myclients[lp].connected())
      }    // if ( myclientsfreeslot[lp] == true )
    }      // for (int lp = 0; lp < MAXCONNECTIONS; lp++)
  }        // if (totalclients > 0)
}

// -------------------------------------------------------
// DETERMINE IF THERE IS AT LEAST 1 CLIENT CONNECTED
// -------------------------------------------------------
int TCPIP_SERVER::get_clients(void) {
  return _totalclients;
}

// -------------------------------------------------------
// CACHE FOCUSER PRESETS FOR FASTER ACCESS
// -------------------------------------------------------
void TCPIP_SERVER::cachepresets(void) {
  for (int lp = 0; lp < 10; lp++) {
    _presets[lp] = ControllerData->get_focuserpreset(lp);
  }
}

// -------------------------------------------------------
// SEND REPLY TO CLIENT
// -------------------------------------------------------
void TCPIP_SERVER::send_reply(const char *str, int clientnum) {
  // if client is still connected
  if (_myclients[clientnum]->connected()) {
    _myclients[clientnum]->print(str);
  }
}

// -------------------------------------------------------
// BUILD A BOOL REPLY TO A CLIENT
// -------------------------------------------------------
void TCPIP_SERVER::build_reply(const char token, bool flag, int clientnum) {
  char buff[32];
  if (flag) {
    snprintf(buff, sizeof(buff), "%c%d%c", token, 1, _EOC);
  } else {
    snprintf(buff, sizeof(buff), "%c%d%c", token, 0, _EOC);
  }
  send_reply(buff, clientnum);
}

// -------------------------------------------------------
// BUILD A CHAR ARRAY REPLY TO A CLIENT
// -------------------------------------------------------
void TCPIP_SERVER::build_reply(const char token, const char *str, int clientnum) {
  char buff[32];
  snprintf(buff, sizeof(buff), "%c%s%c", token, str, _EOC);
  send_reply(buff, clientnum);
}

// -------------------------------------------------------
// BUILD A UNSIGNED CHAR REPLY TO A CLIENT
// -------------------------------------------------------
void TCPIP_SERVER::build_reply(const char token, unsigned char data_val, int clientnum) {
  char buff[32];
  snprintf(buff, sizeof(buff), "%c%u%c", token, data_val, _EOC);
  send_reply(buff, clientnum);
}

// -------------------------------------------------------
// BUILD A FLOAT REPLY TO A CLIENT
// i = decimal places
// -------------------------------------------------------
void TCPIP_SERVER::build_reply(const char token, float data_val, int i, int clientnum) {
  char buff[32];
  String tmpstr = String(data_val, i);  // Eric H, Nov 2023
  snprintf(buff, sizeof(buff), "%c%s%c", token, tmpstr, _EOC);
  send_reply(buff, clientnum);
}

// -------------------------------------------------------
// BUILD A INTEGER REPLY TO A CLIENT
// -------------------------------------------------------
void TCPIP_SERVER::build_reply(const char token, int data_val, int clientnum) {
  char buff[32];
  snprintf(buff, sizeof(buff), "%c%i%c", token, data_val, _EOC);
  send_reply(buff, clientnum);
}

// -------------------------------------------------------
// BUILD A STRING REPLY TO A CLIENT
// -------------------------------------------------------
void TCPIP_SERVER::build_reply(const char token, String str, int clientnum) {
  char buff[32];
  char tmp[30];
  str.toCharArray(tmp, str.length());
  snprintf(buff, str.length() + 1, "%c%s%c", token, tmp, _EOC);
  send_reply(buff, clientnum);
}

// -------------------------------------------------------
// BUILD A LONG REPLY TO A CLIENT
// -------------------------------------------------------
void TCPIP_SERVER::build_reply(const char token, long data_val, int clientnum) {
  char buff[32];
  snprintf(buff, sizeof(buff), "%c%ld%c", token, data_val, _EOC);
  send_reply(buff, clientnum);
}

// -------------------------------------------------------
// BUILD A UNSIGNED LONG REPLY TO A CLIENT
// -------------------------------------------------------
void TCPIP_SERVER::build_reply(const char token, unsigned long data_val, int clientnum) {
  char buff[32];
  snprintf(buff, sizeof(buff), "%c%lu%c", token, data_val, _EOC);
  send_reply(buff, clientnum);
}


// -------------------------------------------------------
// PROCESS A CLIENT COMMAND REQUEST
// -------------------------------------------------------
void TCPIP_SERVER::process_command(int clientnum) {
  // compatibility
  static byte joggingstate = 0;
  static byte joggingdirection = 0;
  static byte delayeddisplayupdatestatus = 0;
  static bool imstate;

  int cmdval;

  String receiveString = "";
  String WorkString = "";

  byte bval;
  int ival;
  long tmppos;

  receiveString = _myclients[clientnum]->readStringUntil(_EOC);
  receiveString = receiveString + '#' + "";
  // receiveString looks like :000#
  // Skip start char : and get 3 digits for command
  String cmdstr = receiveString.substring(1, 3);
  if (cmdstr[0] == 'A') {
    cmdval = 100 + (cmdstr[1] - '0');  // can only use digits A0-A9
  } else if (cmdstr[0] == 'B') {
    cmdval = 110 + (cmdstr[1] - '0');  // can only use digits B0-B9
  } else if (cmdstr[0] == 'C') {
    cmdval = 120 + (cmdstr[1] - '0');  // can only use digits C0-C9
  } else {
    cmdval = cmdstr.toInt();
  }

  WorkString = receiveString.substring(3, receiveString.length() - 1);

  tcpipsrvr_print("client data=");
  tcpipsrvr_println(receiveString);
  tcpipsrvr_print("cmdval=");
  tcpipsrvr_println(cmdval);
  tcpipsrvr_print("WorkString:");
  tcpipsrvr_println(WorkString);

  switch (cmdval) {

    // POSITION
    case 0:
      build_reply('P', driverboard->getposition(), clientnum);
      break;

    // ISMOVING
    case 1:
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux); 
      if (imstate == false) {
        build_reply('I', "00", clientnum);
      } else {
        build_reply('I', "01", clientnum);
      }
      break;

    // CONTROLLER STATUS
    case 2:
      build_reply('E', "OK", clientnum);
      break;

    // FIRMWARE VERSION
    case 3:
      {
        char strtmp[4];
        strtmp[0] = Project_Version[0];
        strtmp[1] = Project_Version[1];
        strtmp[2] = Project_Version[2];
        strtmp[3] = 0x00;
        build_reply('F', strtmp, clientnum);
      }
      break;

    // FIRMWARE NAME AND VERSION
    case 4:
      {
        char buff[32];
        char tempstr[20];
        char strtmp[4];

        strtmp[0] = Project_Version[0];
        strtmp[1] = Project_Version[1];
        strtmp[2] = Project_Version[2];
        strtmp[3] = 0x00;

        String brdname = ControllerData->get_brdname();
        brdname.toCharArray(tempstr, brdname.length() + 1);        
        snprintf(buff, sizeof(buff), "%s%c%c%s", tempstr, '\r', '\n', strtmp);
        build_reply('F', buff, clientnum);
      }
      break;

    // MOVE TO POSITION
    case 5:  // Set new target position to xxxxxx (and focuser initiates immediate move to xxxxxx)
      // only if not already moving
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux);       
      if (imstate == false) {
        ftargetPosition = (long)WorkString.toInt();
        RangeCheck(&ftargetPosition, 0L, ControllerData->get_maxstep());
        portENTER_CRITICAL(&isMovingMux);
        isMoving = true;
        portEXIT_CRITICAL(&isMovingMux); 
      }
      break;

    // GET TEMPERATURE
    case 6:
      build_reply('Z', temp, 3, clientnum);
      break;

    // SET MAXSTEP
    case 7:
      tmppos = (long)WorkString.toInt();
      RangeCheck(&tmppos, driverboard->getposition(), FOCUSERUPPERLIMIT);
      tmppos = (tmppos < driverboard->getposition()) ? driverboard->getposition() : tmppos;
      ControllerData->set_maxstep(tmppos);
      break;

    // GET MAXSTEP
    case 8:  // get maxStep
      build_reply('M', ControllerData->get_maxstep(), clientnum);
      break;

    // GET _INOUTLEDMODE, PULSE OR MOVE
    case 9:
      build_reply(_RTOKEN, ControllerData->get_inoutled_mode(), clientnum);
      break;

    // GET MAXINCREMENT
    case 10:
      build_reply('Y', ControllerData->get_maxstep(), clientnum);
      break;

    // GET COIL POWER ENABLE
    case 11:
      if (ControllerData->get_coilpower_enable() == 0) {
        build_reply('O', "00", clientnum);
      } else {
        build_reply('O', "01", clientnum);
      }
      break;

    // SET COIL POWER ENABLE
    case 12:
      // if 1, enable coilpower, set coilpowerstate true, enable motor
      // if 0, disable coilpower, set coilpowerstate false; release motor
      ival = WorkString.toInt();
      if (ival == 0) {
        ControllerData->set_coilpower_enable(STATE_DISABLED);
        driverboard->releasemotor();
      } else {
        ControllerData->set_coilpower_enable(STATE_ENABLED);
        driverboard->enablemotor();
      }
      break;

    // GET REVERSE DIRECTION SETTING, 00 OFF, 01 ON
    case 13:
      if (ControllerData->get_reverse_enable() == 0) {
        build_reply('R', "00", clientnum);
      } else {
        build_reply('R', "01", clientnum);
      }
      break;

    // SET REVERSE DIRECTION
    case 14:
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux);       
      if (imstate == false) {
        ival = WorkString.toInt();
        if (ival == 0) {
          ControllerData->set_reverse_enable(STATE_DISABLED);
        } else {
          ControllerData->set_reverse_enable(STATE_ENABLED);
        }
      }
      break;

    // SET MOTOR SPEED
    case 15:
      ival = WorkString.toInt();
      RangeCheck(&ival, 0, 2);
      ControllerData->set_motorspeed((byte)ival);
      break;

    // SET TEMPERATURE SETTING TO CELSIUS (0)
    case 16:
      ControllerData->set_tempmode(CELSIUS);
      break;

    // SET TEMPERATURE SETTING TO FAHRENHEIT (1)
    case 17:
      ControllerData->set_tempmode(FAHRENHEIT);
      break;

    // SET STEPSIZE ENABLE STATE
    case 18:
      // :180#    None    Set stepsize to be OFF - default
      // :181#    None    stepsize to be ON - reports what user specified as stepsize
      ival = WorkString.toInt();
      if (ival == 0) {
        ControllerData->set_stepsize_enable(STATE_DISABLED);
      } else {
        ControllerData->set_stepsize_enable(STATE_ENABLED);
      }
      break;

    // SET THE STEP SIZE VALUE - DOUBLE TYPE, EG 2.1
    case 19:
      {
        float tempstepsize = WorkString.toFloat();
        tempstepsize = (tempstepsize < MINIMUMSTEPSIZE) ? MINIMUMSTEPSIZE : tempstepsize;
        tempstepsize = (tempstepsize > MAXIMUMSTEPSIZE) ? MAXIMUMSTEPSIZE : tempstepsize;
        ControllerData->set_stepsize(tempstepsize);
      }
      break;

    // SET THE TEMPERATURE RESOLUTION SETTING
    // FOR THE DS18B20 TEMPERATURE PROBE
    case 20:
      ival = WorkString.toInt();
      RangeCheck(&ival, 9, 12);
      ControllerData->set_tempresolution((byte)ival);
      tempprobe->set_resolution(bval);
      break;

    // GET TEMP PROBE RESOLUTION
    case 21:
      build_reply('Q', ControllerData->get_tempresolution(), clientnum);
      break;

    // SET TEMPERATURE COEFFICIENT STEPS VALUE TO XXX
    case 22:
      ival = WorkString.toInt();
      RangeCheck(&ival, 0, 400);
      ControllerData->set_tempcoefficient(ival);
      break;

    // SET THE TEMPERATURE COMPENSATION ON (1) OR OFF (0)
    case 23:
      ival = WorkString.toInt();
      if (tempcomp_available == STATE_ENABLED) {
        (ival == 1) ? tempcomp_state = STATE_ENABLED : tempcomp_state = STATE_DISABLED;
      } else {
        tempcomp_state = STATE_DISABLED;
        tempcomp_available = STATE_DISABLED;
      }
      break;

    // GET STATUS OF TEMPERATURE COMPENSATION (ENABLED | DISABLED)
    case 24:
      build_reply('1', tempcomp_state, clientnum);
      break;

    // GET TEMPERATURE COMPENSATION AVAILABLE
    case 25:
      build_reply('A', tempcomp_available, clientnum);
      break;

    // GET TEMPERATURE COEFFICIENT STEPS/DEGREE
    case 26:
      build_reply('B', ControllerData->get_tempcoefficient(), clientnum);
      break;

    // HALT
    case 27:
      {
        bool imstate;
        portENTER_CRITICAL(&isMovingMux);
        imstate = isMoving;
        portEXIT_CRITICAL(&isMovingMux); 
        if (imstate) {
          portENTER_CRITICAL(&halt_alertMux);
          halt_alert = true;
          portEXIT_CRITICAL(&halt_alertMux);
        }
        else {
          tcpipsrvr_println("TCP:Focuser is NOT moving: Do NOT issue halt_alert");
        }
      }
      break;

    // HOME THE MOTOR TO POSITION 0
    case 28:
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux);       
      if (imstate == false) {
        ftargetPosition = 0;
        portENTER_CRITICAL(&isMovingMux);
        isMoving = true;
        portEXIT_CRITICAL(&isMovingMux);        
      }
      break;

    // GET STEPMODE
    case 29:
      build_reply('S', ControllerData->get_brdstepmode(), clientnum);
      break;

    // -------------------------------------------------------
    // Basic rule for setting stepmode, call setstepmode
    // which sets the physical pins or changes s/w
    // setstepmode will also update ControllerData
    // DRIVER_BOARD->setstepmode(xx);
    // -------------------------------------------------------

    // SET STEP MODE
    case 30:
      {
        ival = WorkString.toInt();
        //int brdnum = ControllerData->get_brdnumber();
        // full or half step        
        int fsm = ControllerData->get_brdfixedstepmode();
        if (fsm == -1) {
          // fixed step mode, cannot set stepmode
          tcpipsrvr_print("Board ");
          tcpipsrvr_print(BoardID);
          tcpipsrvr_println(" Fixed Step Mode");
          return;
        }
        // HALF STEPPER BOARDS SM1..2
        if ((BoardID == PRO2ESP32ULN2003) \
          || (BoardID == PRO2ESP32L298N) \
          || (BoardID == PRO2ESP32L293DMINI) \
          || (BoardID == PRO2ESP32L9110S) \
          || (BoardID == PRO2ESP32DIY38PL298N) \
          || (BoardID == PRO2ESP32DIY38PULN2003)) {
          RangeCheck(&ival, 1, 2);
        }
        // DRV8825 SM1..32 BOARDS
        else if (BoardID == PRO2ESP32DRV8825) {
          RangeCheck(&ival, 1, 32);
        }
        // TMC225 AND TMC2209 BOARDS SM1..256
        else if ((BoardID == PRO2ESP32TMC2209) \
          || (BoardID == PRO2ESP32TMC2225) \
          || (BoardID == PRO2ESP32TMC2209P) \
          || (BoardID == PRO2ESP32TMC2209LGTM) \
          || (BoardID == PRO2ESP32TMC2209XIAOC3)) {
          RangeCheck(&ival, 1, 256);
        }
      }
      // 321 delete line ControllerData->set_brdstepmode((int)ival);
      driverboard->setstepmode((int)ival);
      break;

    // SET FOCUSER POSITION
    case 31:
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux);         
      if (imstate == false) {
        {
          long tpos = (long)WorkString.toInt();
          RangeCheck(&tpos, 0L, ControllerData->get_maxstep());
          ftargetPosition = tpos;
          driverboard->setposition(tpos);
          ControllerData->set_fposition(tpos);
        }
      }
      break;

    // GET IF STEPSIZE IS ENABLED
    case 32:
      build_reply('U', ControllerData->get_stepsize_enable(), clientnum);
      break;

    // GET STEPSIZE
    case 33:
      build_reply('T', ControllerData->get_stepsize(), 2, clientnum);
      break;

    // GET THE TIME THAT A DISPLAY PAGE IS SHOWN FOR
    case 34:
      build_reply('X', ControllerData->get_display_pagetime(), clientnum);
      break;

    // SET THE TIME A DISPLAY PAGE IS DISPLAYED
    // IN SECONDS, INTEGER, 2-10
    case 35:
      ival = WorkString.toInt();
      RangeCheck(&ival, DISPLAYPAGETIMEMIN, DISPLAYPAGETIMEMAX);
      ControllerData->set_display_pagetime(ival);
      // update display_maxcount
      portENTER_CRITICAL(&displaytimeMux);
      // convert to timeslices
      display_maxcount = ival * 10;
      portEXIT_CRITICAL(&displaytimeMux);
      break;

    // SET DISPLAY WRITING STATE,
    // 0 = WRITE NOT ALLOWED,
    // 1 = WRITE TEXT ALLOWED
    case 36:
      // :360#    None    Blank the Display
      // :361#    None    UnBlank the Display
      ival = WorkString.toInt();
      (ival == 1) ? display_on() : display_off();
      break;

    // GET DISPLAY STATUS (1=RUNNING OR 0=STOPPED)
    case 37:
      if (display_status == STATUS_RUNNING) {
        build_reply('D', 1, clientnum);
      } else {
        build_reply('D', 0, clientnum);
      }
      break;

    // GET TEMPERATURE MODE 1=CELSIUS, 0=FAHRENHEIGHT
    case 38:
      build_reply('b', ControllerData->get_tempmode(), clientnum);
      break;

    // GET THE NEW MOTOR POSITION (TARGET) XXXXXX
    case 39:
      build_reply('N', ftargetPosition, clientnum);
      break;

    // REBOOT CONTROLLER WITH 2 (seconds) DELAY
    case 40:
      reboot_esp32(ControllerData->get_rebootdelay(), true);
      break;

    // SET IN-OUT-LED-MODE (PULSED OR MOVE)
    case 41:
      ival = WorkString.toInt();
      (ival == 0) ? ControllerData->set_inoutled_mode(STATE_DISABLED) : ControllerData->set_inoutled_mode(STATE_ENABLED);
      break;

    // RESET FOCUSER SETTINGS TO DEFAULTS
    case 42:
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux);          
      if (imstate == false) {
        ControllerData->SetFocuser_Defaults();
        ftargetPosition = ControllerData->get_fposition();
        driverboard->setposition(ftargetPosition);
        ControllerData->set_fposition(ftargetPosition);
      }
      break;

    // GET MOTORSPEED
    case 43:
      build_reply('C', ControllerData->get_motorspeed(), clientnum);
      break;

    // GET PARK ENABLE STATE
    case 44:
      build_reply(_RTOKEN, ControllerData->get_park_enable(), clientnum);
      break;

    // SET PARK ENABLE STATE
    case 45:
      ival = WorkString.toInt();
      (ival == 0) ? ControllerData->set_park_enable(STATE_DISABLED) : ControllerData->set_park_enable(STATE_ENABLED);
      break;

    // GET IN-OUT LED ENABLE STATE
    case 46:
      build_reply(_RTOKEN, ControllerData->get_inoutled_enable(), clientnum);
      break;

    // SET IN-OUT LED ENABLE STATE
    case 47:
      ival = WorkString.toInt();
      (ival == 0) ? ControllerData->set_inoutled_enable(STATE_DISABLED) : ControllerData->set_inoutled_enable(STATE_ENABLED);
      break;

    // SAVE SETTINGS TO FILE
    case 48:
      // do not do this if focuser is moving
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux);  
      if (imstate == false) {
        // need to save position setting
        ControllerData->set_fposition(driverboard->getposition());
        // save the focuser settings immediately
        ControllerData->SaveNow(driverboard->getposition(), driverboard->getdirection());
      }
      break;

    // CONNECT TYPE
    case 49:
      build_reply('a', "b552efd", clientnum);
      break;

    // GET IF HOME POSITION SWITCH ENABLED, 0 = NO, 1 = YES
    case 50:
      tcpipsrvr_print("tcp:50:hpsw_state:");
      if (ControllerData->get_hpswitch_enable() == true) {
        tcpipsrvr_println("1");
      } else {
        tcpipsrvr_println("0");
      }
      build_reply('l', ControllerData->get_hpswitch_enable(), clientnum);
      break;

    // GET WIFI CONTROLLER IP ADDRESS
    case 51:
      build_reply(_RTOKEN, Controller_IP, clientnum);
      break;

    // GET PARK STATE
    case 52:
      if (_parked) {
        build_reply(_RTOKEN, 1, clientnum);
      } else {
        build_reply(_RTOKEN, 0, clientnum);
      }
      break;

    // case 53: deprecated

    // ESP32 Controller SSID
    case 54:
      build_reply(_RTOKEN, mySSID, clientnum);
      break;

    // GET MOTORSPEED DELAY FOR CURRENT SPEED SETTING
    case 55:
      build_reply('0', ControllerData->get_brdmsdelay(), clientnum);
      break;

    // SET MOTORSPEED DELAY FOR CURRENT SPEED SETTING
    case 56:
      tmppos = (long)WorkString.toInt();
      RangeCheck(&tmppos, 1000L, 14000L);
      ControllerData->set_brdmsdelay(tmppos);
      break;

    // GET PUSHBUTTON ENABLE STATE
    case 57:
      build_reply(_RTOKEN, driverboard->get_pushbuttons_loaded(), clientnum);
      break;

    // SET PUSHBUTTON ENABLE STATE
    case 58:
      ival = WorkString.toInt();
      (ival == 0) ? driverboard->set_pushbuttons(STATE_DISABLED) : driverboard->set_pushbuttons(STATE_ENABLED);
      break;

    // GET PARK TIME
    case 59:
      build_reply(_RTOKEN, ControllerData->get_parktime(), clientnum);
      break;

    // SET PARK TIME INTERVAL IN SECONDS
    case 60:
      {
        // range check 30s to 300s (5m)
        ival = WorkString.toInt();
        RangeCheck(&ival, 30, 300);
        ControllerData->set_parktime(ival);
        // update park_maxcount
        portENTER_CRITICAL(&parkMux);
        // convert to timeslices
        park_maxcount = ival * 10;
        portEXIT_CRITICAL(&parkMux);
      }
      break;

    // SET UPDATE OF POSITION ON OLED WHEN MOVING (0=DISABLE, 1=ENABLE)
    case 61:
      ival = WorkString.toInt();
      (ival == 0) ? ControllerData->set_display_updateonmove(STATE_DISABLED) : ControllerData->set_display_updateonmove(STATE_ENABLED);
      break;

    // GET UPDATE OF POSITION ON OLED WHEN MOVING (00=DISABLE, 01=ENABLE)
    case 62:
      build_reply('L', ControllerData->get_display_updateonmove(), clientnum);
      break;

    // GET STATUS OF HOME POSITION SWITCH
    case 63:
      // if the hpsw is enabled
      if (ControllerData->get_hpswitch_enable() == STATE_ENABLED) {
        // get state of hpsw, return 1 if closed, 0 if open
        // myFP2ESP32  (hpsw pin 1=open, 0=closed)
        build_reply('H', driverboard->hpsw_alert(), clientnum);
      } else {
        build_reply('H', 0, clientnum);
      }
      break;

    // MOVE A SPECIFIED NUMBER OF STEPS
    case 64:
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux);       
      if (imstate == false) {
        long pos = (long)WorkString.toInt() + driverboard->getposition();
        RangeCheck(&pos, 0L, ControllerData->get_maxstep());
        ftargetPosition = pos;
        portENTER_CRITICAL(&isMovingMux);
        isMoving = true;
        portEXIT_CRITICAL(&isMovingMux); 
      }
      break;

    // SET JOGGING STATE ENABLE/DISABLE
    case 65:
      ival = WorkString.toInt();
      (ival == 0) ? joggingstate = STATE_DISABLED : joggingstate = STATE_ENABLED;
      break;

    // GET JOGGING STATE ENABLED/DISABLED
    case 66:
      build_reply('K', joggingstate, clientnum);
      break;

    // SET JOGGING DIRECTION, 0=IN, 1=OUT
    case 67:
      ival = WorkString.toInt();
      (ival == 0) ? joggingdirection = STATE_DISABLED : joggingdirection = STATE_ENABLED;
      break;

    // GET JOGGING DIRECTION, 0=IN, 1=OUT
    case 68:
      build_reply('V', joggingdirection, clientnum);
      break;

    // GET PUSH BUTTON STEPS
    case 69:
      build_reply('?', ControllerData->get_pushbutton_steps(), clientnum);
      break;

    // SET PUSH BUTTONS STEPS [1-MAX] WHERE MAX = STEPSIZE / 2
    case 70:
      {
        bval = (byte)WorkString.toInt();
        bval = (bval < 1) ? 1 : bval;
        // set maximum steps to be 1/2 the step size
        int sz = (int)ControllerData->get_stepsize() / 2;
        sz = (sz < 1) ? 1 : sz;
        bval = (bval > sz) ? sz : bval;
        ControllerData->set_pushbutton_steps(bval);
      }
      break;

    // SET DELAYAFTERMOVE TIME VALUE IN MILLISECONDS [0-250]
    case 71:
      ival = WorkString.toInt();
      RangeCheck(&ival, 0, 250);
      ControllerData->set_delayaftermove_time((byte)ival);
      break;

    // GET DELAYAFTERMOVE_STATE VALUE IN MILLISECONDS
    case 72:
      build_reply('3', ControllerData->get_delayaftermove_time(), clientnum);
      break;

    // SET DISABLE/ENABLE BACKLASH IN (GOING TO LOWER FOCUSER POSITION)
    case 73:
      ival = WorkString.toInt();
      (ival == 0) ? ControllerData->set_backlash_in_enable(STATE_DISABLED) : ControllerData->set_backlash_in_enable(STATE_ENABLED);
      break;

    // GET BACKLASH IN ENABLED STATUS
    case 74:
      build_reply('4', ControllerData->get_backlash_in_enable(), clientnum);
      break;

    // SET DISABLE/ENABLE BACKLASH OUT (GOING TO LOWER FOCUSER POSITION)
    case 75:
      ival = WorkString.toInt();
      (ival == 0) ? ControllerData->set_backlash_out_enable(STATE_DISABLED) : ControllerData->set_backlash_out_enable(STATE_ENABLED);
      break;

    // GET BACKLASH OUT ENABLED STATUS
    case 76:
      build_reply('5', ControllerData->get_backlash_out_enable(), clientnum);
      break;

    // SET BACKLASH IN STEPS [0-254]
    case 77:
      ival = WorkString.toInt();
      RangeCheck(&ival, 0, 254);
      ControllerData->set_backlashsteps_in((byte)ival);
      break;

    // GET BACKLASH STEPS IN
    case 78:
      build_reply('6', ControllerData->get_backlashsteps_in(), clientnum);
      break;

    // SET BACKLASH OUT STEPS
    case 79:
      ival = WorkString.toInt();
      RangeCheck(&ival, 0, 254);
      ControllerData->set_backlashsteps_out((byte)ival);
      break;

    // GET BACKLASH STEPS OUT
    case 80:
      build_reply('7', ControllerData->get_backlashsteps_out(), clientnum);
      break;

    // GET STALL_VALUE (FOR TMC2209 STEPPER MODULES)
    case 81:
      build_reply('8', ControllerData->get_stallguard_value(), clientnum);
      break;

    // SET STALL_VALUE (for TMC2209 stepper modules)
    case 82:
        ival = WorkString.toInt();
        RangeCheck(&ival, 0, 255);
        driverboard->setstallguardvalue((byte)ival);
      break;

    // TEMP PROBE
    case 83:  // get if there is a temperature probe
      if (tempprobe->get_found() == false) {
        build_reply('c', 0, clientnum);
      } else {
        build_reply('c', 1, clientnum);
      }
      break;

    // MYFP2N RESERVED
    case 84:
      break;

    // GET DELAY AFTER MOVE ENABLE STATE
    case 85:
      build_reply(_RTOKEN, ControllerData->get_delayaftermove_enable(), clientnum);
      break;

    // SET DELAY AFTER MOVE ENABLE STATE
    case 86:
      ival = WorkString.toInt();
      (ival == 0) ? ControllerData->set_delayaftermove_enable(STATE_DISABLED) : ControllerData->set_delayaftermove_enable(STATE_ENABLED);
      break;

    // GET TEMPERATURE COMPENSATION DIRECTION
    case 87:
      build_reply('k', ControllerData->get_tcdirection(), clientnum);
      break;

    // SET TEMPERATURE COMPENSATION DIRECTION
    case 88:
      ival = WorkString.toInt();
      (ival == 0) ? ControllerData->set_tcdirection(STATE_DISABLED) : ControllerData->set_tcdirection(STATE_ENABLED);
      break;

    // GET STATE OF STEPPER MOTOR POWER ON
    case 89:  // get stepper power (reads from A7) - only valid if hardware circuit is added (1=stepperpower ON)
      build_reply('9', 1, clientnum);
      break;

    // SET PRESET X [0-9] WITH POSITION VALUE YYYY [UNSIGNED LONG]
    case 90:
      {
        byte preset = (byte)(receiveString[3] - '0');
        preset = (preset > 9) ? 9 : preset;
        WorkString = receiveString.substring(4, receiveString.length() - 1);
        tmppos = (long)WorkString.toInt();
        RangeCheck(&tmppos, 0, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(preset, tmppos);
        // update cached copy
        _presets[preset] = tmppos;
      }
      break;

    // GET FOCUSERPRESET [0-9]
    case 91:
      {
        byte preset = (byte)WorkString.toInt();
        build_reply('h', _presets[preset], clientnum);
      }
      break;

    // SET DISPLAY PAGE DISPLAY OPTION (8 DIGITS, INDEX OF 0-7)
    case 92:
      {
        // If empty (no args) - fill with default display string
        if (WorkString == "") {
          WorkString = "11111111";
        }

        // if display option length less than 8, pad with leading 0's
        if (WorkString.length() < 8) {
          while (WorkString.length() < 8) {
            WorkString = '0' + WorkString;
          }
        }

        // do not allow display strings that exceed length of buffer (0-7, 8 digits)
        if (WorkString.length() > 8) {
          WorkString[8] = 0x00;
        }
        ControllerData->set_display_pageoption(WorkString);
      }
      break;

    // GET DISPLAY PAGE OPTION
    case 93:
      {
        // return as string of 01's
        char buff[10];
        memset(buff, 0, 10);
        String answer = ControllerData->get_display_pageoption();
        // should always be 8 digits (0-7) due to set command (:92)
        // copy to buff
        int i;
        for (i = 0; i < answer.length(); i++) {
          buff[i] = answer[i];
        }
        buff[i] = 0x00;
        build_reply('l', buff, clientnum);
      }
      break;

    // GET TMC Interpolation state (0=disabled, 1-enabled)
    case 94:
      build_reply('n', ControllerData->get_tmcinterpolation_state(), clientnum);
      break;

    // SET TMC Interpolation state (0=disabled, 1-enabled)
    case 95:
        ival = WorkString.toInt();
        tcpipsrvr_print("tcp:95:tmcinterpolation:set:");
        tcpipsrvr_println(ival);
        (ival == 0) ? ControllerData->set_tmcinterpolation_state(false) : ControllerData->set_tmcinterpolation_state(true);
      break;

    // GET FIRMWARE MAJOR VERSION, MINOR VERSION
    case 96:
      {
        build_reply('F', Project_Version, clientnum);
      }
      break;

    // GET DISPLAY TYPE, NONE=0, TEXT_OLED12864, LILYGO_OLED6432, GRAPHIC_OLED12864
    case 97:
      build_reply(_RTOKEN, _display_type, clientnum);
      break;

    // GET NETWORK STRENGTH DBM
    case 98:
      {
        long rssi = WiFi.RSSI();
        build_reply(_RTOKEN, rssi, clientnum);
      }
      break;

    // SET HPSW STATE, ENABLED | DISABLED
    case 99:
      {
        ival = WorkString.toInt();
        if (ControllerData->get_brdhpswpin() == -1) {
          tcpipsrvr_println("tcp:99:hpsw!supported");
          ControllerData->set_hpswitch_enable(STATE_DISABLED);
        }
        if (ControllerData->get_brdhpswpin() == -1) {
          ControllerData->set_hpswitch_enable(STATE_DISABLED);
        } else {
          if (ival == 1) {
            // enable
            tcpipsrvr_println("tcp:99:hpsw:set:1");
            ControllerData->set_hpswitch_enable(STATE_ENABLED);
            if (driverboard->init_hpsw()) {
              tcpipsrvr_println("tcp:99:hpsw:init_hpsw OK");
              ControllerData->set_hpswitch_enable(STATE_ENABLED);
            } else {
              tcpipsrvr_println("tcp:99:hpsw:init_hpsw fail");
              ControllerData->set_hpswitch_enable(STATE_DISABLED);
            }
          } else {
            // disable
            tcpipsrvr_println("tcp:99:hpsw:set:0");
            ControllerData->set_hpswitch_enable(STATE_DISABLED);
          }
        }
      }
      break;

    // :A0-A9

    // GET JOYSTICK1 ENABLE STATE
    case 100:
      build_reply(_RTOKEN, driverboard->get_joystick1_loaded(), clientnum);
      break;

    // SET JOYSTICK1 ENABLE STATE (0=STOPPED, 1=STARTED)
    case 101:
      ival = WorkString.toInt();
      (ival == 0) ? driverboard->set_joystick1(STATE_DISABLED) : driverboard->set_joystick1(STATE_ENABLED);
      break;

    // GET JOYSTICK2 ENABLE STATE
    case 102:
      build_reply(_RTOKEN, driverboard->get_joystick2_loaded(), clientnum);
      break;

    // SET JOYSTICK2 ENABLE STATE (0=STOPPED, 1=STARTED)
    case 103:
      ival = WorkString.toInt();
      (ival == 0) ? driverboard->set_joystick2(STATE_DISABLED) : driverboard->set_joystick2(STATE_ENABLED);
      break;

    // GET TEMP PROBE ENABLED STATE
    case 104:
      build_reply(_RTOKEN, ControllerData->get_tempprobe_enable(), clientnum);
      break;

    // SET TEMP PROBE ENABLED STATE
    case 105:
      ival = WorkString.toInt();
      (ival == 0) ? ControllerData->set_tempprobe_enable(STATE_DISABLED) : ControllerData->set_tempprobe_enable(STATE_ENABLED);
      break;

    // GET ALPACA SERVER ENABLED STATE
    case 106:
      build_reply(_RTOKEN, ControllerData->get_alpacasrvr_enable(), clientnum);
      break;

    // SET ALPACA SERVER ENABLED STATE
    case 107:
      ival = WorkString.toInt();
      if (ival == 0) {
        ControllerData->set_alpacasrvr_enable(STATE_DISABLED);
        if (alpacasrvr_status) {
          // stop and disable
          alpacasrvr->stop();
        }
        alpacasrvr_status = STATUS_STOPPED;
      } else {
        ControllerData->set_alpacasrvr_enable(STATE_ENABLED);
      }
      break;

    // GET ALPACA SERVER START/STOP STATUS
    case 108:
      build_reply(_RTOKEN, alpacasrvr_status, clientnum);
      break;

    // SET ALPACA SERVER START/STOP 
    case 109:
      ival = WorkString.toInt();
      if (ival == 0) {
        // stop the alpaca server
        if (alpacasrvr_status == STATUS_RUNNING) {
          alpacasrvr->stop();
        }
        alpacasrvr_status = STATUS_STOPPED;
      } else {
        // start alpaca server
        if (ControllerData->get_alpacasrvr_enable() == STATE_ENABLED) {
          alpacasrvr_status = alpacasrvr->start();
          if (alpacasrvr_status == STATUS_STOPPED) {
            tcpipsrvr_print("tcp:109:alpaca!start");
          }
        }
      }
      break;

    // :B0 to :B9

    // GET WEB SERVER ENABLED STATE
    case 110:
      build_reply(_RTOKEN, ControllerData->get_websrvr_enable(), clientnum);
      break;

    // SET WEB SERVER ENABLED STATE
    case 111:
      ival = WorkString.toInt();
      if (ival == 0) {
        if (websrvr_status == STATUS_RUNNING) {
          websrvr->stop();
        }
        websrvr_status = STATUS_STOPPED;
        ControllerData->set_websrvr_enable(STATE_DISABLED);
      } else {
        ControllerData->set_websrvr_enable(STATE_ENABLED);
      }
      break;

    // GET WEB SERVER STATUS
    case 112:
      build_reply(_RTOKEN, websrvr_status, clientnum);
      break;

    // SET WEB SERVER START/STOP 
    case 113:
      ival = WorkString.toInt();
      if (ival == 0) {
        if (websrvr_status == STATUS_RUNNING) {
          websrvr->stop();
        }
        websrvr_status = STATUS_STOPPED;
      } else {
        // start, check enable
        if (ControllerData->get_websrvr_enable() == STATE_ENABLED) {
          // enabled, then start
          websrvr_status = websrvr->start();
          if (websrvr_status == STATUS_STOPPED) {
            tcpipsrvr_println("E:tcp:114:wsrvr!start");
          }
        }
      }
      break;

    // GET MANAGEMENT SERVER ENABLED STATE
    case 114:
      build_reply(_RTOKEN, ControllerData->get_mngsrvr_enable(), clientnum);
      break;

    // SET MANAGEMENT SERVER ENABLED STATE
    case 115:
      ival = WorkString.toInt();
      if (ival == 0) {
        if (mngsrvr_status == STATUS_RUNNING) {
          // stop the server first
          mngsrvr->stop();
          mngsrvr_status = STATUS_STOPPED;
        }
        ControllerData->set_mngsrvr_enable(STATE_DISABLED);
      } else {
        ControllerData->set_mngsrvr_enable(STATE_ENABLED);
      }
      break;

    // GET MANAGEMENT SERVER START/STOP STATUS
    case 116:
      build_reply(_RTOKEN, mngsrvr_status, clientnum);
      break;

    // SET MANAGEMENT SERVER START/STOP 
    case 117:
      ival = WorkString.toInt();
      if (ival == 0) {
        if (mngsrvr_status == STATUS_RUNNING) {
          mngsrvr->stop();
        }
        mngsrvr_status = STATUS_STOPPED;
      } else {
        // start
        if (ControllerData->get_mngsrvr_enable() == STATE_ENABLED) {
          mngsrvr_status = mngsrvr->start();
          if (mngsrvr_status == STATUS_STOPPED) {
            tcpipsrvr_println("E:tcp:117:mngsrvr!start");
          }
        }
      }
      break;

    // GET cntlr_focuser.json
    case 118:
      {
        if (LittleFS.exists("/cntlr_focuser.json")) {
          // file exists so open it
          File dfile = LittleFS.open("/cntlr_focuser.json", "r");
          if (!dfile) {
            send_reply("E:tcp:118:!open", clientnum);
            break;
          } else {
            // open file OK
            String cdata = dfile.readString();
            dfile.close();
            int len = cdata.length();
            char tempstr[len + 2];
            char cd[len + 4];
            cdata.toCharArray(tempstr, cdata.length() + 1);
            snprintf(cd, len + 2, "%c%s%c", _RTOKEN, tempstr, _EOC);
            send_reply(cd, clientnum);
            break;
          }
        } else {
          // not found
          send_reply("E:tcp:118:file!found", clientnum);
          break;
        }
      }
      break;

    // GET cntlr_board.json
    case 119:
      if (LittleFS.exists("/cntlr_board.json") == false) {
        send_reply("E:tcp:119:file!found", clientnum);
        break;
      } else {
        // file exists so open it
        File dfile = LittleFS.open("/cntlr_board.json", "r");
        if (!dfile) {
          send_reply("E:tcp:119:file!opened", clientnum);
          break;
        } else {
          String cdata = dfile.readString();
          dfile.close();
          int len = cdata.length();
          char tempstr[len + 2];
          char cd[len + 4];
          cdata.toCharArray(tempstr, cdata.length() + 1);
          snprintf(cd, len + 2, "%c%s%c", _RTOKEN, tempstr, _EOC);
          send_reply(cd, clientnum);
          break;
        }
      }
      break;

    // C0 - C9

    // Get OTA State (0=Disabled, 1=Enabled)
    case 120:
      build_reply(_RTOKEN, false, clientnum);
      break;

    // Set OTA Enable/Disable State
    case 121:
      // ignore
      break;

    // Get OTA Status (false=Stopped, true=Running)
    case 122:
      build_reply(_RTOKEN, false, clientnum);
      break;

    // Set OTA Status
    case 123:
      // do nothing
      break;

    // :C4#    
    // Get Display Brightness 0-255
    case 124:
      build_reply(_RTOKEN, ControllerData->get_display_brightness(), clientnum);
      break;

    // :C5xxx#  Set Display Brightness
    case 125:
      ival = WorkString.toInt();
      RangeCheck(&ival, 0, 255);
      ControllerData->set_display_brightness(ival);
      display_brightness(ival);
      break;

      // add more here

    default:
      tcpipsrvr_print("E:tcp:cmd:");
      tcpipsrvr_println(receiveString);
      break;
  }
}

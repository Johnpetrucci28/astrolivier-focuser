//-----------------------------------------------------------------------------
// myFP2ES32Dev ALPACA SERVER CLASS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// Default Configuration
// _alpacaserver.cpp
//-----------------------------------------------------------------------------


//-----------------------------------------------------------------------------
// INCLUDES
//-----------------------------------------------------------------------------
#include <Arduino.h>

#include "FS.h"
#include <LittleFS.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiUdp.h>  // Alpaca discovery protocol uses UDP
#include <ArduinoJson.h>

// DEFAULT CONFIGURATION
// ALPACA Server
// Discovery
// Setup
// Management API


//-----------------------------------------------------------------------------
// DEBUGGING
// This Alpaca Server provides a trace capability. Enable
// (or disable) on the Alpaca DEVICE SETUP page.
//    url:4040/setup/v1/focuser/0/setup?
//
// Enable the trace log using the Enable button. Trace 
// writes its output to the Debug Server, so logging 
// messages can sent to Serial or Port (using the
// Debug Server).
//-----------------------------------------------------------------------------
// DEBUG INSTRUCTIONS
// Enable and Start Debug Server
//  if output is to a TCP/IP Port,
//      Use app myDebugLogger set to TCP/IP interface
//  if output is to the Serial Port,
//      Use app myDebugLogger set to Serial interface
// Enable trace on the ALPACA Setup page
//-----------------------------------------------------------------------------

#include "defines.h"

//-----------------------------------------------------------------------------
// Controller
#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

#include "debug_server.h"
extern DEBUG_SERVER *debugsrvr;

// Driver Board
#include "driver_board.h"
extern DRIVER_BOARD *driverboard;
#include "defines/tmcstepper_defines.h"


// EXTERN CLASSES
//-----------------------------------------------------------------------------
#include "alpaca_server.h"
extern ALPACA_SERVER *alpacasrvr;


//-----------------------------------------------------------------------------
// EXTERNS
//-----------------------------------------------------------------------------
// are declared in defines.h
//extern long Position;
//extern long ftargetPosition;
//extern long maxStep;
//extern volatile bool isMoving;
//extern volatile bool halt_alert;
//extern long stepcount;


//-----------------------------------------------------------------------------
// DATA AND DEFINITIONS
//-----------------------------------------------------------------------------
#define ASM0F "<form action=\"/setup/v1/focuser/0/setup\" method=\"post\">"
#define ASMF "<form action=\"/setup/v1/focuser/0/setup\" method=\"post\"><select name=\"stepm\">"

// Stepmodes in /defines.h

//#define REQUESTNOK 400
//#define REQUESTOK 200
//#define INTERNAL_ERROR 500

// ALPACA CONST
#define ALPACA_MAXIMUMARGS 10
#define ALPACA_SUCCESS 0
#define ALPACA_NOTIMPLEMENTED 0x400        // 1024
#define ALPACA_INVALIDVALUE 0x401          // 1025
#define ALPACA_VALUENOTSET 0x402           // 1026
#define ALPACA_NOTCONNECTED 0x407          // 1027
#define ALPACA_INVALIDOPERATION 0x40B      // 1035
#define ALPACA_ACTIONNOTIMPLEMENTED 0x40C  // 1036

#define DISCOVERY "Discovery "

// Maximum Args URI request
#define ALPACA_MAXIMUMARGS 10

// PAGE SIZES
#define ALPACAHOMEPGSIZE 2368   // 2212
#define ALPACASETUPPGSUZE 3392  // 3195

// ALPACA HTML REQUEST TYPE (GET PUT)
bool alpaca_setup_type;

// instance of ASCOM Discovery via UDP
WiFiUDP _ALPACADISCOVERYUdp;


//-----------------------------------------------------------------------------
// ALPACA SERVER
//-----------------------------------------------------------------------------
void alpacaget_notfound() {
  alpacasrvr->get_notfound();
}


//-----------------------------------------------------------------------------
// ALPACA SERVER CLASS CONSTRUCTOR
//-----------------------------------------------------------------------------
ALPACA_SERVER::ALPACA_SERVER() {
  _loaded = STATE_NOTLOADED;
  _ConnectedState = STATE_NOTCONNECTED;
  _discoverystatus = STATUS_STOPPED;
  _trace = false;
}


//-----------------------------------------------------------------------------
// ALPACA SERVER START
// Create and start instance of _alpacaserver
//-----------------------------------------------------------------------------
bool ALPACA_SERVER::start(void) {
  bootmsg_print("ALPACA_SERVER ");
  bootmsg_println(__func__);

  // check if Alpaca Server already running
  if (alpacasrvr_status) {
    return true;
  }

  // description field limited to 64 characters
  _ALPACA_SERVER_DESCRIPTION.reserve(64);

  _ALPACA_SERVER_DESCRIPTION = "FOCUSER_" + ControllerData->get_brdname();

  // check access to ALPACA html files
  if (filesystemloaded == STATE_NOTLOADED) {
    file_sys_error();
    return false;
  }

  alpaca_discovery_status = STATUS_STOPPED;

  _trace = false;
  _connecting = false;
  ClientID_found = false;
  ClientTransactionID_found = false;
  _put_connect_flag = false;

  _ClientIDArg = Is_Null;
  _ClientTransactionIDArg = Is_Null;
  _TempCompArg = Is_Null;
  _PositionArg = Is_Null;
  _ConnectArg = Is_Null;

  // get _trace setting
  if (ControllerData->get_alpaca_trace()) {
    _trace = true;
  }

  if (_trace) {
    dbgsrvr_print(TUC_START);
    dbgsrvr_println(AlpacaSrvrmsg);
  }

  // if the server is disabled return
  if (ControllerData->get_alpacasrvr_enable() == STATE_DISABLED) {
    if (_trace) {
      dbgsrvr_print(AlpacaSrvrmsg);
      dbgsrvr_println(T_DISABLED);
    }
    return false;
  }

  // prevent any attempt to start if already started
  if (_loaded == STATE_LOADED) {
    if (_trace) {
      dbgsrvr_println(T_RUNNING);
    }
    return true;
  }

  // create instance of an ALPACA server
  if (_trace) {
    dbgsrvr_print(CreateClassmsg);
    dbgsrvr_println(AlpacaSrvrmsg);
  }
  _alpacaserver = new WebServer(ControllerData->get_alpacasrvr_port());

  // check alpaca discovery state: ensure it is running
  if (_discoverystatus == STATUS_STOPPED) {
    if (_trace) {
      dbgsrvr_print(TUC_START);
      dbgsrvr_println(DISCOVERY);
      dbgsrvr_print(Portmsg);
      dbgsrvr_println(ALPACADISCOVERYPORT);    
    }

    _ALPACADISCOVERYUdp.begin(ALPACADISCOVERYPORT);
    _discoverystatus = STATUS_RUNNING;
    if (_trace) {
      dbgsrvr_print(DISCOVERY);
      dbgsrvr_println(T_RUNNING);
    }
  }

  // HTML BROWSER USER INTERFACE
  if (_trace) {
    dbgsrvr_println(T_SETLINKS);
  }

  _alpacaserver->on("/", HTTP_GET, []() {
    alpacasrvr->get_home();
  });

  _alpacaserver->on("/setup", HTTP_GET, []() {
    alpacasrvr->get_home();
  });

  _alpacaserver->on("/setup", HTTP_POST, []() {
    alpacasrvr->get_home();
  });

  // HTML BROWSER USER INTERFACE
  _alpacaserver->on("/setup/v1/focuser/0/setup", HTTP_GET, []() {
    alpaca_setup_type = GeT;
    alpacasrvr->get_focusersetup();
  });

  _alpacaserver->on("/setup/v1/focuser/0/setup", HTTP_POST, []() {
    alpaca_setup_type = PosT;
    alpacasrvr->get_focusersetup();
  });

  // HANDLE API REQUESTS
  // METHODS COMMON TO ALL DEVICES

  // PUT action
  // PUT commandblind
  // PUT commandbool
  // PUT commandstring
  // PUT connect
  // GET connected
  // PUT connected
  // GET connecting
  // GET description
  // GET devicestate
  // PUT disconnect
  // GET driverinfo
  // GET driverversion
  // GET interfaceversion
  // GET name
  // GET supportedactions

  _alpacaserver->on("/api/v1/focuser/0/action", HTTP_PUT, []() {
    alpacasrvr->put_action();
  });

  _alpacaserver->on("/api/v1/focuser/0/commandblind", HTTP_PUT, []() {
    alpacasrvr->put_commandblind();
  });

  _alpacaserver->on("/api/v1/focuser/0/commandbool", HTTP_PUT, []() {
    alpacasrvr->put_commandbool();
  });

  _alpacaserver->on("/api/v1/focuser/0/commandstring", HTTP_PUT, []() {
    alpacasrvr->put_commandstring();
  });

  _alpacaserver->on("/api/v1/focuser/0/connect", HTTP_PUT, []() {
    alpacasrvr->put_connect();
  });

  _alpacaserver->on("/api/v1/focuser/0/connected", HTTP_GET, []() {
    alpacasrvr->get_connected();
  });

  _alpacaserver->on("/api/v1/focuser/0/connected", HTTP_PUT, []() {
    alpacasrvr->put_connected();
  });

  _alpacaserver->on("/api/v1/focuser/0/connecting", HTTP_GET, []() {
    alpacasrvr->get_connecting();
  });

  _alpacaserver->on("/api/v1/focuser/0/description", HTTP_GET, []() {
    alpacasrvr->get_description();
  });

  _alpacaserver->on("/api/v1/focuser/0/devicestate", HTTP_GET, []() {
    alpacasrvr->get_devicestate();
  });

  _alpacaserver->on("/api/v1/focuser/0/disconnect", HTTP_PUT, []() {
    alpacasrvr->put_disconnect();
  });

  _alpacaserver->on("/api/v1/focuser/0/driverinfo", HTTP_GET, []() {
    alpacasrvr->get_driverinfo();
  });

  _alpacaserver->on("/api/v1/focuser/0/driverversion", HTTP_GET, []() {
    alpacasrvr->get_driverversion();
  });

  _alpacaserver->on("/api/v1/focuser/0/interfaceversion", HTTP_GET, []() {
    alpacasrvr->get_interfaceversion();
  });

  _alpacaserver->on("/api/v1/focuser/0/name", HTTP_GET, []() {
    alpacasrvr->get_name();
  });

  _alpacaserver->on("/api/v1/focuser/0/supportedactions", HTTP_GET, []() {
    alpacasrvr->get_supportedactions();
  });

  // MANAGEMENT API METHODS
  // GET Apiversions
  // GET Description
  // GET Configureddevices

  _alpacaserver->on("/management/apiversions", HTTP_GET, []() {
    alpacasrvr->get_man_apiversions();
  });

  _alpacaserver->on("/management/v1/description", HTTP_GET, []() {
    alpacasrvr->get_man_description();
  });

  _alpacaserver->on("/management/v1/configureddevices", HTTP_GET, []() {
    alpacasrvr->get_man_configureddevices();
  });


  // FOCUSER API METHODS
  // GET Absolute
  // GET IsMoving
  // GET MaxIncrement
  // GET MaxStep
  // GET Position
  // GET Stepsize
  // GET tempcomp
  // PUT tempcomp
  // GET tempcompavailable
  // GET temperature
  // PUT halt
  // PUT move

  _alpacaserver->on("/api/v1/focuser/0/absolute", HTTP_GET, []() {
    alpacasrvr->get_absolute();
  });

  _alpacaserver->on("/api/v1/focuser/0/ismoving", HTTP_GET, []() {
    alpacasrvr->get_ismoving();
  });

  _alpacaserver->on("/api/v1/focuser/0/maxincrement", HTTP_GET, []() {
    alpacasrvr->get_maxincrement();
  });

  _alpacaserver->on("/api/v1/focuser/0/maxstep", HTTP_GET, []() {
    alpacasrvr->get_maxstep();
  });

  _alpacaserver->on("/api/v1/focuser/0/position", HTTP_GET, []() {
    alpacasrvr->get_position();
  });

  _alpacaserver->on("/api/v1/focuser/0/stepsize", HTTP_GET, []() {
    alpacasrvr->get_stepsize();
  });

  _alpacaserver->on("/api/v1/focuser/0/tempcomp", HTTP_GET, []() {
    alpacasrvr->get_tempcomp();
  });

  _alpacaserver->on("/api/v1/focuser/0/tempcomp", HTTP_PUT, []() {
    alpacasrvr->put_tempcomp();
  });

  _alpacaserver->on("/api/v1/focuser/0/tempcompavailable", HTTP_GET, []() {
    alpacasrvr->get_tempcompavailable();
  });

  _alpacaserver->on("/api/v1/focuser/0/temperature", HTTP_GET, []() {
    alpacasrvr->get_temperature();
  });

  _alpacaserver->on("/api/v1/focuser/0/halt", HTTP_PUT, []() {
    alpacasrvr->put_halt();
  });

  _alpacaserver->on("/api/v1/focuser/0/move", HTTP_PUT, []() {
    alpacasrvr->put_move();
  });

  _alpacaserver->on("/he", HTTP_GET, []() {
    alpacasrvr->get_heap();
  });

  _alpacaserver->on("/su", HTTP_GET, []() {
    alpacasrvr->get_sut();
  });

  _alpacaserver->onNotFound(alpacaget_notfound);

  _alpacaserver->begin();
  _loaded = STATE_LOADED;
  //_put_flag = false;

  alpacasrvr_status = STATUS_RUNNING;

  if (_trace) {
    dbgsrvr_print(T_RUNNING);
    dbgsrvr_println(AlpacaSrvrmsg);
  }
  return _loaded;
}

//-----------------------------------------------------------------------------
// STOP ALPACA SERVER
// This stops and deletes the instance of _alpacaserver
//-----------------------------------------------------------------------------
void ALPACA_SERVER::stop(void) {
  bootmsg_print("ALPACA_SERVER ");
  bootmsg_println(__func__);
  
  alpacasrvr_status = STATUS_STOPPED;

  if (_loaded == STATE_LOADED) {
    // stop Discovery
    if (_discoverystatus == STATUS_RUNNING) {
      _ALPACADISCOVERYUdp.stop();
      _discoverystatus = STATUS_STOPPED;
      dbgsrvr_print(TUC_STOP);
      dbgsrvr_println(DISCOVERY);
    }
  }
  // stop server
  _alpacaserver->stop();
  _loaded = STATUS_STOPPED;
  _ConnectedState = STATE_NOTCONNECTED;
  _connecting = false;
  _discoverystatus = STATE_DISABLED;
  // free space
  if (_alpacaserver) {
    delete _alpacaserver;
  }
  if (_trace) {
    dbgsrvr_println(T_STOPPED);
  }
}

//-----------------------------------------------------------------------------
// CHECK ALPACA SERVER
//   For New Clients
//   Handle any existing client requests
//-----------------------------------------------------------------------------
void ALPACA_SERVER::loop() {
  // avoid a crash
  if (_loaded == STATE_NOTLOADED) {
    return;
  }

  if (alpacasrvr_status == STATUS_RUNNING) {
    _alpacaserver->handleClient();
    // check for ALPACA discovery received packets
    if (_discoverystatus == STATUS_RUNNING) {
      check_Alpaca_Discovery();
    }
  }
}


//-----------------------------------------------------------------------------
// PRINT METHOD NAME
//-----------------------------------------------------------------------------
void ALPACA_SERVER::printMethodName(String str) {
  if (_trace) {
    dbgsrvr_print("ALPACA::");
    dbgsrvr_println(str);
  }
}


//-----------------------------------------------------------------------------
// print JSON reply
//-----------------------------------------------------------------------------
void ALPACA_SERVER::printreply(String str) {
  if (_trace) {
    dbgsrvr_print("REPLY: ");
    dbgsrvr_println(str);
  }
}

//-----------------------------------------------------------------------------
// print id's
//-----------------------------------------------------------------------------
void ALPACA_SERVER::printIDs(int cid, int ctid, int stid) {
  if (_trace) {
    dbgsrvr_print(TClientID);
    dbgsrvr_println(cid);
    dbgsrvr_print(TClientTransactionID);
    dbgsrvr_println(ctid);
    dbgsrvr_print(TSERVERTRANSACTIONID);
    dbgsrvr_println(stid);    
  }
}

//-----------------------------------------------------------------------------
// Check every char in a String is a digit
// true  = all digits
// false = there is at least 1 non-digit
//-----------------------------------------------------------------------------
bool ALPACA_SERVER::IsAllDigits(String str) {
  char ch;

  for (int idx = 0; idx < str.length(); idx++) {
    ch = str[idx];
    if ((ch >= '0') && (ch <= '9')) {
      // ok is a digit
    } else {
      // error not a digit
      if (_trace) {
        dbgsrvr_println("IsAllDigits: false (contains at least 1 non digit)");
      }
      return false;
    }
  }
  // all digits
  return true;
}

//-----------------------------------------------------------------------------
// Check every char in a String for a space ' '
// true  contains at leat 1 space ' '
// false no spaces ' ' found
//-----------------------------------------------------------------------------
bool ALPACA_SERVER::IsContainsSpace(String str) {
  int idx;
  char ch;

  // scan for a digit, if its a digit then abort
  for (int idx = 0; idx < str.length(); idx++) {
    ch = str[idx];
    if (ch == ' ') {
      if (_trace) {
        dbgsrvr_println("E IsContainsSpace contains at least 1 space");
      }
      return true;
    }
  }
  return false;
}

//-----------------------------------------------------------------------------
// Check every char in a String for '-' meaning Negative
// true  contains at least 1 '-'
// false '-' not found
//-----------------------------------------------------------------------------
bool ALPACA_SERVER::IsContainsMinus(String str) {
  int idx;
  char ch;

  // scan all chars, if its '-' then abort
  for (int idx = 0; idx < str.length(); idx++) {
    ch = str[idx];
    if (ch == '-') {
      if (_trace) {
        dbgsrvr_println("E IsContainsMinus contains at least 1 -");
      }
      return true;
    }
  }
  return false;
}

//-----------------------------------------------------------------------------
// FILE SYSTEM NOT LOADED - SEND NOT FOUND PAGE TO CLIENT
//-----------------------------------------------------------------------------
void ALPACA_SERVER::file_sys_error(void) {
  // printMethodName(__func__);

  if (_trace) {
    dbgsrvr_println(T_NOFILESYSTEM);
  }
  _alpacaserver->send(INTERNAL_ERROR, TEXTPLAIN, H_FSNOTLOADEDSTR);
}

//-----------------------------------------------------------------------------
// SEND REPONSE HEADER TO CLIENT
//-----------------------------------------------------------------------------
void ALPACA_SERVER::sendmyheader() {
  _alpacaserver->client().println("HTTP/1.1 200 OK");
  _alpacaserver->client().println("Content-type:text/html");
  _alpacaserver->client().println();
}

//-----------------------------------------------------------------------------
// SEND RESPONSE BODY TO CLIENT
//-----------------------------------------------------------------------------
void ALPACA_SERVER::sendmycontent(String pg) {
  _alpacaserver->client().print(pg);
}

//-----------------------------------------------------------------------------
// send_reply to client
//-----------------------------------------------------------------------------
void ALPACA_SERVER::send_reply(int replycode, String contenttype, String jsonstr) {
  // send builds the http header, jsonstr will be in the body
  if (_trace) {
    dbgsrvr_print("ALPACA_SERVER::send_reply: HTML STATUS CODE ");
    dbgsrvr_println(replycode);
    dbgsrvr_print("REPLY ");
    dbgsrvr_println(jsonstr);
  }
  _alpacaserver->send(replycode, APPJSON, jsonstr);
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
void ALPACA_SERVER::send_error(String emsg) {
  _alpacaserver->send(REQUESTNOK, TEXTPLAIN, emsg);
}

//-----------------------------------------------------------------------------
// ASCOM ALPACA DISCOVERY
// Grunt code for handling of Discovery packets
// (c) Daniel VanNoord
// https://github.com/DanielVanNoord/AlpacaDiscoveryTests/blob/master/Alpaca8266/Alpaca8266.ino
//-----------------------------------------------------------------------------
void ALPACA_SERVER::check_Alpaca_Discovery(void) {
  // if there's data available, read a packet
  
  //printMethodName("check_Alpaca_Discovery");
  // printMethodName(__func__);

  int packetSize = _ALPACADISCOVERYUdp.parsePacket();
  if (packetSize) {
    char ipaddr[16];
    IPAddress remoteIp = _ALPACADISCOVERYUdp.remoteIP();
    snprintf(ipaddr, sizeof(ipaddr), "%i.%i.%i.%i", remoteIp[0], remoteIp[1], remoteIp[2], remoteIp[3]);
    if (_trace) {
      dbgsrvr_print("Requesting Client: ");
      dbgsrvr_println(ipaddr);      
    }

    // read the packet into packetBufffer
    int len = _ALPACADISCOVERYUdp.read(_packetBuffer, 255);
    if (len > 0) {
      // Ensure that it is null terminated
      _packetBuffer[len] = 0;
    }

    // No undersized packets allowed
    if (len < 16) {
      if (_trace) {
        dbgsrvr_println("E discovery pkt too small");
      }
      return;
    }

    // 0-14 "alpacadiscovery", 15 ASCII Version number of 1
    if (strncmp("alpacadiscovery1", _packetBuffer, 16) != 0) {
      if (_trace) {
        dbgsrvr_println("E discovery wrong pkt");
      }
      return;
    }

    String strresponse = "{ \"AlpacaPort\":4040 }";
    uint8_t aresponse[36] = { 0 };
    len = strresponse.length();
    // copy to response
    for (int i = 0; i < len; i++) {
      aresponse[i] = (uint8_t)strresponse[i];
    }

    if (_trace) {
      dbgsrvr_print("discovery:request: ");
      dbgsrvr_println(_packetBuffer);
    }

    _ALPACADISCOVERYUdp.beginPacket(_ALPACADISCOVERYUdp.remoteIP(), _ALPACADISCOVERYUdp.remotePort());
    _ALPACADISCOVERYUdp.write(aresponse, len);
    _ALPACADISCOVERYUdp.endPacket();
    if (_trace) {
      dbgsrvr_print("discovery:response: ");
      dbgsrvr_println(strresponse);
    }
  }
}


//-----------------------------------------------------------------------------
// get all args client sent as part of URL request
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_uri_args() {
  // get http request type
  //printMethodName("get_uri_args");
  // printMethodName(__func__);

  _uri_args = _alpacaserver->method() == HTTP_GET ? "GET " : "PUT ";
  if (_trace) {
    dbgsrvr_print("HTTP Type ");
    dbgsrvr_print(_uri_args);
    dbgsrvr_print(", URL Path: ");
    dbgsrvr_println(_alpacaserver->uri());    
  }

  // get args
  _uri_args += _alpacaserver->uri();
  if (_trace) {
    dbgsrvr_print(Urimsg);
    dbgsrvr_println(_uri_args);
  }

  // Print all arguments (query parameters)
  if (_alpacaserver->args() > 0) {
    if (_trace) {
      dbgsrvr_println("Arguments:");
    }
    
    for (uint8_t i = 0; i < _alpacaserver->args(); i++) {
      if (_trace) {
        dbgsrvr_print(_alpacaserver->argName(i));
        dbgsrvr_print(":");
        dbgsrvr_println(_alpacaserver->arg(i));        
      }
    }
  } else {
    if (_trace) {
      dbgsrvr_println("No arguments received.");
    }
  }
  // uri contains args (if there are any)
}


//-----------------------------------------------------------------------------
// parseURLargs
// get all args client sent as part of URL PUT request
//-----------------------------------------------------------------------------
void ALPACA_SERVER::parseURLargs() {
  String str;

  // printMethodName(__func__);
  
  // get server args, translate server args to lowercase
  for (int i = 0; i < _alpacaserver->args(); i++) {
    // check if we have got all the args, 
    // if so, break out of for loop
    if (i >= ALPACA_MAXIMUMARGS) {
      if (_trace) {
        dbgsrvr_println("No more args");
      }
      break;
    }
    // get current arg name
    str = _alpacaserver->argName(i);
    str.toLowerCase();
    // echo arg name
    if (_trace) {
      dbgsrvr_print("Arg[");
      dbgsrvr_print(String(i));
      dbgsrvr_print("] name= ");
      dbgsrvr_println(str);      
    }

    // take action based on server args

    // PUT COMMANDS
    // Check for any PUT requests and extract arg's Action and Parameters
    // Action=string&Parameters=string

    // PUT .... Action
    if (str.equals("action")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      if (_trace) {
        dbgsrvr_print("Action: ");
        dbgsrvr_println(strtmp);       
      }
    }

    // PUT .... Parameters
    if (str.equals("Parameters")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      if (_trace) {
        dbgsrvr_print("Parameters: ");
        dbgsrvr_println(strtmp);
      }
    }

    // PUT connected
    // Connected=True | Connected=False
    // Parse arg, check arg for null, true, false, invalid
    else if (str.equals("connected")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      if (_trace) {
        dbgsrvr_print("PUT connected=");
        dbgsrvr_println(strtmp);
      }

      if (strtmp == "") {
        if (_trace) {
          dbgsrvr_println(TArgIsNull);
        }
        _ConnectedArg = Is_Null;
        return;
      } else if (strtmp.equals("true")) {
        if (_trace) {
          dbgsrvr_println(TArgIsTrue);
        }
        _ConnectedArg = Is_True;
        // do not return
        // continue to process remaining args
      } else if (strtmp.equals("false")) {
        if (_trace) {
          dbgsrvr_println(TArgIsFalse);
        }
        _ConnectedArg = Is_False;
        // do not return
        // continue to process remaining args
      } else {
        if (_trace) {
          dbgsrvr_print(TArgInValid);
          dbgsrvr_println(strtmp);
        }      
        _ConnectedArg = Is_Invalid;
        return;
      }
    }

    // check tempcomp and set to requested state
    // eg, TempComp=true
    else if (str.equals("tempcomp")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      if (strtmp.equals("")) {
        if (_trace) {
          dbgsrvr_println(TArgIsNull);
        }
        _TempCompArg = Is_Null;
        return;
      }
      if (strtmp.equals("true")) {
        if (_trace) {
          dbgsrvr_println(TArgIsTrue);
        }
        _TempCompArg = Is_True;
        return;
      } 
      else if (strtmp.equals("false")) {
        if (_trace) { 
          dbgsrvr_println(TArgIsFalse);
        }
        _TempCompArg = Is_False;
        return;
      } 
      else {
        // arg error
        if (_trace) {
          dbgsrvr_println(TArgInValid);
        }
        _TempCompArg = Is_Invalid;
        return;
      }
    }

    // position
    else if (str.equals("position")) {
      // get Position value
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      if (_trace) {
        dbgsrvr_print(T_POSITION);
        dbgsrvr_println(strtmp);
      }      
      
      // check Position for null
      if (strtmp.equals("")) {
        if (_trace) {
          dbgsrvr_println(TArgIsNull);
        }
        _PositionArg = Is_Null;
        return;
      }
      // '-' or negative
      else if (IsContainsMinus(strtmp)) {
        if (_trace) {
          dbgsrvr_print(TArgContainsMinus);
          dbgsrvr_println(strtmp);
        }        
        _PositionArg = Is_Negative;
        return;
      }
      // contains space ' '
      else if (IsContainsSpace(strtmp)) {
        if (_trace) {
          dbgsrvr_print(TArgContainsSpace);
          dbgsrvr_println(strtmp);
        }      
        _PositionArg = Is_Space;
        return;
      }
      // check if all digits
      else if (IsAllDigits(strtmp)) {
        if (_trace) {
          dbgsrvr_println(TArgValid);
        }
        _PositionArg = Is_Valid;
        _pos = _alpacaserver->arg(i).toInt();
      }
      // must be invalid
      else {
        if (_trace) {
          dbgsrvr_print(TArgInValid);
          dbgsrvr_println(strtmp);
        }
        _PositionArg = Is_Invalid;
        return;
      }
    }
  }  // end... for (int i = 0; i < _alpacaserver->args(); i++) {
}

/*
//-----------------------------------------------------------------------------
// parseClientID
// Get and parse ClientID
//-----------------------------------------------------------------------------
bool ALPACA_SERVER::parseClientID() {
  printMethodName(__func__);

  if (_alpacaserver->hasArg("ClientID")) { 
    String CID = _alpacaserver->arg("ClientID");
    if (CID.length() == 0) {
      ErrorMessage = String(TClientIDNotValid);
      ErrorNumber = ALPACA_INVALIDVALUE;
      return false;
    }    
    else {
      int value = CID.toInt();  
      ErrorMessage = "";
      ErrorNumber = 0;
      return true;      
    }
  } 
  else {
    ErrorMessage = String(TClientIDNotFound);
    ErrorNumber = ALPACA_INVALIDVALUE;
    return false;
  }
}
*/

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
int ALPACA_SERVER::getArg(String _Arg) {
  dbgsrvr_print("ALPACA_SERVER::getArg:");
  dbgsrvr_println(_Arg);
  if (_alpacaserver->hasArg(_Arg)) { 
    dbgsrvr_print(_Arg); 
    dbgsrvr_println(" found");
    dbgsrvr_println("get value");
    String ArgVal = _alpacaserver->arg(_Arg);
    dbgsrvr_print(_Arg);
    dbgsrvr_print(": '");
    dbgsrvr_print(ArgVal);
    dbgsrvr_println("'");
    if (ArgVal == "0") {
      dbgsrvr_println("Error ");
      dbgsrvr_print(_Arg);
      dbgsrvr_println(" is null or 0");
      ErrorMessage = _Arg + " invalid value";
      ErrorNumber = ALPACA_INVALIDVALUE;
      send_error(ErrorMessage);
      return 0;
    }    
    else {
      int value = ArgVal.toInt();  
      ErrorMessage = "";
      ErrorNumber = 0;
      return value;      
    }
  } 
  else {
    ErrorMessage = _Arg + String(" Not Found");
    ErrorNumber = ALPACA_INVALIDVALUE;
    dbgsrvr_println(ErrorMessage);
    send_error(ErrorMessage);
    return 0;
  }
}

//-----------------------------------------------------------------------------
// parseClientID
// Get and parse ClientID
//-----------------------------------------------------------------------------
bool ALPACA_SERVER::parseClientID() {
  String str;
  String strtmp;

  // get server args, translate server args to lowercase, they can be mixed case

  dbgsrvr_println("parseClientID");

  //if (_trace) {
  //  dbgsrvr_print("_alpacaserver->args() = ");
  //  dbgsrvr_println(_alpacaserver->args());  
  //} 

  dbgsrvr_println("search for ClientID");
  if (_alpacaserver->hasArg("ClientID")) { 
    dbgsrvr_println("ClientID found");
    dbgsrvr_println("get ClientID value");
    String CID = _alpacaserver->arg("ClientID");
    dbgsrvr_print("ClientID = ");
    dbgsrvr_println(CID);
    if (CID.length() == 0) {
      dbgsrvr_println("Error ClientID is null");
      ErrorMessage = String(TClientIDNotValid);
      ErrorNumber = ALPACA_INVALIDVALUE;
      return false;
    }    
    else {
      int value = CID.toInt();  
      dbgsrvr_print("ClientID = ");
      dbgsrvr_println(value);
      ErrorMessage = "";
      ErrorNumber = 0;
      return true;      
    }
  } 
  else {
    ErrorMessage = String(TClientIDNotFound);
    ErrorNumber = ALPACA_INVALIDVALUE;
    return false;
  }
}


//-----------------------------------------------------------------------------
// parseClientTransactionID
// Get and parse ClientTransactionID
//-----------------------------------------------------------------------------
bool ALPACA_SERVER::parseClientTransactionID() {
  dbgsrvr_println("parseClientTransactionID");

  dbgsrvr_println("search for arg ClientTransactionID");
  if (_alpacaserver->hasArg("ClientTransactionID")) { 
    dbgsrvr_println("ClientID found");
    dbgsrvr_println("get ClientID value");
    String CID = _alpacaserver->arg("ClientTransactionID");
    if (CID.length() == 0) {
      ErrorMessage = String(TClientIDNotValid);
      ErrorNumber = ALPACA_INVALIDVALUE;
      return false;
    }
    else {
      int value = CID.toInt();      
      ErrorMessage = "";
      ErrorNumber = 0;
      return true;
    }
  } 
  else {
    ErrorMessage = String(TClientTransactionIDNotFound);
    ErrorNumber = ALPACA_INVALIDVALUE;
    return false;
  }
}


/*
//-----------------------------------------------------------------------------
// parseClientTransactionID
// Get and parse ClientTransactionID
// The Alpaca device must return the client transaction number, or zero if no
// value was supplied by the client, as part of its response to enable the
// client to confirm that the response does relate to the request it submitted.
//-----------------------------------------------------------------------------
bool ALPACA_SERVER::parseClientTransactionID() {
  String str;
  String strtmp;

  for (int i = 0; i < _alpacaserver->args(); i++) {
    if (i >= ALPACA_MAXIMUMARGS) {
      // error, not found
      if (_trace) {
        dbgsrvr_println("No more args");
        dbgsrvr_println(TClientTransactionIDNotFound);
      }
      ClientTransactionID = 0;
      ErrorMessage = String(TClientTransactionIDNotFound);
      ErrorNumber = ALPACA_INVALIDVALUE;
      _ClientTransactionIDArg = Is_NotFound;
      return false;
    }

    // get argument and change to Lowercase
    str = _alpacaserver->argName(i);
    str.toLowerCase();

    // get and validate ClientTransactionID

    // extract clienttransactionid
    if (str.equals("clienttransactionid")) {
      ClientTransactionID_found = true;
      // extract arg
      strtmp = _alpacaserver->arg(i);
      if (_trace) {
        dbgsrvr_print(TClientTransactionID);
        dbgsrvr_println(strtmp);
      }

      // if null
      if (strtmp == "") {
        if (_trace) {
          dbgsrvr_println(TClientTransactionIDNull);
        }
        ClientTransactionID = 0;
        ErrorMessage = String(TClientTransactionIDNull);
        ErrorNumber = ALPACA_INVALIDVALUE;
        _ClientTransactionIDArg = Is_Null;
        return false;
      }
      // if contains a space
      else if (IsContainsSpace(strtmp)) {
        if (_trace) {
          dbgsrvr_println(TClientTransactionIDSpace);
        }
        ErrorMessage = String(TClientTransactionIDSpace);
        ErrorNumber = ALPACA_INVALIDVALUE;
        _ClientTransactionIDArg = Is_Space;
        return false;
      }
      // if negative
      if (IsContainsMinus(strtmp)) {
        if (_trace) {
          dbgsrvr_println(TClientTransactionIDNegative);
        }
        ClientTransactionID = 0;
        ErrorMessage = String(TClientTransactionIDNegative);
        ErrorNumber = ALPACA_INVALIDVALUE;
        _ClientTransactionIDArg = Is_Negative;
        return false;
      }
      // if all digits
      else if (IsAllDigits(strtmp)) {
        if (_trace) {
          dbgsrvr_println(TArgValid);
        }
        //_ClientTransactionIDArg Is Valid;
        // convert to int type
        ClientTransactionID = strtmp.toInt();
        // check for 0
        if (ClientTransactionID == 0) {
          _ClientTransactionIDArg = Is_Zero;
          ErrorMessage = String(TClientTransactionIDIsZero);
          ErrorNumber = ALPACA_INVALIDVALUE;
          if (_trace) {
            dbgsrvr_println(TClientTransactionIDIsZero);
          }
          return false;
        } else {
          // OK
          ErrorMessage = "";
          ErrorNumber = 0;
          _ClientTransactionIDArg = Is_Valid;
          if (_trace) {
            dbgsrvr_print(TClientTransactionID);
            dbgsrvr_println(ClientTransactionID);
          }
          return true;
        }
      } else {
        ErrorMessage = String(TArgValid);
        ErrorNumber = ALPACA_INVALIDVALUE;
        if (_trace) {
          dbgsrvr_println(TClientTransactionIDNull);
        }
        _ClientTransactionIDArg = Is_Invalid;
        return false;
      }
    }  // if (str.equals("clienttransactionid")) {
  }    // for (int i = 0; i < _alpacaserver->args(); i++) {
  ClientTransactionID = 0;
  ErrorMessage = String(TClientTransactionIDNotFound);
  ErrorNumber = ALPACA_INVALIDVALUE;
  return false;
}
*/


// -------------------------------------------------------
// SEND PAGE NOT FOUND TO CLIENT
// -------------------------------------------------------
void ALPACA_SERVER::Send_NoPage(void) {
  //printMethodName("Send_NoPage");
  // printMethodName(__func__);

  if (_trace) {
    dbgsrvr_println(T_FILENOTFOUND);
  }
  sendmyheader();
  sendmycontent(H_FILENOTFOUNDSTR);
}


//-----------------------------------------------------------------------------
// HTML BROWSER USER INTERFACE
// ALPACA HOME PAGE
// url / or /setup
//
// The web page describes the overall device including name, manufacturer and
// version number.
// content-type: utf-8
//
// This is a single, well-known, API version-independent, browser interface
// that provides a consistent user experience and well known "new user"
// starting point for all Alpaca devices. The web page must describe the
// overall device, including name, manufacturer and version number.
//
// This page must also enable the user to set cross cutting information that
// applies to the whole device such as the operating IP address and port
// number.
//
// This URL could also provide links to configuration pages of available
// devices, at the developer's discretion.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_home() {
  // url /setup [mapped to /alpacahome]
  String AlpacaPg;

  AlpacaPg.reserve(ALPACAHOMEPGSIZE);  // 2152

  // printMethodName(__func__);

  if (_loaded == STATE_NOTLOADED) {
    if (_trace) {
      dbgsrvr_println(T_NOTLOADED);
    }
    return;
  }

  // Filesystem was started in ControllerData
  // RENAMED /ascomhome to /alpacahome
  // RENAMED ASCOMpg to AlpacaPg

  if (_trace) dbgsrvr_println(Openmsg);
  File file = LittleFS.open("/alpacahome.html", "r");
  if (!file) {
    if (_trace) {
      dbgsrvr_println(Errormsg);
    }
    Send_NoPage();
    return;
  } 
  else {
    if (_trace) dbgsrvr_println(Readmsg);
    AlpacaPg = file.readString();
    file.close();
    
    AlpacaPg.replace(T_TXC, TextColor);
    AlpacaPg.replace(T_BKC, BackColor);
    AlpacaPg.replace(T_HEC, HeaderColor);
    AlpacaPg.replace(T_HDR, DeviceName);
    AlpacaPg.replace(T_TIC, TitleColor);
    AlpacaPg.replace(T_STC, SubTitleColor);

    // DeviceID-Name
    AlpacaPg.replace("%ASDN%", String(DeviceName));
    // GUID CAA62EC5-7A54-490C-9E9A-24B747DC8C9C
    AlpacaPg.replace("%ASGUID%", _ALPACA_GUID);
    // Interface-Version 3
    AlpacaPg.replace("%ASIV%", String(INTERFACEVERSION));
    // IP Address
    AlpacaPg.replace("%IPS%", Controller_IP);
    // Alpaca port number
    AlpacaPg.replace("%ALP%", String(ALPACASERVERPORT));
    // Discovery state
    if (_discoverystatus == STATUS_STOPPED) {
      AlpacaPg.replace("%DIS%", T_STOPPED);
    } else {
      AlpacaPg.replace("%DIS%", T_RUNNING);
    }
    // Discovery Port
    AlpacaPg.replace("%DIP%", String(ALPACADISCOVERYPORT));

    // Manufacturer
    AlpacaPg.replace("%AMNU%", _MANUFACTURER);
    // Alpaca Server Version Number
    AlpacaPg.replace("%ASVN%", _SERVER_VERSION);
    // Location
    AlpacaPg.replace("%ALOC%", _LOCATION);

    // footer
    AlpacaPg.replace(T_FTR, FooterColor);
    AlpacaPg.replace(T_NAM, "ESP32DEV");
    AlpacaPg.replace(T_VER, "002");
    AlpacaPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AlpacaPg.replace(T_SUT, systemuptime);
  }
  ServerTransactionID++;
  if (_trace) {
    dbgsrvr_print("send /alpacahome.html, ");
    dbgsrvr_println(AlpacaPg.length());
  }
  sendmyheader();
  sendmycontent(AlpacaPg);
}

//-----------------------------------------------------------------------------
// GET_FOCUSERSETUP()
// Configuration web page for the specified device
// /setup/v1/{device_type}/{device_number}/setup
//
// url:/setup/v1/focuser/0/setup
//
// Web page user interface that enables device  specific configuration to be
// set for each available device. This must be implemented, even if the
// response to the user is that the device is not configurable.
//
// User relevance is increased by providing a unique configuration page for
// each device. This enables deep linking directly to the device's individual
// configuration page and avoids displaying non-relevant information about
// other devices.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_focusersetup() {
  String AlpacaPg;
  String tmp;

  AlpacaPg.reserve(ALPACASETUPPGSUZE);  // 2765

  // printMethodName(__func__);

  if (_loaded == STATE_NOTLOADED) {
    if (_trace) {
      dbgsrvr_println(T_NOTLOADED);
    }
    return;
  }

  if (alpaca_setup_type == PosT) {
    if (_trace) {
      dbgsrvr_println(T_POST);
    }

    String msg;
    long max = ControllerData->get_maxstep();

    // position set
    msg = _alpacaserver->arg("setpos");
    if (msg != "") {
      // get new position Value from text field pos
      // set new position only: this is NOT a move
      String fp = _alpacaserver->arg("pos");
      if (fp != "") {
        long _pos = fp.toInt();
        RangeCheck(&_pos, 0L, ControllerData->get_maxstep());
        ControllerData->set_maxstep(_pos);
        ftargetPosition = _pos;
        if (_trace) {
          dbgsrvr_print("alpaca:setpos ");
          dbgsrvr_println(_pos);
        }
        goto Get_Handler;
      }
    }

    // maxsteps // EH Feb 2025, Jimboh
    msg = _alpacaserver->arg("setmax");
    if (msg != "") {
      String newmaxpos = _alpacaserver->arg("max");
      if (newmaxpos != "") {
        long tp = (long)newmaxpos.toInt();
        RangeCheck(&tp, driverboard->getposition(), FOCUSERUPPERLIMIT);
        ControllerData->set_maxstep(tp);
        if (_trace) {
          dbgsrvr_print("alpaca:setmax ");
          dbgsrvr_println(tp);
        }
      }
      goto Get_Handler;
    }

    // coil power enable cpst on off
    msg = _alpacaserver->arg("cpst");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_coilpower_enable(STATE_ENABLED);
        driverboard->enablemotor();
      } else if (msg == TLC_OFF) {
        ControllerData->set_coilpower_enable(STATE_DISABLED);
        driverboard->releasemotor();
      }
      if (_trace) {
        dbgsrvr_print("setcp ");
        dbgsrvr_println(msg);
      }
      goto Get_Handler;
    }

    // reverse direction (rdst) on off
    msg = _alpacaserver->arg("rdst");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_reverse_enable(STATE_ENABLED);
      } else if (msg == TLC_OFF) {
        ControllerData->set_reverse_enable(STATE_DISABLED);
      }
      if (_trace) {
        dbgsrvr_print("setreverse");
        dbgsrvr_println(msg);
      }
      goto Get_Handler;
    }

    // update motorspeed
    msg = _alpacaserver->arg("ms");
    if (msg != "") {
      int mspd = 0;
      mspd = msg.toInt();
      RangeCheck(&mspd, SLOW, FAST);

      ControllerData->set_motorspeed(mspd);
      if (_trace) {
        dbgsrvr_print("setmotorspd ");
        dbgsrvr_println(msg);
      }
      goto Get_Handler;
    }

    // --------------------------------------------------------
    // Basic rule for setting stepmode
    // Set driverboard->setstepmode(xx);
    // this sets the physical pins and saves new step mode
    // --------------------------------------------------------
    // if update stepmode
    // (1=Full, 2=Half, 4=1/4, 8=1/8, 16=1/16, 32=1/32,
    // 64=1/64, 128=1/128, 256=1/256)

    // stepmode half stepper, 1,2
    // setstepmode checks range for the board
    msg = _alpacaserver->arg("seths");
    if (msg != "") {
      int stepm = msg.toInt();
      driverboard->setstepmode(stepm);
      if (_trace) {
        dbgsrvr_print("setstepmode ");
        dbgsrvr_println(msg);
      }
      goto Get_Handler;
    }

    // stepmode 1-256
    // setstepmode checks range for the board
    msg = _alpacaserver->arg("stepm");
    if (msg != "") {
      int stepm = msg.toInt();
      int smtmp = ControllerData->get_brdmaxstepmode();
      RangeCheck(&stepm, STEP1, smtmp);

      driverboard->setstepmode(stepm);
      if (_trace) {
        dbgsrvr_print("set stepmode ");
        dbgsrvr_println(msg);
      }
      goto Get_Handler;
    }

    // stepsize enable/disable
    msg = _alpacaserver->arg("sss");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_stepsize_enable(STATE_ENABLED);
      } else if (msg == TLC_OFF) {
        ControllerData->set_stepsize_enable(STATE_DISABLED);
      }
      if (_trace) {
        dbgsrvr_print("set stepsize enable ");
        dbgsrvr_println(msg);
      }
      goto Get_Handler;
    }

    // stepsize Value
    msg = _alpacaserver->arg("setss");
    if (msg != "") {
      String st = _alpacaserver->arg("ssv");
      float steps = st.toFloat();
      RangeCheck(&steps, MINIMUMSTEPSIZE, MAXIMUMSTEPSIZE);
      ControllerData->set_stepsize(steps);
      if (_trace) {
        dbgsrvr_print("set stepsize ");
        dbgsrvr_println(msg);
      }
      goto Get_Handler;
    }

    // tracelog
    msg = _alpacaserver->arg("trace");
    if (msg != "") {
      if (_trace) {
        dbgsrvr_print("alpaca:settracelog ");
        dbgsrvr_println(msg);
      }
      if (msg == TLC_ON) {
        ControllerData->set_alpaca_trace(true);
        _trace = true;
      } else {
        // TLC_OFF
        ControllerData->set_alpaca_trace(false);
        _trace = false;
      }
      goto Get_Handler;
    }
  }

Get_Handler:
  // Build /alpacasetup
  if (_trace) {
    dbgsrvr_println("/setup/v1/focuser/0/setup >> get /alpacasetup.html");
    dbgsrvr_println(Openmsg);
  }
  File file = LittleFS.open("/alpacasetup.html", "r");
  if (!file) {
    if (_trace) {
      dbgsrvr_println(Errormsg);
    }
    Send_NoPage();
    return;
  } else {
    if (_trace) {
      dbgsrvr_println(Readmsg);
    } 
    AlpacaPg = file.readString();
    file.close();
    
    AlpacaPg.replace(T_TXC, TextColor);
    AlpacaPg.replace(T_BKC, BackColor);
    AlpacaPg.replace(T_HEC, HeaderColor);
    AlpacaPg.replace(T_HDR, DeviceName);
    AlpacaPg.replace(T_TIC, TitleColor);
    AlpacaPg.replace(T_STC, SubTitleColor);

    // position
    AlpacaPg.replace("%posval%", String(driverboard->getposition()));

    // maxsteps
    AlpacaPg.replace("%maxval%", String(ControllerData->get_maxstep()));

    // Coil Power
    if (ControllerData->get_coilpower_enable() == STATE_ENABLED) {
      AlpacaPg.replace("%CPS%", T_ENABLED);
      AlpacaPg.replace("%CPV%", TLC_OFF);
      AlpacaPg.replace("%CPSB%", TUC_DISABLE);
    } else {
      AlpacaPg.replace("%CPS%", T_DISABLED);
      AlpacaPg.replace("%CPV%", TLC_ON);
      AlpacaPg.replace("%CPSB%", TUC_ENABLE);
    }

    // Motor Speed
    switch (ControllerData->get_motorspeed()) {
      case 0:
        AlpacaPg.replace("%MSS%", T_CHECKED);
        AlpacaPg.replace("%MSM%", T_SPACE);
        AlpacaPg.replace("%MSF%", T_SPACE);
        break;
      case 1:
        AlpacaPg.replace("%MSS%", T_SPACE);
        AlpacaPg.replace("%MSM%", T_CHECKED);
        AlpacaPg.replace("%MSF%", T_SPACE);
        break;
      case 2:
        AlpacaPg.replace("%MSS%", T_SPACE);
        AlpacaPg.replace("%MSM%", T_SPACE);
        AlpacaPg.replace("%MSF%", T_CHECKED);
        break;
      default:
        AlpacaPg.replace("%MSS%", T_SPACE);
        AlpacaPg.replace("%MSM%", T_SPACE);
        AlpacaPg.replace("%MSF%", T_CHECKED);
        break;
    }

    // Reverse Direction
    if (ControllerData->get_reverse_enable() == STATE_ENABLED) {
      AlpacaPg.replace("%RDS%", T_ENABLED);
      AlpacaPg.replace("%RV%", TLC_OFF);
      AlpacaPg.replace("%RVB%", TUC_DISABLE);
    } else {
      AlpacaPg.replace("%RDS%", T_DISABLED);
      AlpacaPg.replace("%RV%", TLC_ON);
      AlpacaPg.replace("%RVB%", TUC_ENABLE);
    }

    // TMC chips, set to 4
    int fsm = ControllerData->get_brdfixedstepmode();  // Fixed Step Mode Boards (fsm != -1)
    int msm = ControllerData->get_brdmaxstepmode();    // Half Stepper Boards (=2)
    int sm = ControllerData->get_brdstepmode();        // Stepmode

    // %SMF%  %SMI%  %SMB% SET Button
    // is a fsm board? if -1 then fsm
    if (fsm != -1) {
      if (_trace) {
        dbgsrvr_print(T_FIXEDSTEPMODE);
        dbgsrvr_println(fsm);
      }
      AlpacaPg.replace("%SMF%", "");
      AlpacaPg.replace("%SMI%", "Fixed");
      AlpacaPg.replace("%SMB%", "");
    }
    // is a half step board? maxstepmode = 2
    else if ((BoardID == PRO2ESP32ULN2003)
             || (BoardID == PRO2ESP32L298N)
             || (BoardID == PRO2ESP32L293DMINI)
             || (BoardID == PRO2ESP32L9110S)
             || (BoardID == PRO2ESP32DIY38PL298N)
             || (BoardID == PRO2ESP32DIY38PULN2003)) {
      // HALF-STEPPER BOARDS, SM1..2, MAX STEPMODE = 2
      if (_trace) {
        dbgsrvr_println(T_HALFSTEPBRD);
      }
      // handle step mode 1
      if (sm == 1) {
        // form SMF
        AlpacaPg.replace("%SMF%", "Full");
        // Value SMI, SMO2 defines.h
        AlpacaPg.replace("%SMI%", SM02);
        // button SMB
        AlpacaPg.replace("%SMB%", "SM 1/2");
      } else {
        // form SMF
        AlpacaPg.replace("%SMF%", "Half");
        // Value SMI, SMO1 defines.h
        AlpacaPg.replace("%SMI%", SM01);
        // button SMB
        AlpacaPg.replace("%SMB%", "SM 1");
      }
    } else {
      // stepmode 1 - 256
      String smbuffer;
      smbuffer.reserve(600);
      int sm = ControllerData->get_brdstepmode();
      // all other boards
      if (_trace) {
        dbgsrvr_println("stepmode 1..256");
      }
      switch (sm) {
        case 1:
          smbuffer = smbuffer + STEPMODE1Y;
          smbuffer = smbuffer + STEPMODE2N;
          smbuffer = smbuffer + STEPMODE4N;
          smbuffer = smbuffer + STEPMODE8N;
          smbuffer = smbuffer + STEPMODE16N;
          smbuffer = smbuffer + STEPMODE32N;
          smbuffer = smbuffer + STEPMODE64N;
          smbuffer = smbuffer + STEPMODE128N;
          smbuffer = smbuffer + STEPMODE256N;
          break;
        case 2:
          smbuffer += STEPMODE1N;
          smbuffer += STEPMODE2Y;
          smbuffer = smbuffer + STEPMODE4N;
          smbuffer = smbuffer + STEPMODE8N;
          smbuffer = smbuffer + STEPMODE16N;
          smbuffer = smbuffer + STEPMODE32N;
          smbuffer = smbuffer + STEPMODE64N;
          smbuffer = smbuffer + STEPMODE128N;
          smbuffer = smbuffer + STEPMODE256N;
          break;
        case 4:
          smbuffer += STEPMODE1N;
          smbuffer += STEPMODE2N;
          smbuffer = smbuffer + STEPMODE4Y;
          smbuffer = smbuffer + STEPMODE8N;
          smbuffer = smbuffer + STEPMODE16N;
          smbuffer = smbuffer + STEPMODE32N;
          smbuffer = smbuffer + STEPMODE64N;
          smbuffer = smbuffer + STEPMODE128N;
          smbuffer = smbuffer + STEPMODE256N;
          break;
        case 8:
          smbuffer += STEPMODE1N;
          smbuffer += STEPMODE2N;
          smbuffer = smbuffer + STEPMODE4N;
          smbuffer = smbuffer + STEPMODE8Y;
          smbuffer = smbuffer + STEPMODE16N;
          smbuffer = smbuffer + STEPMODE32N;
          smbuffer = smbuffer + STEPMODE64N;
          smbuffer = smbuffer + STEPMODE128N;
          smbuffer = smbuffer + STEPMODE256N;
          break;
        case 16:
          smbuffer += STEPMODE1N;
          smbuffer += STEPMODE2N;
          smbuffer = smbuffer + STEPMODE4N;
          smbuffer = smbuffer + STEPMODE8N;
          smbuffer = smbuffer + STEPMODE16Y;
          smbuffer = smbuffer + STEPMODE32N;
          smbuffer = smbuffer + STEPMODE64N;
          smbuffer = smbuffer + STEPMODE128N;
          smbuffer = smbuffer + STEPMODE256N;
          break;
        case 32:
          smbuffer += STEPMODE1N;
          smbuffer += STEPMODE2N;
          smbuffer = smbuffer + STEPMODE4N;
          smbuffer = smbuffer + STEPMODE8N;
          smbuffer = smbuffer + STEPMODE16N;
          smbuffer = smbuffer + STEPMODE32Y;
          smbuffer = smbuffer + STEPMODE64N;
          smbuffer = smbuffer + STEPMODE128N;
          smbuffer = smbuffer + STEPMODE256N;
          break;
        case 64:
          smbuffer += STEPMODE1N;
          smbuffer += STEPMODE2N;
          smbuffer = smbuffer + STEPMODE4N;
          smbuffer = smbuffer + STEPMODE8N;
          smbuffer = smbuffer + STEPMODE16N;
          smbuffer = smbuffer + STEPMODE32N;
          smbuffer = smbuffer + STEPMODE64Y;
          smbuffer = smbuffer + STEPMODE128N;
          smbuffer = smbuffer + STEPMODE256N;
          break;
        case 128:
          smbuffer += STEPMODE1N;
          smbuffer += STEPMODE2N;
          smbuffer = smbuffer + STEPMODE4N;
          smbuffer = smbuffer + STEPMODE8N;
          smbuffer = smbuffer + STEPMODE16N;
          smbuffer = smbuffer + STEPMODE32N;
          smbuffer = smbuffer + STEPMODE64N;
          smbuffer = smbuffer + STEPMODE128Y;
          smbuffer = smbuffer + STEPMODE256N;
          break;
        case 256:
          smbuffer += STEPMODE1N;
          smbuffer += STEPMODE2N;
          smbuffer = smbuffer + STEPMODE4N;
          smbuffer = smbuffer + STEPMODE8N;
          smbuffer = smbuffer + STEPMODE16N;
          smbuffer = smbuffer + STEPMODE32N;
          smbuffer = smbuffer + STEPMODE64N;
          smbuffer = smbuffer + STEPMODE128N;
          smbuffer = smbuffer + STEPMODE256Y;
          break;
      }  // end switch

      // STEP MODE [%SMV%] %SMF% %SMI% %SMB%
      AlpacaPg.replace("%SMF%", SM1_256);  // form start
      AlpacaPg.replace("%SMI%", smbuffer);
      AlpacaPg.replace("%SMB%", "SET");  // btn text
    }

    // Step size enable state
    if (ControllerData->get_stepsize_enable() == STATE_ENABLED) {
      AlpacaPg.replace("%SSEV%", T_ENABLED);
      AlpacaPg.replace("%SSO%", TLC_OFF);
      AlpacaPg.replace("%SSEB%", TUC_DISABLE);
    } else {
      AlpacaPg.replace("%SSEV%", T_DISABLED);
      AlpacaPg.replace("%SSO%", TLC_ON);
      AlpacaPg.replace("%SSEB%", TUC_ENABLE);
    }

    // step size Value
    AlpacaPg.replace("%ssnum%", String(ControllerData->get_stepsize()));

    // trace log
    if (ControllerData->get_alpaca_trace()) {
      AlpacaPg.replace("%TS%", T_ENABLED);
      AlpacaPg.replace("%TLS%", TLC_OFF);
      AlpacaPg.replace("%TLB%", TUC_DISABLE);
      _trace = true;
    } else {
      AlpacaPg.replace("%TS%", T_DISABLED);
      AlpacaPg.replace("%TLS%", TLC_ON);
      AlpacaPg.replace("%TLB%", TUC_ENABLE);
      _trace = false;
    }

    // footer
    AlpacaPg.replace(T_FTR, FooterColor);
    AlpacaPg.replace(T_NAM, "ESP32DEV");
    AlpacaPg.replace(T_VER, String(Project_Version));
    AlpacaPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AlpacaPg.replace(T_SUT, systemuptime);
  }
  // now send the ASCOM setup page
  ServerTransactionID++;
  if (_trace) {
    dbgsrvr_print("send /setup/v1/focuser/0/setup, ");
    dbgsrvr_println(AlpacaPg.length());
  }
  sendmyheader();
  sendmycontent(AlpacaPg);
}

void ALPACA_SERVER::getURLParameters() {
  String str;
  // get server args, translate server args
  // to lowercase, they can be mixed case
  dbgsrvr_println("AS:getURLParameters()");
  for (int i = 0; i < _alpacaserver->args(); i++) {
    if (i >= ALPACA_MAXIMUMARGS) {
      break;
    }
    str = _alpacaserver->argName(i);
    str.toLowerCase();

    // take action based on server args
    dbgsrvr_print("Arg[");
    dbgsrvr_print(String(i));
    dbgsrvr_print("] name= ");
    dbgsrvr_println(str);

    // EXTRACT CLIENTID
    if (str.equals("clientid")) {
      ClientID = (unsigned int)_alpacaserver->arg(i).toInt();
    }

    if (str.equals("clienttransactionid")) {
      ClientTransactionID = (unsigned int)_alpacaserver->arg(i).toInt();
    }

    // PUT COMMANDS
    // Check for any PUT requests and extract arg's
    // action
    if (str.equals("action")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      dbgsrvr_print("action: ");
      dbgsrvr_println(strtmp);

      // TODO

    }

    // command blind
    if (str.equals("commandblind")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      dbgsrvr_print("commandblind: ");
      dbgsrvr_println(strtmp);

      // { "ClientTransactionID": 1, "ServerTransactionID": 1,
      //   "ErrorNumber": 0, "ErrorMessage": "" }

      // handled by put_commandblind();
    }

    // command bool
    if (str.equals("commandbool")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      dbgsrvr_print("commandbool: ");
      dbgsrvr_println(strtmp);

      // { "ClientTransactionID": 1, "ServerTransactionID": 1,
      //   "ErrorNumber": 0, "ErrorMessage": "" }

      // handled by put_commandbool();

    }

    // command string
    if (str.equals("commandstring")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      dbgsrvr_print("commandstring: ");
      dbgsrvr_println(strtmp);

      // { "ClientTransactionID": 1, "ServerTransactionID": 1,
      //   "ErrorNumber": 0, "ErrorMessage": "" }

      // handled by put_commandstring();

    }

    // PUT connect
    if (str.equals("connect")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      //dbgsrvr_print(TALPACA_CONNECT);
      dbgsrvr_print("connect arg=");
      if (strtmp.equals("true")) {
        dbgsrvr_println("true");
        _ConnectedState = true;
      } else {
        dbgsrvr_println("false");
        _ConnectedState = false;
      }
      dbgsrvr_print("put connect: ");
      dbgsrvr_println(strtmp);
    }

    // PUT connected
    if (str.equals("connected")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      //dbgsrvr_print("put connected: ");
      dbgsrvr_print("connected arg=");
      dbgsrvr_println(strtmp);
      if (strtmp.equals("true")) {
        dbgsrvr_println("true");
        _ConnectedState = true;
      } else {
        dbgsrvr_println("false");
        _ConnectedState = false;
      }
    }

    // PUT disconnect
    if (str.equals("disconnect")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      dbgsrvr_print("PUT connected");
      if (strtmp.equals("true") || strtmp.equals("1")) {
        dbgsrvr_println("true");
        _ConnectedState = true;
      } else {
        dbgsrvr_println("false");
        _ConnectedState = false;
      }
      dbgsrvr_print("put disconnect: ");
      dbgsrvr_println(strtmp);

      //TODO

    }

    // check arg tempcomp and set flag to requested state
    if (str.equals("tempcomp")) {
      String strtmp = _alpacaserver->arg(i);
      strtmp.toLowerCase();
      // set tempcomp state
      if (tempcomp_available) {
        dbgsrvr_print("put tempcomp: ");
        if (strtmp.equals("true")) {
          dbgsrvr_println("true");          
          tempcomp_state = STATE_ENABLED;
        } else {
          // "false"
          dbgsrvr_println("false");
          tempcomp_state = STATE_DISABLED;
        }
      }
    }

    // halt
    if (str.equals("halt")) {
      // no arg necessary
      dbgsrvr_println("put halt");
      halt_alert = true;
    }

    // move - check arg position
    // The focuser can step between 0 and MaxStep. If an attempt 
    // is made to move the focuser beyond these limits, it will 
    // automatically stop at the limit. 
    if (str.equals("position")) {
      String str1 = _alpacaserver->arg(i);
      dbgsrvr_print("position: ");
      dbgsrvr_println(str1);
      _pos = _alpacaserver->arg(i).toInt();
    }
  } // end... for (int i = 0; i < _alpacaserver->args(); i++) {
}

//-----------------------------------------------------------------------------
// MANAGEMENT API FUNCTIONS
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// GET_MAN_APIVERSIONS()
// 192.168.0.142:4040/management/apiversions?ClientID=1&ClientTransactionID=2
// Returns an integer array of supported Alpaca API version numbers.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_man_apiversions() {
  String reply = "";

  dbgsrvr_println("ALPACA_SERVER::get_man_apiversions()");
  String jsonretstr = "";

  ServerTransactionID++;
  ErrorNumber = 0;
  ErrorMessage = "";
  getURLParameters();

  jsonretstr = "{ \"Value\": [1], ";
  jsonretstr = jsonretstr + "\"ClientTransactionID\": " + String(ClientTransactionID) + ", ";
  jsonretstr = jsonretstr + "\"ServerTransactionID\": " + String(ServerTransactionID) + " }";

  dbgsrvr_print("get_man_apiversions: ");
  dbgsrvr_println(jsonretstr);

  // send_reply builds http header, sets content type, 
  // and then sends jsonretstr
  send_reply(200, APPJSON, jsonretstr);
}


//-----------------------------------------------------------------------------
// GET_MAN_DESCRIPTION()
// 192.168.0.142:4040/management/v1/description?ClientID=1&ClientTransactionID=2
// "ServerName": "myFP2ESP32", "Manufacturer": "R Brown", "ManufacturerVersion": "1.4", "Location": "New Zealand"
// Returns information that applies to all devices available at this port
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_man_description() {
  String jsonretstr = "";
  dbgsrvr_println("uri: /management/v1/description");

  ServerTransactionID++;
  ErrorNumber = 0;
  ErrorMessage = "";
  getURLParameters();

  jsonretstr = "{ \"Value\": " + String(_MANAGEMENTINFO) + ", ";
  jsonretstr = jsonretstr + "\"ClientTransactionID\": " + String(ClientTransactionID) + ", ";
  jsonretstr = jsonretstr + "\"ServerTransactionID\": " + String(ServerTransactionID) + " }";

  jsonretstr.replace("%SNUM%", _SERVERNAME);
  jsonretstr.replace("%VNUM%", _MANUFACTURERVERSION);
  dbgsrvr_print("get_man_description ");
  dbgsrvr_println(jsonretstr);
  send_reply(200, APPJSON, jsonretstr);
}


//-----------------------------------------------------------------------------
// GET_MAN_CONFIGUREDDEVICES()
// 192.168.0.142:4040/management/v1/configureddevices?ClientID=1&ClientTransactionID=2
// "Value":[{"DeviceName":"SVX102T", "DeviceType":"focuser", "DeviceNumber":0, "UniqueID":"7E239E71-D304-4E7E-ACDA-3FF2E2B68515"
// Returns an array of device description objects
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_man_configureddevices() {
  String jsonretstr = "";
  dbgsrvr_println("uri: /management/v1/configureddevices");

  ServerTransactionID++;
  ErrorNumber = 0;
  ErrorMessage = "";
  getURLParameters();

  jsonretstr = "{ \"Value\":[ { \"DeviceName\": \"" + String(DeviceName) + "\", \"DeviceType\": \"focuser\", \"DeviceNumber\": 0,\"UniqueID\": \"" + String(_ALPACA_GUID) + "\" } ],";
  jsonretstr = jsonretstr + "\"ClientTransactionID\": " + String(ClientTransactionID) + ", ";
  jsonretstr = jsonretstr + "\"ServerTransactionID\": " + String(ServerTransactionID) + " }";

  dbgsrvr_print("get_man_configureddevices ");
  dbgsrvr_println(jsonretstr);
  send_reply(200, APPJSON, jsonretstr);
}


//-----------------------------------------------------------------------------
// ALPACA API
// Puts will use parseURLargs()
// else use
// Check_ClientID_ClientTransactionID()
//-----------------------------------------------------------------------------


//-----------------------------------------------------------------------------
// void ALPACA_SERVER::put_action() { }
// Invokes the named device-specific action. Actions and SupportedActions are
// a standardised means for drivers to extend functionality beyond the built-in
// capabilities of the ASCOM device interfaces.
//
// This method should return an error message and NotImplementedException error
// number (0x400) if the driver just implements the standard ASCOM device
// methods and has no bespoke, unique, functionality.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::put_action() {
  /*
    curl -X PUT "192.168.0.142:4040/api/v1/focuser/0/action" -H "accept: application/json" -H "Content-Type: application/x-www-form-urlencoded" -d "ClientID=1&ClientTransactionID=1&Action=string&Parameters=string"

    Not implemented

  */
  String reply;

  // printMethodName(__func__);

  // TODO Replace with new method

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }

  // Allocate a temporary JsonDocument
  JsonDocument doc;

  // prepare the json response
  doc["ClientTransactionID"] = ClientTransactionID;
  doc["ServerTransactionID"] = ServerTransactionID;
  doc["ErrorNumber"] = 1024;
  doc["ErrorMessage"] = "Not implemented";

  if (serializeJson(doc, reply) == 0) {
    // serialize error
    reply = "Server encountered a serialize error";
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(INTERNAL_ERROR, TEXTPLAIN, reply);
  } else {
    // serialize okay, send response
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(REQUESTOK, APPJSON, reply);
  }
}


//-----------------------------------------------------------------------------
// void ALPACA_SERVER::put_commandblind() { }
// Transmits an arbitrary string to the device and does not wait for a response
//-----------------------------------------------------------------------------
void ALPACA_SERVER::put_commandblind() {
  /*
    curl -X PUT "192.168.0.142:4040/api/v1/focuser/0/commandblind" -H "accept: application/json" -H "Content-Type: application/x-www-form-urlencoded" -d "ClientID=1&ClientTransactionID=1&Action=string&Parameters=string"

    {"ClientTransactionID":1,"ServerTransactionID":16,"ErrorNumber":0,"ErrorMessage":""}

  */

  String reply;

  // printMethodName(__func__);

  parseURLargs();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  // Allocate a temporary JsonDocument
  JsonDocument doc;

  // prepare the json response
  doc["ClientTransactionID"] = ClientTransactionID;
  doc["ServerTransactionID"] = ServerTransactionID;
  doc["ErrorNumber"] = 0;
  doc["ErrorMessage"] = "";

  if (serializeJson(doc, reply) == 0) {
    // serialize error
    reply = "Server encountered a serialize error";
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(INTERNAL_ERROR, TEXTPLAIN, reply);
  } else {
    // serialize okay, send response
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(REQUESTOK, APPJSON, reply);
  }
}


//-----------------------------------------------------------------------------
// void ALPACA_SERVER::put_commandbool() { }
// Transmits an arbitrary string to the device and waits for a bool response
//-----------------------------------------------------------------------------
void ALPACA_SERVER::put_commandbool() {
  /*
    curl -X PUT "192.168.0.142:4040/api/v1/focuser/0/commandbool" -H "accept: application/json" -H "Content-Type: application/x-www-form-urlencoded" -d "ClientID=1&ClientTransactionID=1&Action=string&Parameters=string"
  
    reply   {"ClientTransactionID":1,"ServerTransactionID":15,"ErrorNumber":0,"ErrorMessage":"","Value":"True"}

  */
  String reply;

  // printMethodName(__func__);

  parseURLargs();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { dbgsrvr_println(reply); }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  // Allocate a temporary JsonDocument
  JsonDocument doc;

  // prepare the json response
  doc["ClientTransactionID"] = ClientTransactionID;
  doc["ServerTransactionID"] = ServerTransactionID;
  doc["ErrorNumber"] = 0;
  doc["ErrorMessage"] = "";
  doc["Value"] = "True";

  if (serializeJson(doc, reply) == 0) {
    // serialize error
    reply = "Server encountered a serialize error";
    if (_trace) {
      dbgsrvr_println(reply);
    }
    send_reply(INTERNAL_ERROR, TEXTPLAIN, reply);
  } else {
    // serialize okay, send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTOK, APPJSON, reply);
  }
}


//-----------------------------------------------------------------------------
// void ALPACA_SERVER::put_commandstring() { }
// Transmits an arbitrary string to the device and waits for a string response.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::put_commandstring() {
  /*
    curl -X PUT "192.168.0.142:4040/api/v1/focuser/0/commandstring" -H "accept: application/json" -H "Content-Type: application/x-www-form-urlencoded" -d "ClientID=1&ClientTransactionID=1&Action=string&Parameters=string"

    {"ClientTransactionID":1,"ServerTransactionID":13,"ErrorNumber":0,"ErrorMessage":"","Value":"Ok"}

  */
  String reply;

  // printMethodName(__func__);

  parseURLargs();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) 
      { dbgsrvr_println(reply); 
  }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  // Allocate a temporary JsonDocument
  JsonDocument doc;

  // prepare the json response
  doc["ClientTransactionID"] = ClientTransactionID;
  doc["ServerTransactionID"] = ServerTransactionID;
  doc["ErrorNumber"] = 0;
  doc["ErrorMessage"] = "";
  doc["Value"] = "Ok";

  if (serializeJson(doc, reply) == 0) {
    // serialize error
    reply = "Server encountered a serialize error";
    if (_trace) {
     dbgsrvr_println(reply); 
   }
    send_reply(INTERNAL_ERROR, TEXTPLAIN, reply);
  } else {
    // serialize okay, send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTOK, APPJSON, reply);
  }
}


//-----------------------------------------------------------------------------
// PUT_CONNECT
// HTTP_PUT /api/v1/focuser/0/connect
// Starts an asynchronous connect to the device.
// Platform 7 onward.
// The Connecting property will be true until device initialisation is complete.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::put_connect() {
  /*
    curl -X PUT "192.168.0.142:4040/api/v1/focuser/0/connect" -H "accept: application/json" -H "Content-Type: application/x-www-form-urlencoded" -d "ClientID=1&ClientTransactionID=1"
  
    reply   { "ClientTransactionID":1, "ServerTransactionID":12, "ErrorNumber":0, "ErrorMessage":"" }
  
  */

  // PUT arg - no arguments
  String reply;

  // printMethodName(__func__);
  
  parseURLargs();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\" }";

  _connecting = false;
  if (_ConnectedState == STATE_NOTCONNECTED) {
    _ConnectedState = STATE_CONNECTED;
  }
  if (_trace) { 
    dbgsrvr_println(reply); 
  }
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// GET_CONNECTED()
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_connected() {
  /*
    curl -X GET "http://192.168.0.142:4040/api/v1/focuser/0/connected?ClientID=1&ClientTransactionID=1234" -H "accept: application/json"

    url 192.168.0.142:4040/api/v1/focuser/0/connected?ClientID=1&ClientTransactionID=1234

    {"ClientTransactionID":1234,"ServerTransactionID":11,"ErrorNumber":0,"ErrorMessage":"","Value":true}

  */

  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  // Allocate a temporary JsonDocument
  JsonDocument doc;

  // prepare the json response
  doc["ClientTransactionID"] = ClientTransactionID;
  doc["ServerTransactionID"] = ServerTransactionID;
  doc["ErrorNumber"] = 0;
  doc["ErrorMessage"] = "";
  if (_ConnectedState == STATE_CONNECTED) {
    doc["Value"] = true;
  } else {
    doc["Value"] = false;
  }

  if (serializeJson(doc, reply) == 0) {
    // serialize error
    reply = "Server encountered a serialize error";
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(INTERNAL_ERROR, TEXTPLAIN, reply);
  } else {
    // serialize okay, send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTOK, APPJSON, reply);
  }
}


//-----------------------------------------------------------------------------
// PUT_CONNECTED()
// HTTP_PUT /api/v1/focuser/0/connected
// Deprecated in favour of the newer non-blocking connect and disconnect
// methods, with the new connecting property serving as the completion
// property.
// Sets the connected state of the device.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::put_connected() {
  /*
    curl -X PUT "192.168.0.142:4040/api/v1/focuser/0/connected" -H "accept: application/json" -H "Content-Type: application/x-www-form-urlencoded" -d "ClientID=77&ClientTransactionID=10&Connected=true"

    { "ClientTransactionID":10, "ServerTransactionID":10, "ErrorNumber":0, "ErrorMessage":"" }

  */
  // PUT arg is Connected=true | Connected=false
  String reply = "";

  // printMethodName(__func__);

  get_uri_args();
  parseURLargs();
  ServerTransactionID++;

  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) {
     dbgsrvr_println(reply); 
   }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }

  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) {
     dbgsrvr_println(reply); 
   }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";

  switch (_ConnectedArg) {
    case Is_Null:
      reply = "Missing argument";
      if (_trace) {
       dbgsrvr_println(reply); 
     }
      send_reply(REQUESTNOK, TEXTPLAIN, reply);
      return;
      break;

    case Is_True:
      _ConnectedState = true;
      reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\" }";
      break;

    case Is_False:
      _ConnectedState = false;
      reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\" }";
      break;

    case Is_Invalid:
    default:
      reply = "Invalid argument";
      if (_trace) { 
        dbgsrvr_println(reply); 
      }
      send_reply(REQUESTNOK, TEXTPLAIN, reply);
      return;
      break;
  }

  // send response
  if (_trace) { 
    dbgsrvr_println(reply); 
  }
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_connecting()
// HTTP_GET /api/v1/focuser/0/connecting
// This is the correct property for determing when the non-blocking methods
// Connect() or Disconnect() have completed. Completion is when Connecting becomes
// False after calling either of these methods.
//
// Platform 7 onward. Returns true while the device is connecting or disconnecting.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_connecting() {
  /*
    curl -X GET "http://192.168.0.142:4040/api/v1/focuser/0/connecting?ClientID=1&ClientTransactionID=1234" -H "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/connecting?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":9, "ErrorNumber":0, "ErrorMessage":"", "Value":false }

  */

  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", \"Value\":false }";
  // send response
  if (_trace) { 
    dbgsrvr_println(reply); 
  }
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// GET_DESCRIPTION()
// HTTP_GET /api/v1/focuser/0/description
// This describes the device. The description length must be a maximum of 64
// characters so that it can be used in FITS image headers, which are limited
// to 80 characters including the header name.
//
// Description of the device such as manufacturer and model number. Any ASCII
// characters may be used.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_description() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/description?ClientID=1&ClientTransactionID=1234" -H "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/description?ClientID=1&ClientTransactionID=1234 

    reply   { "ClientTransactionID":1234, "ServerTransactionID":8, "ErrorNumber":0, "ErrorMessage":"", "Value":"Alpaca myFP2ESP32 Driver v1_5" }

  */

  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  reply += "\"Value\":\"" + String(_DRIVERINFO) + "\" }";

  // send response
  if (_trace) { 
    dbgsrvr_println(reply); 
  }
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// GET_DEVICESTATE()
// Returns the device's operational state in a single call.
// HTTP_GET /api/v1/focuser/0/devicestate
// Returns
//   List of StateValue objects representing the operational properties of this
//     device. See What is the “read all” feature and what are its rules?.
//
// Return type
//   List
//
// This device must return the following operational properties if they are
// known:
//   IsMoving
//   Position
//   Temperature
//   TimeStamp
//
// Platform 7 onward. Devices must return all operational values that are
// definitively known but can omit entries where values are unknown. Devices
// must NOT throw exceptions / return errors when values are not known.
//
// An empty list must be returned if no values are known. Client Applications
// must expect that, from time to time, some operational state values may not
// be present in the device response and must be prepared to handle values
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_devicestate() {
  /*
    curl -X GET "http://192.168.0.142:4040/api/v1/focuser/0/devicestate?ClientID=123&ClientTransactionID=1234" -H "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/devicestate?ClientID=123&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":7, "ErrorNumber":0, "ErrorMessage":"", "Value":[ "Items": { "Name":"IsMoving", "Value":false, "Name":"Position", "Value":2776, "Name":"Temperature", "Value":20.00} ] }
  
  */

  String reply;
  static bool imstate;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":" + String(ErrorNumber) + ", ";
  reply += "\"ErrorMessage\":\"" + ErrorMessage + "\", ";
  reply += "\"Value\":[ \"Items\": { ";
  reply += "\"Name\":\"IsMoving\", \"Value\":";
  portENTER_CRITICAL(&isMovingMux);
  imstate = isMoving;
  portEXIT_CRITICAL(&isMovingMux); 
  if (imstate) {
    reply += "true, ";
  } else {
    reply += "false, ";
  }
  reply += "\"Name\":\"Position\", \"Value\":" + String(driverboard->getposition()) + ", ";
  reply += "\"Name\":\"Temperature\", \"Value\":" + String(temp, 2);
  reply += "} ] }";

    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}

//-----------------------------------------------------------------------------
// PUT_DISCONNECT
// New Method
//-----------------------------------------------------------------------------
void ALPACA_SERVER::put_disconnect() {
  /*
    curl -X PUT "http://192.168.0.142:4040/api/v1/focuser/0/disconnect" -H "accept: application/json" -H "Content-Type: application/x-www-form-urlencoded" -d "ClientID=1&ClientTransactionID=1"

    reply   { "ClientTransactionID":1, "ServerTransactionID":6, "ErrorNumber":0, "ErrorMessage":"" }

  */
  // The PUT arg is "", uri is disconnect, so no arg required
  String reply;

  // printMethodName(__func__);

  parseURLargs();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  _ConnectedState = false;
  _connecting = false;

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\" }";

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}

//-----------------------------------------------------------------------------
// get_driverinfo()
// HTTP_GET /api/v1/focuser/0/driverinfo
// This string may contain line endings and may be hundreds to thousands of
// characters long. It is intended to display detailed information on the
// driver, including version and copyright data. See the Description property
// for information on the device itself. To get the driver version in a
// parse-able string, use the DriverVersion property.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_driverinfo() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/driverinfo?ClientID=1&ClientTransactionID=1234" -H "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/driverinfo?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":5, "ErrorNumber":0, "ErrorMessage":"", "Value":"myESP32Focuser v321 (c) R Brown 2025" }

  */

  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  reply += "\"Value\":\"myESP32Focuser v321 (c) R Brown 2025\" }";

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_driverversion()
// String containing only the major and minor version of the driver.
// HTTP_GET /api/v1/focuser/0/driverversion
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_driverversion() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/driverversion?ClientID=1&ClientTransactionID=1234" -H "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/driverversion?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":4, "ErrorNumber":0, "ErrorMessage":"", "Value":"1.5" }

  */

  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  reply += "\"Value\":\"" + String(_SERVER_VERSION) + "\" }";
  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_interfaceversion()
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_interfaceversion() {
  /* 
    curl -X GET "http://192.168.0.142:4040/api/v1/focuser/0/interfaceversion?ClientID=1&ClientTransactionID=1234" -H "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/interfaceversion?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":3, "ErrorNumber":0, "ErrorMessage":"", "Value":3 }

  */
  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  reply += "\"Value\":" + String(INTERFACEVERSION) + " }";

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_name()
// DeviceName
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_name() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/name?ClientID=1&ClientTransactionID=1234" -H "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/name?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":2, "ErrorNumber":0, "ErrorMessage":"", "Value":"SVX102T" }

  */

  // DeviceName
  String reply;

  // printMethodName(__func__);

  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  reply += "\"Value\":\"" + String(DeviceName) + "\" }";

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_supportedactions()
// Returns the list of action names supported by this driver.
// Recommended over (now) deprecated CommandBlind(), CommandBool(), and
// CommandString() as more flexible extension mechanic.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_supportedactions() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/supportedactions?ClientID=1&ClientTransactionID=1234" -H "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/supportedactions?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":1, "ErrorNumber":0, "ErrorMessage":"", "Value": [ "absolute", "ismoving", "maxstep", "maxincrement", "position", "stepsize", "tempcomp", "tempcompavailable", "temperature", "move", "halt" ] }

  */

  String reply;

  // printMethodName(__func__);
  dbgsrvr_println("ALPACA_SERVER::get_supportedactions()");
  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    dbgsrvr_println("error ClientID");
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    dbgsrvr_println("error ClientTransactionID");
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  // add supported actions
  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":" + String(ErrorNumber) + ", ";
  reply += "\"ErrorMessage\":\"" + ErrorMessage + "\", ";
  reply += "\"Value\": [ \"absolute\", \"ismoving\", \"maxstep\", \"maxincrement\", \"position\", \"stepsize\", \"tempcomp\", \"tempcompavailable\", \"temperature\", \"move\", \"halt\" ] }";

    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_absolute()
// 192.168.0.142:4040/api/v1/focuser/0/absolute?ClientID=1&ClientTransactionID=1234
// { "ClientTransactionID":1234, "ServerTransactionID":12, "ErrorNumber":0, "ErrorMessage":"", "Value":true }
// Indicates whether the focuser is capable of absolute position
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_absolute() {
  String reply = "";

  dbgsrvr_println("uri: /api/v1/focuser/0/absolute");

  ServerTransactionID++;
  // the reurn value is the value of ClientID
  int val = getArg("ClientID");
  if (val == 0) {
    // handled by getArg()
    return;
  } 
  else {
    // ok
    ClientID = val;
  }

  val = getArg("ClientTransactionID");
  if (val == 0) {
    // handled by getArg()
    return;
  } 
  else {
    // ok
    ClientTransactionID = val;
  }

  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", \"Value\":true }";

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_ismoving()
// 192.168.0.142:4040/api/v1/focuser/0/ismoving?ClientID=1&ClientTransactionID=1234
// { "ClientTransactionID":1234, "ServerTransactionID":49, "ErrorNumber":0, "ErrorMessage":"", "Value":false }
// Indicates whether the focuser is currently moving.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_ismoving() {


// TODO and all methods from here!!!!!!!

  static bool imstate;
  String reply = "";

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  portENTER_CRITICAL(&isMovingMux);
  imstate = isMoving;
  portEXIT_CRITICAL(&isMovingMux); 
  if (imstate) {
    reply += "\"Value\":true }";
  } else {
    reply += "\"Value\":false }";
  }

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_maxincrement()
// Returns the focuser's maximum increment size.
// The maximum number of steps the motor can move in a single command
// If a client wants to send a large move request, then the client will break
// the move down into each move of maxincrement and keep going till
// the position is at the requested position.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_maxincrement() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/maxincrement?ClientID=1&ClientTransactionID=1234" -H  "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/maxincrement?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":48, "ErrorNumber":0, "ErrorMessage":"", "Value":20000 }

  */

  String reply = "";

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  reply += "\"Value\":" + String(ControllerData->get_maxstep()) + " }";

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_maxstep()
// Returns the focuser's maximum position.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_maxstep() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/maxstep?ClientID=1&ClientTransactionID=1234" -H  "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/maxstep?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":47, "ErrorNumber":0, "ErrorMessage":"", "Value":20000 }

  */

  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  reply += "\"Value\":" + String(ControllerData->get_maxstep()) + " }";

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_position()
// Returns the focuser's current position.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_position() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/position?ClientID=1&ClientTransactionID=1234" -H  "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/position?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":46, "ErrorNumber":0, "ErrorMessage":"", "Value":2776 }

  */

  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  reply += "\"Value\":" + String(driverboard->getposition()) + " }";

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_stepsize()
// Returns the focuser's step size.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_stepsize() {
  /*

  curl -X GET "192.168.0.142:4040/api/v1/focuser/0/stepsize?ClientID=1&ClientTransactionID=1234" -H  "accept: application/json"
  
  browser 192.168.0.142:4040/api/v1/focuser/0/stepsize?ClientID=1&ClientTransactionID=1234

  reply   { "ClientTransactionID":1234, "ServerTransactionID":44, "ErrorNumber":0, "ErrorMessage":"", "Value":32.1 }

  */

  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }

  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  // Allocate a temporary JsonDocument
  JsonDocument doc;

  // prepare the json response
  doc["ClientTransactionID"] = ClientTransactionID;
  doc["ServerTransactionID"] = ServerTransactionID;
  doc["ErrorNumber"] = 0;
  doc["ErrorMessage"] = "";
  doc["Value"] = ControllerData->get_stepsize();

  if (serializeJson(doc, reply) == 0) {
    // serialize error
    reply = T_SERIALIZEERROR;
    send_reply(INTERNAL_ERROR, TEXTPLAIN, reply);
  } else {
    // serialize okay, send response
    send_reply(REQUESTOK, APPJSON, reply);
  }
}


//-----------------------------------------------------------------------------
// get_tempcomp()
// Get temp comp state
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_tempcomp() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/tempcomp?ClientID=1&ClientTransactionID=1234" -H  "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/tempcomp?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":43, "ErrorNumber":0, "ErrorMessage":"", "Value":false }

  */

  String reply;

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  if (tempcomp_state) {
    reply += "\"Value\":true }";
  } else {
    reply += "\"Value\":false }";
  }

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// put_tempcomp()
// Sets the device's temperature compensation mode.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::put_tempcomp() {
  /*
  If tempcomp_available = False
  tempcomp_available FALSE: cannot set tempcomp_state
  If tempcomp_available = True

  curl -X PUT "192.168.0.142:4040/api/v1/focuser/0/tempcomp" -H "accept: application/json" -H "Content-Type: application/x-www-form-urlencoded" -d "ClientID=7&ClientTransactionID=1234&TempComp=true"

   reply   { "ClientTransactionID":1234, "ServerTransactionID":20, "ErrorNumber":0, "ErrorMessage":"" }

  */

  // check tempcomp
  // global focuser vars tempcomp_state and tempcomp_available
  // The PUT arg is TempComp=True or TempComp=False (check for Null and Invalid)
  String reply = "";

  // printMethodName(__func__);

  parseURLargs();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{\"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";

  switch (_TempCompArg) {
    case Is_True:
      if (tempcomp_available) {
        if (_trace) {
          dbgsrvr_println("tempcomp_available TRUE: set tempcomp_state True");
        }
        reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\" }";
        tempcomp_state = true;
        if (_trace) { dbgsrvr_println(reply); }
        send_reply(REQUESTOK, APPJSON, reply);
      } else {
        if (_trace) {
          dbgsrvr_println("Error: tempcomp_available FALSE: cannot set tempcomp_state to True");
        }
        //reply = "tempcomp_available FALSE: cannot set tempcomp_state";
        reply += "\"ErrorNumber\":1024, \"ErrorMessage\":\"Error: tempcomp_available FALSE: cannot set tempcomp_state to True\" }";
        tempcomp_state = false;
        if (_trace) { 
          dbgsrvr_println(reply); 
        }    
        //send_reply(REQUESTNOK, TEXTPLAIN, reply);
        send_reply(REQUESTOK, APPJSON, reply);
      }
      break;

    case Is_False:
      reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\" }";
      tempcomp_state = false;
      if (_trace) { 
        dbgsrvr_println(reply); 
      }    
      send_reply(REQUESTOK, APPJSON, reply);
      break;

    case Is_Null:
    default:
      reply = "Missing or Invalid argument";
      tempcomp_state = false;
      if (_trace) { 
        dbgsrvr_println(reply); 
      }    
      send_reply(REQUESTNOK, TEXTPLAIN, reply);
      break;
  }
}

//-----------------------------------------------------------------------------
// get_tempcompavailable()
// Indicates whether the focuser has temperature compensation.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_tempcompavailable() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/tempcompavailable?ClientID=1&ClientTransactionID=1234" -H "accept: application/json"

    browser  192.168.0.142:4040/api/v1/focuser/0/tempcompavailable?ClientID=1&ClientTransactionID=1234

    reply   { "ClientTransactionID":1234, "ServerTransactionID":41, "ErrorNumber":0, "ErrorMessage":"", "Value":false }

  */

  String reply = "";

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";  
  if (tempcomp_available) {
    reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", \"Value\":true }";
  } 
  else {
    reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", \"Value\":false }";
  }
  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// get_temperature()
// Returns the focuser's current temperature.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_temperature() {
  /*
    curl -X GET "192.168.0.142:4040/api/v1/focuser/0/temperature?ClientID=1&ClientTransactionID=1234" -H  "accept: application/json"

    browser 192.168.0.142:4040/api/v1/focuser/0/temperature?ClientID=1&ClientTransactionID=1234
    
    reply   { "ClientTransactionID":1234, "ServerTransactionID":42, "ErrorNumber":0, "ErrorMessage":"", "Value":20.00 }
  
  */
  String reply = "";

  // printMethodName(__func__);

  get_uri_args();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  reply = "{ \"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\", ";
  reply += "\"Value\":" + String(temp, 2) + " }";

  // send response
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// put_halt()
// Immediatley stops focuser motion.
//-----------------------------------------------------------------------------
void ALPACA_SERVER::put_halt() {
  /*
    curl -X PUT "192.168.0.142:4040/api/v1/focuser/0/halt" -H "accept: application/json" -H "Content-Type: application/x-www-form-urlencoded" -d "ClientID=1&ClientTransactionID=2"

    reply   {"ClientTransactionID": 1, "ServerTransactionID": 1, "ErrorNumber": 0, "ErrorMessage": "" }

  */

  // reply should be
  // { "ClientTransactionID": 456, "ServerTransactionID": 678, "ErrorNumber": 0, "ErrorMessage" : "" }
  // or
  // { "ClientTransactionID": 456, "ServerTransactionID": 678, "ErrorNumber": ALPACA_INVALIDVALUE, "ErrorMessage" : "reasonwhy" }

  // The PUT arg is not specified (Only ClientID and ClientTransactionID)
  String reply = "";

  // printMethodName(__func__);

  //parseURLargs();
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  // Halt 
  if (_trace) {
    dbgsrvr_println("Alpaca:Focuser : Halt");
  }
  portENTER_CRITICAL(&halt_alertMux);
  halt_alert = true;
  portEXIT_CRITICAL(&halt_alertMux);

  reply = "{\"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
  reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
  reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\" }";
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
  send_reply(REQUESTOK, APPJSON, reply);
}


//-------------------------------------------------------------------------------
// put_move()
// Moves the focuser to a new position.
//-------------------------------------------------------------------------------
void ALPACA_SERVER::put_move() {
  static bool imstate;
  
  /*
    curl -X PUT "http://192.168.0.142:4040/api/v1/focuser/0/move" -H  "accept: application/json" -H  "Content-Type: application/x-www-form-urlencoded" -d "Position=1000&ClientID=22&ClientTransactionID=33"

    reply   { "ClientTransactionID": 1, "ServerTransactionID": 1, "ErrorNumber": 0, "ErrorMessage": "string" }
    
    If an attempt is made to move the focuser beyond these limits (0 and maxStep), it will automatically stop at the focuser limits (0 and maxStep).
    pos < 0 stop at 0
    pos > maxStep stop at maxStep
  */

  // the PUT arg is Position
  String reply = "";

  // printMethodName(__func__);

  parseURLargs();  // when validating Position, sets _PositionArg
  ServerTransactionID++;
  if (!parseClientID()) {
    // error ClientID
    reply = String(TClientIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  if (!parseClientTransactionID()) {
    // error ClientTransactionID
    reply = String(TClientTransactionIDNotValid);
    if (_trace) { 
      dbgsrvr_println(reply); 
    }    
    send_reply(REQUESTNOK, TEXTPLAIN, reply);
    return;
  }
  printIDs(ClientID, ClientTransactionID, ServerTransactionID);

  // _PositionArg holds parse result of arg Position
  // Position copied into _pos
  // The focuser can step between 0 and MaxStep. If an attempt
  // is made to move the focuser beyond these limits, it will
  // automatically stop at the limit.

  switch (_PositionArg) {
    case Is_Null:
      reply = "Missing argument";
      if (_trace) { 
        dbgsrvr_print("Move: _PositionArg Is_Null. Position = ");
        dbgsrvr_println(_pos);
        dbgsrvr_println(reply); 
      }    
      send_reply(REQUESTNOK, TEXTPLAIN, reply);
      return;
      break;

    case Is_Negative:
      reply = "argument contains '-' negative";
      if (_trace) {
        dbgsrvr_print("Move: _PositionArg Is_Negative. Position = ");
        dbgsrvr_println(_pos);
        dbgsrvr_println(reply);
      }
      send_reply(REQUESTNOK, TEXTPLAIN, reply);
      return;
      break;

    case Is_Space:
      reply = "argument contains ' ' space";
      if (_trace) {
        dbgsrvr_print("Move: _PositionArg Is_Space. Position = ");
        dbgsrvr_println(_pos);
        dbgsrvr_println(reply);
      }
      send_reply(REQUESTNOK, TEXTPLAIN, reply);
      return;
      break;

    case Is_Invalid:
      reply = "argument invalid";
      if (_trace) {
        dbgsrvr_print("Move: _PositionArg Is_Invalid. Position = ");
        dbgsrvr_println(_pos);
        dbgsrvr_println(reply);
      }
      send_reply(REQUESTNOK, TEXTPLAIN, reply);
      return;
      break;

    case Is_Valid:
      if (_trace) {
        dbgsrvr_print("arg is valid. Position = ");
        dbgsrvr_println(_pos);
        dbgsrvr_println(reply);
      }
      break;

    default:
      reply = "Invalid argument";
      if (_trace) {
        dbgsrvr_println(reply); 
      }
      send_reply(REQUESTNOK, TEXTPLAIN, reply);
      return;
      break;
  }

  // dest position in _pos

  // check if focuser is moving
  portENTER_CRITICAL(&isMovingMux);
  imstate = isMoving;
  portEXIT_CRITICAL(&isMovingMux);   
  if (imstate) {
    reply = "{\"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
    reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";
    reply += "\"ErrorNumber\":1025, \"ErrorMessage\":\"Focuser is moving\" }";
    // send response
    if (_trace) {
      dbgsrvr_println(reply); 
    }
    send_reply(REQUESTOK, APPJSON, reply);
    return;
  }

  // get focuser current position
  long cpos = driverboard->getposition();

  // check for move above maxStep

    reply = "{\"ClientTransactionID\":" + String(ClientTransactionID) + ", ";
    reply += "\"ServerTransactionID\":" + String(ServerTransactionID) + ", ";  
    if (_pos > ControllerData->get_maxstep()) {
      reply += "\"ErrorNumber\":1025, \"ErrorMessage\":\"Move request cancelled. Move to > maxStep not allowed\" }";
      // send response
      if (_trace) { 
         dbgsrvr_println(reply); 
       }
      send_reply(REQUESTOK, APPJSON, reply);
      return;
  } else {
    reply += "\"ErrorNumber\":0, \"ErrorMessage\":\"\" }";
    if (_trace) {
      dbgsrvr_println("put_move ");
      dbgsrvr_print("Target ");
      dbgsrvr_println(_pos);
      printreply(reply);
    }
    // send response    
    send_reply(REQUESTOK, APPJSON, reply);

    // lets go!
    ftargetPosition = _pos;
  }
}


//-----------------------------------------------------------------------------
// get_notfound()
// The device did not understand which operation was being requested or
// insufficient information was given to complete the operation. Check the
// error message for detailed information.
// 400  "text/plain"
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_notfound() {
  String message = T_NOTFOUND;
  String reply = "";

  // printMethodName(__func__);

  message += "URI: ";
  message += _alpacaserver->uri();

  // check for favicon.ico request
  String p = _alpacaserver->uri();
  if (_trace) {
    dbgsrvr_println(p);
  }
  if (p == "/favicon.ico") {
    File ifile = LittleFS.open("/favicon.ico", "r");
    if (_trace) {
      dbgsrvr_println("send favicon.ico");
    }
    _alpacaserver->sendHeader("Content-Disposition", "attachment; filename=favicon.ico;");
    _alpacaserver->streamFile(ifile, "image/x-icon");
    if (_trace) {
      dbgsrvr_println("favicon.ico sent");
    }
    return;
  }

  message += "\nMethod: ";
  switch (_alpacaserver->method()) {
    case HTTP_GET: message += "GET"; break;
    case HTTP_POST: message += "POST"; break;
    case HTTP_PUT: message += "PUT"; break;
    case HTTP_DELETE: message += "DELETE"; break;
    default: message += "UNKNOWN_METHOD: " + String(_alpacaserver->method()); break;
  }

  message += "\nArguments: ";
  message += _alpacaserver->args();
  message += "\n";
  for (uint8_t i = 0; i < _alpacaserver->args(); i++) {
    message += " " + _alpacaserver->argName(i) + ": " + _alpacaserver->arg(i) + "\n";
  }

  reply = message;
  if (_trace) {
    dbgsrvr_print("get_notfound ");
    dbgsrvr_println(reply);
  }
  send_reply(REQUESTNOK, APPJSON, reply);
}


//-----------------------------------------------------------------------------
// XHTML SUPPORT
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// GET HEAP AND SEND TO WEB CLIENT
//-----------------------------------------------------------------------------
void ALPACA_SERVER::get_heap() {
  // Send heap value to client
  _alpacaserver->send(REQUESTOK, TEXTHTML, String(ESP.getFreeHeap()));
}

// -------------------------------------------------------
// GET SYSTEM UPDATE TIME SEND TO CLIENT
// -------------------------------------------------------
void ALPACA_SERVER::get_sut() {
  // Send sut value to client
  get_systemuptime();
  _alpacaserver->send(REQUESTOK, TEXTPLAIN, systemuptime);
}


// -------------------------------------------------------
// ALPACA SERVER END
// -------------------------------------------------------

// -------------------------------------------------------
// myFP2E32Dev WEB SERVER CLASS METHODS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// Index, Move and Preset forms
// Default Configuration
// web_server.cpp
// -------------------------------------------------------


// -------------------------------------------------------
// IMPORTANT: READ THIS
// -------------------------------------------------------
// If you intend to use the Web Server to control the 
// focuser, you must use the NETSCAPE WEB BROWSER. Any 
// reported issues that occur when using NETSCAPE can be 
// reported and fixes/updates provided.
//
// There are a number of issues in using EDGE, due to
// Page caching and page responses. No help is available 
// when problems occur if you are using EDGE, and you 
// are recommended to use NETSCAPE (MOZILLA).


// -------------------------------------------------------
// Includes
// -------------------------------------------------------
#include <Arduino.h>
#include "config.h"  // includes boarddefs.h and defines.h

#include <WiFi.h>
#include "FS.h"
#include <LittleFS.h>
#include <WebServer.h>


// -------------------------------------------------------
// DEBUGGING
// CAUTION: DO NOT ENABLE DEBUGGING INFORMATION
// To see debug messages
//    uncomment WEBSERVER_PRINT 1 below
//    reprogram controller
//    Enable and Start Debug Server
//    If output is to Port,
//        Use app myDebugLogger set to TCP/IP interface
//    If output is to Serial,
//        Use app myDebugLogger set to Serial interface
// -------------------------------------------------------
// Remove comment to send debug messages to Debug Server
//#define WEBSERVER_PRINT 1

#ifdef WEBSERVER_PRINT
#define websrvr_print(fmt)    dbgsrvr_print(fmt)
#define websrvr_println(fmt)  dbgsrvr_println(fmt)
#else
#define websrvr_print(fmt)
#define websrvr_println(fmt)
#endif


// --------------------------------------------------------
// EXTERN CLASSES
// --------------------------------------------------------
#include "web_server.h"
extern WEB_SERVER *websrvr;

// ControllerData
#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

// Driver board
#include "driver_board.h"
extern DRIVER_BOARD *driverboard;

// Temperature probe
#include "temp_probe.h"
extern TEMP_PROBE *tempprobe;


// -------------------------------------------------------
// EXTERNS
// -------------------------------------------------------
// referenced via defines.h


// -------------------------------------------------------
// DEFINES
// -------------------------------------------------------
#define T_INDEX " /index.html "
#define T_MOVE " /move.html "
#define T_PRESETS "/presets.html "

#define WSINDEXPGSIZE   6272  // 5906
#define WSMOVEPGSIZE    4608  // 4407
#define WSPRESETSPGSIZE 6784  // 6509

bool wsindex_type;
bool wsmove_type;
bool wspresets_type;


// -------------------------------------------------------
// CLASS
// -------------------------------------------------------
WEB_SERVER::WEB_SERVER() {
  _loaded = STATE_NOTLOADED;
  websrvr_status = STATUS_STOPPED;
}

// -------------------------------------------------------
// CREATE AND START THE WEBSERVER
// -------------------------------------------------------
bool WEB_SERVER::start() {
  bootmsg_print("WEB_SERVER ");
  bootmsg_println(__func__);
  
  if (filesystemloaded == STATE_NOTLOADED) {
      bootmsg_print(T_ERROR);
      bootmsg_println(T_NOFILESYSTEM);
      reboot_esp32(2000, false);
  }
    
  // prevent start server if already started
  if (_loaded == STATE_LOADED) {
    websrvr_println(T_RUNNING);
    return true;
  }

  // if server is not enabled then return
  if (ControllerData->get_websrvr_enable() == STATE_DISABLED) {
    websrvr_println(T_DISABLED);
    return false;
  }

  // create instance of web server
  _web_server = new WebServer(ControllerData->get_websrvr_port());

  // Web pages
  websrvr_println(T_SETLINKS);
  _web_server->on("/", HTTP_GET, []() {
    wsindex_type = GeT;
    websrvr->get_index();
  });

  _web_server->on("/", HTTP_POST, []() {
    wsindex_type = PosT;
    websrvr->get_index();
  });

  _web_server->on("/index", HTTP_GET, []() {
    wsindex_type = GeT;
    websrvr->get_index();
  });

  _web_server->on("/index", HTTP_POST, []() {
    wsindex_type = PosT;
    websrvr->get_index();
  });

  _web_server->on("/move", HTTP_GET, []() {
    wsmove_type = GeT;
    websrvr->get_move();
  });

  _web_server->on("/move", HTTP_POST, []() {
    wsmove_type = PosT;
    websrvr->get_move();
  });

  _web_server->on("/presets", HTTP_GET, []() {
    wspresets_type = GeT;
    websrvr->get_presets();
  });

  _web_server->on("/presets", HTTP_POST, []() {
    wspresets_type = PosT;
    websrvr->get_presets();
  });

  // XHTML

  _web_server->on("/po", HTTP_GET, []() {
    websrvr->get_position();
  });  // Position

  _web_server->on("/im", HTTP_GET, []() {
    websrvr->get_ismoving();
  });  // IsMoving

  _web_server->on("/ta", HTTP_GET, []() {
    websrvr->get_targetposition();
  });  // Target Position

  _web_server->on("/tm", HTTP_GET, []() {
    websrvr->get_temperature();
  });  // Temperature

  _web_server->on("/pa", HTTP_GET, []() {
    websrvr->get_park();
  });  // Park

  _web_server->on("/cp", HTTP_GET, []() {
    websrvr->get_coilpower();
  });  // Coil Power

  _web_server->on("/he", HTTP_GET, []() {
    websrvr->get_heap();
  });  // Free Heap Size

  _web_server->on("/su", HTTP_GET, []() {
    websrvr->get_sut();
  });  // System Up Time

  // not found
  _web_server->onNotFound([]() {
    websrvr->get_notfound();
  });

  _web_server->begin();
  _loaded = STATE_LOADED;
  websrvr_status = STATUS_RUNNING;
  websrvr_println(T_RUNNING);
  return true;
}

// -------------------------------------------------------
// STOP WEB SERVER
// This will stop and delete the _webserver
// This must be done because start() creates _webserver
// -------------------------------------------------------
void WEB_SERVER::stop(void) {
  bootmsg_print("WEB_SERVER ");
  bootmsg_println(__func__);

  if (websrvr_status == STATUS_RUNNING) {
    _web_server->stop();
  }
  websrvr_status = STATUS_STOPPED;
  delete _web_server;
  _loaded = STATE_NOTLOADED;
  websrvr_println(T_STOPPED);
}

// -------------------------------------------------------
// CHECKS FOR ANY NEW CLIENTS OR EXISTING CLIENT REQUESTS
// -------------------------------------------------------
void WEB_SERVER::loop(bool parked) {
  // avoid a crash
  if (_loaded == STATE_NOTLOADED) {
    return;
  }
  _parked = parked;
  _web_server->handleClient();
}

// -------------------------------------------------------
// SEND PAGE ERROR TO CLIENT
// -------------------------------------------------------
void WEB_SERVER::Send_NoPage(void) {
    websrvr_println(T_FILENOTFOUND);
    _web_server->sendHeader("Cache-Control", "no-cache");
    _web_server->send(PAGENOT_FOUND, TEXTHTML, H_FILENOTFOUNDSTR);
}

// -------------------------------------------------------
// SEND A REDIRECT PG TO CLIENT
// -------------------------------------------------------
void WEB_SERVER::send_redirect(String pg) {
  _web_server->sendHeader("Location", pg);
  _web_server->send(REDIRECT);
}

// -------------------------------------------------------
// HANDLER FOR /index
// -------------------------------------------------------
void WEB_SERVER::get_index(void) {
  bool imstate;

  String WSpg;
  String tmp;

  websrvr_println(__func__);
  WSpg.reserve(WSINDEXPGSIZE);

  if (wsindex_type == PosT) {
    websrvr_println(T_POST);

    // if set focuser position
    tmp = _web_server->arg("setpos");
    if (tmp != "") {
      // set new position only: this is NOT a move
      String fp = _web_server->arg("pos");
      if (fp != "") {
        long tp = fp.toInt();
        // range check the new position
        RangeCheck( &tp, 0L, ControllerData->get_maxstep());
        ftargetPosition = tp;
        driverboard->setposition(ftargetPosition);
        ControllerData->set_fposition(ftargetPosition);
        goto Get_Handler;
      }
    }

    // if goto focuser position
    tmp = _web_server->arg("gotopos");
    if (tmp != "") {
      String fp = _web_server->arg("pos");
      if (fp != "") {
        long tp = (long) fp.toInt();
        // range check the new position
        RangeCheck( &tp, 0L, ControllerData->get_maxstep());
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if update of maxsteps
    tmp = _web_server->arg("setmax");
    if (tmp != "") {
      String newmaxpos = _web_server->arg("max");
      if (newmaxpos != "") {
        long cpos = driverboard->getposition();
        long tp = newmaxpos.toInt();
        RangeCheck( &tp, cpos, FOCUSERUPPERLIMIT);
        ControllerData->set_maxstep(tp);
      }
      goto Get_Handler;
    }

    // if update Temperature Unit C/F
    tmp = _web_server->arg("tem");
    if (tmp != "") {
      if (tmp == "ce") {
        ControllerData->set_tempmode(CELSIUS);
      } 
      else if (tmp == "fa") {
        ControllerData->set_tempmode(FAHRENHEIT);
      }
      goto Get_Handler;
    }

    // if update coilpower
    tmp = _web_server->arg("cpr");
    if (tmp != "") {
      if (tmp == TLC_ON) {
        ControllerData->set_coilpower_enable(STATE_ENABLED);
        driverboard->enablemotor();
      } 
      else if (tmp == TLC_OFF) {
        ControllerData->set_coilpower_enable(STATE_DISABLED);
        driverboard->releasemotor();
      }
      goto Get_Handler;
    }

    // update motorspeed
    tmp = _web_server->arg("ms");
    if (tmp != "") {
      int mspd = tmp.toInt();
      RangeCheck(&mspd, SLOW, FAST);
      ControllerData->set_motorspeed(mspd);
      goto Get_Handler;
    }

    // park enable on, off
    tmp = _web_server->arg("park");
    if (tmp != "") {
      if (tmp == TLC_ON) {
        ControllerData->set_park_enable(STATE_ENABLED);
      } 
      else if (tmp = TLC_OFF) {
        ControllerData->set_park_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // if update reverse direction
    tmp = _web_server->arg("rd");
    if (tmp != "") {
      if (tmp == TLC_ON) {
        ControllerData->set_reverse_enable(STATE_ENABLED);
      } 
      else if (tmp == TLC_OFF) {
        ControllerData->set_reverse_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // if a HALT request
    tmp = _web_server->arg("ha");
    if (tmp != "") {
      bool imstate;
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux); 
      if (imstate) {
        portENTER_CRITICAL(&halt_alertMux);
        halt_alert = true;
        portEXIT_CRITICAL(&halt_alertMux);
        ftargetPosition = driverboard->getposition();
        goto Get_Handler;
      }
      else {
        websrvr_println(_NotmovingHaltmsg);
      }
    }    
  } // end of post

Get_Handler:
  websrvr_println(Openmsg);
  File file = LittleFS.open("/index.html", "r");
  if (!file) {
    websrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    websrvr_println(Readmsg);
    WSpg = file.readString();
    file.close();

    // Web page colors
    WSpg.replace(T_TXC, TextColor);
    WSpg.replace(T_BKC, BackColor);
    WSpg.replace(T_HEC, HeaderColor);
    WSpg.replace(T_HDR, DeviceName);
    WSpg.replace(T_TIC, TitleColor);
    WSpg.replace(T_STC, SubTitleColor);

    // Position
    WSpg.replace("%CPO%", String(driverboard->getposition()));

    // Target is a special case, we need to fill this in,

    // When a user clicks goto, then the index page 
    // loads and processes the POST request by setting 
    // the new target position, after which the index 
    // page reloads and then use XHTML updates for 
    // the current and target position and ismoving, 
    // which updates those values on the page

    tmp = _web_server->arg("gotopos");
    if (tmp != "") {
      WSpg.replace("%POSI%", String(driverboard->getposition()));
      WSpg.replace("%TAR%",  String(ftargetPosition));
    } 
    else {
      WSpg.replace("%POSI%", String(ftargetPosition));
      WSpg.replace("%TAR%",  String(driverboard->getposition()));
    }

    // Maxstep
    String str = String(ControllerData->get_maxstep());
    WSpg.replace("%mnum%", str);

    portENTER_CRITICAL(&isMovingMux);
    imstate = isMoving;
    portEXIT_CRITICAL(&isMovingMux); 
    // isMoving
    if (imstate) {
      WSpg.replace("%MOV%", T_TRUE);
    }
    else {
      WSpg.replace("%MOV%", T_FALSE);
    }

    // Halt button
    // inline

    // Temperature mode %TEM%, celsius or fahrenheit %TUN%
    // Form Data value=%TM%, button text %TMB%
    if (ControllerData->get_tempmode() == CELSIUS) {
      String tpstr = String(temp, 2);
      WSpg.replace("%TEM%", tpstr);  // Temp value 2 places
      WSpg.replace("%TUN%", "C");    // shows C or F after te,p value
      WSpg.replace("%TM%",  "fa");   // Form.Post... TM  -> ce or fa
      WSpg.replace("%TMB%", "F");    // Form.Post... TMB -> C or F
    } 
    else {
      // fahrenheit
      float ft = temp;
      ft = (ft * 1.8) + 32;
      String tpstr = String(ft, 2);
      WSpg.replace("%TEM%", tpstr); // Show on pg - Temperature Value
      WSpg.replace("%TUN%", "F");   // Show on pg - Measurement Unit as F
      WSpg.replace("%TM%",  "ce");  // Form Post - change to Celcius
      WSpg.replace("%TMB%", "C");   // Form Button Text
    }

    // Coil power  
    // Current value of CP %CPS%
    // Form Value %CPWR% = on off 
    // Form Button text %CPB% ENABLE DISABLE
    if (ControllerData->get_coilpower_enable() == STATE_ENABLED) {
      // state = On
      WSpg.replace("%CPS%",  T_ENABLED);   // Web pg="Enabled"
      WSpg.replace("%CPWR%", TLC_OFF);     // Form Data Post=TLC_OFF
      WSpg.replace("%CPB%",  TUC_DISABLE); // Form Button="DISABLE"
    } 
    else {
      // state = Off
      WSpg.replace("%CPS%",  T_DISABLED);  // Web pg="Disabled"
      WSpg.replace("%CPWR%", TLC_ON);      // Form Data Post=TLC_ON 
      WSpg.replace("%CPB%",  TUC_ENABLE);  // Form Button="ENABLE"
    }

    // motorspeed
    switch (ControllerData->get_motorspeed()) {
      case 0:
        WSpg.replace("%MSS%", T_CHECKED);
        WSpg.replace("%MSM%", T_SPACE);
        WSpg.replace("%MSF%", T_SPACE);
        break;
      case 1:
        WSpg.replace("%MSS%", T_SPACE);
        WSpg.replace("%MSM%", T_CHECKED);
        WSpg.replace("%MSF%", T_SPACE);
        break;
      case 2:
        WSpg.replace("%MSS%", T_SPACE);
        WSpg.replace("%MSM%", T_SPACE);
        WSpg.replace("%MSF%", T_CHECKED);
        break;
      default:
        WSpg.replace("%MSS%", T_SPACE);
        WSpg.replace("%MSM%", T_SPACE);
        WSpg.replace("%MSF%", T_CHECKED);
        break;
    }

    // Park State "Enabled" "Disabled" %PTS%
    // Post Data - TLC_OFF TLC_ON %PKO%
    // Button Text "Enable" "Disable" %PKB%
    if (ControllerData->get_park_enable() == STATE_ENABLED) {
      WSpg.replace("%PTS%", T_ENABLED);    // Web pg="Enabled"
      WSpg.replace("%PKO%", TLC_OFF);      // Form Data Post=TLC_OFF
      WSpg.replace("%PKB%", TUC_DISABLE);  // Form Button="DISABLE"
    } 
    else {
      WSpg.replace("%PTS%", T_DISABLED);  // Web pg="Disabled"
      WSpg.replace("%PKO%", TLC_ON);      // Form Data Post=TLC_ON
      WSpg.replace("%PKB%", TUC_ENABLE);  // Form Button="ENABLE"
    }

    // Park status %PAS%
    // xhtml "PAR" /pa
    if (_parked == PARKED) {
      WSpg.replace("%PAS%", T_PARKED);
    } 
    else {
      WSpg.replace("%PAS%", T_NOTPARKED);
    }

    // Reverse direction  
    // Current state "Enabled" "Disabled" %RDS%
    // Post Data - TLC_OFF TLC_ON %RDO%
    // Button Text "Enable" "Disable" %RDB%
    if (ControllerData->get_reverse_enable() == STATE_ENABLED) {
      WSpg.replace("%RDS%", T_ENABLED);    // Web pg="Enabled"
      WSpg.replace("%RDO%", TLC_OFF);      // Form Data Post=TLC_OFF
      WSpg.replace("%RDB%", TUC_DISABLE);  // Form Button="DISABLE"
    } 
    else {
      WSpg.replace("%RDS%", T_DISABLED);  // Web pg="Disabled"
      WSpg.replace("%RDO%", TLC_ON);      // Form Data Post=TLC_ON
      WSpg.replace("%RDB%", TUC_ENABLE);  // Form Button="ENABLE"
    }

    WSpg.replace(T_NAM, ControllerData->get_brdname());
    WSpg.replace(T_VER, String(Project_Version));
    WSpg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    WSpg.replace(T_SUT, systemuptime);
  } 
  websrvr_print(T_INDEX);
  websrvr_println(WSpg.length());
  _web_server->send(REQUESTOK, TEXTHTML, WSpg);
}


// -------------------------------------------------------
// HANDLER FOR /move
// -------------------------------------------------------
void WEB_SERVER::get_move(void) {
  bool imstate;
  String WSpg;

  websrvr_println(__func__);
  WSpg.reserve(WSMOVEPGSIZE);

  if (wsmove_type == PosT) {
    websrvr_println(T_POST);

    // if a HALT request
    String tmp = _web_server->arg("ha");
    if (tmp != "") {
      bool imstate;
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux); 
      if (imstate) {
        portENTER_CRITICAL(&halt_alertMux);
        halt_alert = true;
        portEXIT_CRITICAL(&halt_alertMux);
        ftargetPosition = driverboard->getposition();
        goto Get_Handler;        
      }
      else {
        websrvr_println(NotMovingHalt);
      }
    }

    portENTER_CRITICAL(&isMovingMux);
    imstate = isMoving;
    portEXIT_CRITICAL(&isMovingMux); 
    if (imstate) {
      // if focuser is already moving then ignore
      goto Get_Handler;
    }

    // focuser not moving, safe to handle move buttons
    long pos = 0;
    // Check the move buttons
    String mv = _web_server->arg("mvl500");
    if (_web_server->arg("mvl500") != "") {
      pos = -500;
    } 
    else if (_web_server->arg("mvl100") != "") {
      pos = -100;
    } 
    else if (_web_server->arg("mvl10") != "") {
      pos = -10;
    } 
    else if (_web_server->arg("mvl1") != "") {
      pos = -1;
    } 
    else if (_web_server->arg("mvp1") != "") {
      pos = 1;
    } 
    else if (_web_server->arg("mvp10") != "") {
      pos = 10;
    } 
    else if (_web_server->arg("mvp100") != "") {
      pos = 100;
    } 
    else if (_web_server->arg("mvp500") != "") {
      pos = 500;
    }
    if (pos != 0) {
      // a move button was pressed, so now process the move
      // get current focuser position
      long curpos = driverboard->getposition();
      // calculate target
      long target = curpos + pos;
      // range check target position
      RangeCheck(&target, 0L, ControllerData->get_maxstep());
      // apply the move
      ftargetPosition = target;
      goto Get_Handler;
    }

    // so it was not a move button. check for the goto button
    // handle goto
    String fp = _web_server->arg("pos");
    if (fp != "") {
      long target = fp.toInt();
      RangeCheck(&target, 0L, ControllerData->get_maxstep());
      // apply the move
      ftargetPosition = target;
      goto Get_Handler;
    }
  } // if (wsmove_type == PosT) {

Get_Handler:
  websrvr_println(Openmsg);
  File file = LittleFS.open("/move.html", "r");
  if (!file) {
    websrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    websrvr_println(Readmsg);
    WSpg = file.readString();
    file.close();
    // Web page colors
    WSpg.replace(T_TXC, TextColor);
    WSpg.replace(T_BKC, BackColor);
    WSpg.replace(T_HEC, HeaderColor);
    WSpg.replace(T_HDR, DeviceName);
    WSpg.replace(T_TIC, TitleColor);
    WSpg.replace(T_STC, SubTitleColor);

    String pos = String(driverboard->getposition());

    WSpg.replace("%CPO%", pos);
    WSpg.replace("%TPO%", String(ftargetPosition));

    portENTER_CRITICAL(&isMovingMux);
    imstate = isMoving;
    portEXIT_CRITICAL(&isMovingMux);     
    if (imstate) {
      WSpg.replace("%MOV%", T_TRUE);
    } 
    else {
      WSpg.replace("%MOV%", T_FALSE);
    }

    // handle the buttons -500 to +500
    // each button on a seperate form

    // position and goto position button
    WSpg.replace("%CP%", pos);

    // halt button
    // in-line

    WSpg.replace(T_NAM, ControllerData->get_brdname());
    WSpg.replace(T_VER, String(Project_Version));
    WSpg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    WSpg.replace(T_SUT, systemuptime);
  } 
  websrvr_print(T_MOVE);
  websrvr_println(WSpg.length());
  _web_server->send(REQUESTOK, TEXTHTML, WSpg);
}

// -------------------------------------------------------
// HANDLER FOR /23
// -------------------------------------------------------
void WEB_SERVER::get_presets(void) {
  bool imstate;
  String tmp;
  String WSpg;

  websrvr_println(__func__);
  WSpg.reserve(WSPRESETSPGSIZE);

  if (wspresets_type == PosT) {
    websrvr_println(T_POST);

    // if a HALT request
    String halt_str = _web_server->arg("ha");
    if (halt_str != "") {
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
        websrvr_println(NotMovingHalt);
      }
      goto Get_Handler;
    }

    // Clear all
    String clr = _web_server->arg("clr");
    if (clr != "") {
      websrvr_println(ClearPresetsmsg);
      ControllerData->set_focuserpreset(0, 0);
      ControllerData->set_focuserpreset(1, 0);
      ControllerData->set_focuserpreset(2, 0);
      ControllerData->set_focuserpreset(3, 0);
      ControllerData->set_focuserpreset(4, 0);
      ControllerData->set_focuserpreset(5, 0);
      ControllerData->set_focuserpreset(6, 0);
      ControllerData->set_focuserpreset(7, 0);
      ControllerData->set_focuserpreset(8, 0);
      ControllerData->set_focuserpreset(9, 0);
      goto Get_Handler;
    }

    // was not a halt 
    // handle presets set or goto

    // if set focuser preset 0
    String fp_str = _web_server->arg("setp0");
    if (fp_str != "") {
      String fp = _web_server->arg("p0");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(0, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 0
    fp_str = _web_server->arg("gop0");
    if (fp_str != "") {
      String fp = _web_server->arg("p0");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(0, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 1
    fp_str = _web_server->arg("setp1");
    if (fp_str != "") {
      String fp = _web_server->arg("p1");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(1, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 1
    fp_str = _web_server->arg("gop1");
    if (fp_str != "") {
      String fp = _web_server->arg("p1");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(1, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 2
    fp_str = _web_server->arg("setp2");
    if (fp_str != "") {
      String fp = _web_server->arg("p2");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(2, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 2
    fp_str = _web_server->arg("gop2");
    if (fp_str != "") {
      String fp = _web_server->arg("p2");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(2, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 3
    fp_str = _web_server->arg("setp3");
    if (fp_str != "") {
      String fp = _web_server->arg("p3");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(3, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 3
    fp_str = _web_server->arg("gop3");
    if (fp_str != "") {
      String fp = _web_server->arg("p3");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(3, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 4
    fp_str = _web_server->arg("setp4");
    if (fp_str != "") {
      String fp = _web_server->arg("p4");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(4, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 4
    fp_str = _web_server->arg("gop4");
    if (fp_str != "") {
      String fp = _web_server->arg("p4");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(4, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 5
    fp_str = _web_server->arg("setp5");
    if (fp_str != "") {
      String fp = _web_server->arg("p5");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(5, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 5
    fp_str = _web_server->arg("gop5");
    if (fp_str != "") {
      String fp = _web_server->arg("p5");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(5, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 6
    fp_str = _web_server->arg("setp6");
    if (fp_str != "") {
      String fp = _web_server->arg("p6");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(6, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 6
    fp_str = _web_server->arg("gop6");
    if (fp_str != "") {
      String fp = _web_server->arg("p6");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(6, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 7
    fp_str = _web_server->arg("setp7");
    if (fp_str != "") {
      String fp = _web_server->arg("p7");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(7, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 7
    fp_str = _web_server->arg("gop7");
    if (fp_str != "") {
      String fp = _web_server->arg("p7");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(7, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 8
    fp_str = _web_server->arg("setp8");
    if (fp_str != "") {
      String fp = _web_server->arg("p8");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(8, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 8
    fp_str = _web_server->arg("gop8");
    if (fp_str != "") {
      String fp = _web_server->arg("p8");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(8, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 9
    fp_str = _web_server->arg("setp9");
    if (fp_str != "") {
      String fp = _web_server->arg("p9");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(9, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 9
    fp_str = _web_server->arg("gop9");
    if (fp_str != "") {
      String fp = _web_server->arg("p9");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(9, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }
  }  // end of presets post

Get_Handler:
  websrvr_println(Openmsg);
  File file = LittleFS.open("/presets.html", "r");
  if (!file) {
    websrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    websrvr_println(Readmsg);
    WSpg = file.readString();
    file.close();
    // Web page colors
    WSpg.replace(T_TXC, TextColor);
    WSpg.replace(T_BKC, BackColor);
    WSpg.replace(T_HEC, HeaderColor);
    WSpg.replace(T_HDR, DeviceName);
    WSpg.replace(T_TIC, TitleColor);
    WSpg.replace(T_STC, SubTitleColor);

    WSpg.replace("%CPO%", String(driverboard->getposition()));
    WSpg.replace("%TPO%", String(ftargetPosition));
    portENTER_CRITICAL(&isMovingMux);
    imstate = isMoving;
    portEXIT_CRITICAL(&isMovingMux);     
    if (imstate) {
      WSpg.replace("%MOV%", T_TRUE);
    } 
    else {
      WSpg.replace("%MOV%", T_FALSE);
    }

    // presets
    WSpg.replace("%p0num%", String(ControllerData->get_focuserpreset(0)));
    WSpg.replace("%p1num%", String(ControllerData->get_focuserpreset(1)));
    WSpg.replace("%p2num%", String(ControllerData->get_focuserpreset(2)));
    WSpg.replace("%p3num%", String(ControllerData->get_focuserpreset(3)));
    WSpg.replace("%p4num%", String(ControllerData->get_focuserpreset(4)));
    WSpg.replace("%p5num%", String(ControllerData->get_focuserpreset(5)));
    WSpg.replace("%p6num%", String(ControllerData->get_focuserpreset(6)));
    WSpg.replace("%p7num%", String(ControllerData->get_focuserpreset(7)));
    WSpg.replace("%p8num%", String(ControllerData->get_focuserpreset(8)));
    WSpg.replace("%p9num%", String(ControllerData->get_focuserpreset(9)));

    // halt is inline html
    // Clear all is inline html

    WSpg.replace(T_NAM, ControllerData->get_brdname());
    WSpg.replace(T_VER, String(Project_Version));
    WSpg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    WSpg.replace(T_SUT, systemuptime);
  } 
  websrvr_print(T_PRESETS);
  websrvr_println(WSpg.length());
  _web_server->send(REQUESTOK, TEXTHTML, WSpg);
}


// -------------------------------------------------------
// GET NOTFOUND AND SEND TO WEB CLIENT
// -------------------------------------------------------
void WEB_SERVER::get_notfound(void) {
  String WSpg;
  WSpg.reserve(6000);

  websrvr_println(__func__);

  // use Server args to get the requested uri
  String p = _web_server->uri();
  websrvr_print(Urimsg);
  websrvr_println(p);

  // get the MIME type
  String contenttype = get_contenttype(p);
  // if file exists then send it to client
  if (LittleFS.exists(p)) {
    websrvr_print(T_FILE);
    websrvr_print(p);
    websrvr_println(T_FOUND);

    websrvr_println(Openmsg);
    File file = LittleFS.open(p, "r");
    websrvr_println(Readmsg);
    WSpg = file.readString();
    file.close();
    websrvr_print(T_SENDFILE);
    websrvr_print(p);
    websrvr_println(T_CLIENTNOW);
    // a json file
    if (WSpg[0] == '{') {
      send_json(WSpg);
      return;
    }
    // for non json types like .ico 
    _web_server->send(REQUESTOK, contenttype, WSpg);
    return;
  } 

  // requested resource not found,
  websrvr_println(Openmsg);
  File file = LittleFS.open("/notfound.html", "r");
  if (!file) {
    websrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    websrvr_println(Readmsg);
    // read notfound.html
    WSpg = file.readString();
    file.close();
    // Web page colors
    WSpg.replace(T_TXC, TextColor);
    WSpg.replace(T_BKC, BackColor);
    WSpg.replace(T_HEC, HeaderColor);
    WSpg.replace(T_TIC, TitleColor);

    WSpg.replace(T_NAM, ControllerData->get_brdname());
    WSpg.replace(T_VER, String(Project_Version));
    WSpg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    WSpg.replace(T_SUT, systemuptime);
  } 
  websrvr_print("/notfound ");
  websrvr_println(WSpg.length());
  _web_server->send(REQUESTOK, TEXTHTML, WSpg);
}

// -------------------------------------------------------
// xhtml 
// -------------------------------------------------------

// -------------------------------------------------------
// GET COIL POWER STATE AND SEND TO WEB CLIENT
// xhtml
// "Enabled" "Disabled"
// -------------------------------------------------------
void WEB_SERVER::get_coilpower() {
  // Send coil power enabled state to client 
  if (ControllerData->get_coilpower_enable()) {
    _web_server->send(REQUESTOK, TEXTPLAIN, T_ENABLED);
  } 
  else {
    _web_server->send(REQUESTOK, TEXTPLAIN, T_DISABLED);
  }
}

// -------------------------------------------------------
// GET HEAP AND SEND TO WEB CLIENT
// xhtml
// -------------------------------------------------------
void WEB_SERVER::get_heap() {
  // Send heap to client
  _web_server->send(REQUESTOK, TEXTPLAIN, String(ESP.getFreeHeap()));
}

// -------------------------------------------------------
// GET ISMOVING AND SEND TO WEB CLIENT
// xhtml
// "True" "False"
// -------------------------------------------------------
void WEB_SERVER::get_ismoving() {
  // Send isMoving value only to client
  bool imstate;
  portENTER_CRITICAL(&isMovingMux);
  imstate = isMoving;
  portEXIT_CRITICAL(&isMovingMux); 
  if (imstate) {
    _web_server->send(REQUESTOK, TEXTPLAIN, T_TRUE);
  } 
  else {
    _web_server->send(REQUESTOK, TEXTPLAIN, T_FALSE);
  }
}

// -------------------------------------------------------
// GET PARK STATE AND SEND TO WEB CLIENT
// xhtml
// "Parked" or "!Parked"
// -------------------------------------------------------
void WEB_SERVER::get_park() {
  // Send park state to client
  if (_parked == PARKED) {
    _web_server->send(REQUESTOK, TEXTPLAIN, T_PARKED);
  } 
  else {
    _web_server->send(REQUESTOK, TEXTPLAIN, T_NOTPARKED);
  }
}

// -------------------------------------------------------
// GET POSITION AND SEND TO WEB CLIENT
// xhtml
// -------------------------------------------------------
void WEB_SERVER::get_position() {
  // Send position value only to client
  _web_server->send(REQUESTOK, TEXTPLAIN, String(driverboard->getposition()));
}

// -------------------------------------------------------
// GET TARGET POSITION AND SEND TO WEB CLIENT
// xhtml
// -------------------------------------------------------
void WEB_SERVER::get_targetposition() {
  // Send targetPosition value only to client
  _web_server->send(REQUESTOK, TEXTPLAIN, String(ftargetPosition));
}

// -------------------------------------------------------
// GET TEMPERATURE AND SEND TO WEB CLIENT
// xhtml
// -------------------------------------------------------
void WEB_SERVER::get_temperature() {
  // Send temperature value only to client
  _web_server->send(REQUESTOK, TEXTPLAIN, String(temp, 2));
}

// -------------------------------------------------------
// GET SYSTEM UPDATE TIME SEND TO CLIENT
// xhtml
// -------------------------------------------------------
void WEB_SERVER::get_sut() {
  // Send value only to client
  get_systemuptime();
  _web_server->send(REQUESTOK, TEXTPLAIN, systemuptime);
}

// -------------------------------------------------------
// SEND ACAO HEADER TO CLIENT
// -------------------------------------------------------
void WEB_SERVER::send_ACAOheader(void) {
  _web_server->sendHeader("Access-Control-Allow-Origin", "*");
}

// -------------------------------------------------------
// XHTML ADD AOC HEADER
// -------------------------------------------------------
void WEB_SERVER::send_xhtml(String str) {
  send_ACAOheader();
  _web_server->send(REQUESTOK, TEXTPLAIN, str);
}

// -------------------------------------------------------
// SEND JSON STRING TO CLIENT
// -------------------------------------------------------
void WEB_SERVER::send_json(String str) {
  send_ACAOheader();
  _web_server->send(REQUESTOK, APPJSON, str);
}

// -------------------------------------------------------
// CONVERT THE FILE EXTENSION TO THE MIME TYPE
// -------------------------------------------------------
String WEB_SERVER::get_contenttype(String filename) {
  String retval = "text/plain";
  if (filename.endsWith(".html")) {
    retval = "text/html";
  } 
  else if (filename.endsWith(".css")) {
    retval = "text/css";
  } 
  else if (filename.endsWith(".js")) {
    retval = "application/javascript";
  } 
  else if (filename.endsWith(".ico")) {
    retval = "image/x-icon";
  }
  //retval = "application/octet-stream";
  return retval;
}

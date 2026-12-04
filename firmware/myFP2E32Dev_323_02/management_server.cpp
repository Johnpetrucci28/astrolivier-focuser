// ------------------------------------------------------
// myFP2E32Dev MANAGEMENT SERVER CLASS METHODS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// © Hassnain, 2022. DragDrop Download. All Rights Reserved.
// Default Configuration
// management_server.cpp
// ------------------------------------------------------


// ------------------------------------------------------
// INCLUDES
// ------------------------------------------------------
#include <Arduino.h>
#include "config.h"  // includes boarddefs.h and defines.h

#include <NetworkClient.h>
#include <WiFi.h>
#include "FS.h"
#include <LittleFS.h>
#include <WebServer.h>
#include <Update.h>
#include <ArduinoJson.h>

// DEFAULT CONFIGURATION FILES
// Controller Persistant Data  cntlr_focuser.json
// Controller Variable Data    cntlr_var.json
// Controller Board Data       cntlr_board.json


// ------------------------------------------------------
// DEBUGGING
// CAUTION: DO NOT ENABLE DEBUGGING INFORMATION
// To see debug messages
//    uncomment DRVBRD_PRINT 1 below
//    reprogram controller
//    Enable and Start Debug Server
//    If output is to Port,
//        Use app myDebugLogger set to TCP/IP interface
//    If output is to Serial,
//        Use app myDebugLogger set to Serial interface
// ------------------------------------------------------
// Remove comment below to enable messages
//#define MSERVER_PRINT 1

#ifdef MSERVER_PRINT
#define mngsrvr_print(fmt) dbgsrvr_print(fmt)
#define mngsrvr_println(fmt) dbgsrvr_println(fmt)
#else
#define mngsrvr_print(fmt)
#define mngsrvr_println(fmt)
#endif


// -------------------------------------------------------
// INCLUDES AND EXTERNS
// -------------------------------------------------------

// Controller
#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

// ALPACA Server
#include "alpaca_server.h"
extern ALPACA_SERVER *alpacasrvr;

#include "debug_server.h"
extern DEBUG_SERVER *debugsrvr;

// Driver Board
#include "driver_board.h"
extern DRIVER_BOARD *driverboard;
#include "defines/tmcstepper_defines.h"

// DUCKDNS
extern bool duckdns_start(void);
extern void duckdns_stop(void);
extern bool duckdns_refresh(void);
extern String duckdns_getip(void);
#if defined(ENABLE_DUCKDNS)
#include "duckdns.h"
extern DUCK_DNS *myDuckDNS;
#endif

// TCP/IP Server
#include "tcpip_server.h"
extern TCPIP_SERVER *tcpipsrvr;

// Temperature probe
#include "temp_probe.h"
extern TEMP_PROBE *tempprobe;

// Web Server
#include "web_server.h"
extern WEB_SERVER *websrvr;

#include "defines/management_defines.h"
#include "management_server.h"
extern MANAGEMENT_SERVER *mngsrvr;

#if defined(ENABLE_MDNS)
#include <ESPmDNS.h>
#endif


// ------------------------------------------------------
// EXTERNS
// ------------------------------------------------------
// web server helper functions
extern bool display_start(void);
extern void display_stop();
extern void display_clear();
extern void display_brightness(byte);
extern void echo_msg_to_display(const char *);

// snapshots
extern uint32_t TimeStampAlpSrvr;
extern uint32_t TimeStampMngSrvr;
extern uint32_t TimeStampTCPSrvr;
extern uint32_t TimeStampWebSrvr;
extern uint32_t TimeStampDbgSrvr;

// TEXT_OLED12864, LILYGO_OLED6432, GRAPHIC_OLED12864
extern DisplayStatus _display_screen_status;
extern int _display_type;

// 120s subject to ControllerData->get_parktime()
extern volatile unsigned int park_maxcount;
extern volatile int park_flag;
extern portMUX_TYPE parkMux;

// Subject to ControllerData->get_display_pagetime()
// default 4 seconds
extern volatile unsigned int display_maxcount;
extern portMUX_TYPE displaytimeMux;

extern bool reboot_start;
extern const Drivers _AllDrivers[MAXDRIVERS];


// ------------------------------------------------------
// MANAGEMENT SERVER DEFINES
// ------------------------------------------------------
#define RebootStr "<html><meta charset=\"utf-8\"><meta http-equiv=\"Cache-Control\" content=\"no-cache\"><meta http-equiv=\"refresh\" content=\"10\"; url=\"/\"><head><title>Management Server></title></head><body><p>Please wait, controller rebooting.</p></body></html>"
// motor.html, stepmode
#define MSMF "<select name=\"stepm\">"

// display.html. Page Display Time
#define DPT2Y "<option value=\"2\" selected>2</option>"
#define DPT2N "<option value=\"2\">2</option>"
#define DPT4Y "<option value=\"4\" selected>4</option>"
#define DPT4N "<option value=\"4\">4</option>"
#define DPT6Y "<option value=\"6\" selected>6</option>"
#define DPT6N "<option value=\"6\">6</option>"
#define DPT8Y "<option value=\"8\" selected>8</option>"
#define DPT8N "<option value=\"8\">8</option>"
#define DPT10Y "<option value=\"10\" selected>10</option>"
#define DPT10N "<option value=\"10\">10</option>"
// Page Options, checkboxes, form info is inline
#define H_PAGE1_CHECKED "<input type=\"checkbox\" name=\"pg1\" Checked> Pos, Target, isMoving, Temp, Maxsteps, Speed, Stepmode"
#define H_PAGE1_UNCHECKED "<input type=\"checkbox\" name=\"pg1\" > Pos, Target, isMoving, Temp, Maxsteps, Speed, Stepmode"
#define H_PAGE2_CHECKED "<input type=\"checkbox\" name=\"pg2\" Checked> CP, RD, Backlash"
#define H_PAGE2_UNCHECKED "<input type=\"checkbox\" name=\"pg2\" > CP, RD, Backlash"
#define H_PAGE3_CHECKED "<input type=\"checkbox\" name=\"pg3\" Checked> Stepsize, HPsw, Leds, Buttons"
#define H_PAGE3_UNCHECKED "<input type=\"checkbox\" name=\"pg3\" > Stepsize, HPsw, Leds, Buttons"
#define H_PAGE4_CHECKED "<input type=\"checkbox\" name=\"pg4\" Checked> Temperature Settings"
#define H_PAGE4_UNCHECKED "<input type=\"checkbox\" name=\"pg4\" > Temperature Settings"
#define H_PAGE5_CHECKED "<input type=\"checkbox\" name=\"pg5\" Checked> Display Settings"
#define H_PAGE5_UNCHECKED "<input type=\"checkbox\" name=\"pg5\" > Display Settings"
#define H_PAGE6_CHECKED "<input type=\"checkbox\" name=\"pg6\" Checked> Presets"
#define H_PAGE6_UNCHECKED "<input type=\"checkbox\" name=\"pg6\" > Presets"
#define H_PAGE7_CHECKED "<input type=\"checkbox\" name=\"pg7\" Checked> AP-SM, SSID, IP, ALPACA and MANAGEMENT Servers"
#define H_PAGE7_UNCHECKED "<input type=\"checkbox\" name=\"pg7\" > AP-SM, SSID, IP, ALPACA and MANAGEMENT Servers"
#define H_PAGE8_CHECKED "<input type=\"checkbox\" name=\"pg8\" Checked> TCP/IP and Web Servers"
#define H_PAGE8_UNCHECKED "<input type=\"checkbox\" name=\"pg8\" > TCP/IP and Web Servers"

// Text Display, Page brightness %PBR%
#define P_BR "<tr><td><div title=\"For Text Display, 0=Very dim, 255=Max brightness\">Brightness</td></div><td><form action=\"/display\" method=\"post\"><input type=\"text\" name=\"sbr\" style=\"height:1.4em; width:5em\" value=\"%br%\"><td><input type=\"submit\" name=\"setbr\" style=\"height:1.6em; width:5.5em\" value=\"SET\"></form>"

// Text Display, Page Options
#define P_DO "<p><table><tr><td> <tr><td style=\"color: #%TIC%\"><strong><div title=\"Text display only\">PAGE DISPLAY OPTIONS</div></strong><td><form action=\"/display\" method=\"post\"><tr><td>%P1% <tr><td>%P2% <tr><td>%P3% <tr><td>%P4% <tr><td>%P5% <tr><td>%P6% <tr><td>%P7% <tr><td>%P8% <tr><td><input type=\"submit\" name=\"spo\" style=\"height: 1.6em; width: 5.5em\" value=\"SET\"></form><tr><td></table></p>"

// Color Schemes
// loaded CS is index of list
// CSLoaded = 0..5
#define CS1S "<option value=\"1\" selected>Color Scheme 1</option>"
#define CS1N "<option value=\"1\">Color Scheme 1</option>"

#define CS2S "<option value=\"2\" selected>Color Scheme 2</option>"
#define CS2N "<option value=\"2\">Color Scheme 2</option>"

#define CS3S "<option value=\"3\" selected>Color Scheme 3</option>"
#define CS3N "<option value=\"3\">Color Scheme 3</option>"

#define CS4S "<option value=\"4\" selected>Color Scheme 4</option>"
#define CS4N "<option value=\"4\">Color Scheme 4</option>"

#define CS5S "<option value=\"5\" selected>Color Scheme 5</option>"
#define CS5N "<option value=\"5\">Color Scheme 5</option>"

#define CS6S "<option value=\"6\" selected>Color Scheme 6</option>"
#define CS6N "<option value=\"6\">Color Scheme 6</option>"


// MS Server Titles for Text pages
#define T_ADMINNOTFOUND "/adminnotfound "
#define T_BACKLASH "/backlash "
#define T_CMDS "/cmds "
#define T_CONFIGSAVED "/configsaved "
#define T_CONFIGNOTSAVED "/confignotsaved "
#define T_DELETE "/delete "
#define T_DISPLAY "/display "
#define T_DUCKDNS "/duckdns "
#define T_HPSW "/hpsw "
#define T_INPUTS "/inputs "
#define T_LINKS "/links "
#define T_LOCK "/lock "
#define T_MISC "/misc "
#define T_MOTOR "/motor "
#define T_MOVE "/move "
#define T_PRESETS "/mpresets "
#define T_REBOOTS "/reboots "
#define T_RENAME "/rename "
#define T_SAVE "/save "
#define T_SERVERS "/servers "
#define T_SYSTEM "/system "
#define T_TEMP "/temp "
#define T_UPLOAD "/upload "

#define TLC_PORT "Port"
#define TUC_PORT "PORT"
#define TLC_SERIAL "Serial"
#define TUC_SERIAL "SERIAL"

// http request types (get, post)
bool backlash_type;
bool delete_type;
bool display_type;
bool hpsw_type;
bool inputs_type;
bool lockupdate_type;
bool mpresets_type;
bool misc_type;
bool motor_type;
bool move_type;
bool duckdns_type;
bool reboots_type;
bool rename_type;
bool servers_type;
bool system_type;
bool temp_type;

#define NAVBARSIZE 1984             // 1778
#define BACKLASHPGSIZE 3520         // 3455
#define CMDSPGSIZE 7616             // 6235
#define DELETEPGSIZE 2752           // 2676
#define DISPLAYPGSIZE 5184          // 5060 3472
#define DUCKDNSPGSIZE 3520          // 3712
#define FILESPGSIZE 4288            // 6769   this is the size of the Files page, includes the 'filelist'
#define HPSWPGSIZE 4288             // 4153
#define INPUTSPGSIZE 4352           // 4191
#define LINKSPGSIZE 4736            // 4402
#define LISTPGSIZE 4416             // 3845   this is the size of all the files-list
#define LOCKPGSIZE 3520             // 3170
#define MISCPGSIZE 6400             // 6270
#define MOTORPGSIZE 7360            // 7128
#define MOVEPGSIZE 6144             // 5921
#define PRESETSPGSIZE 7488          // 7364
#define REBOOTPGSIZE 3712           // 3618
#define RENAMEFILEPGSIZE 2880       // 2711
#define SAVEPGSIZE 2272             // 2198
#define SERVERSPGSIZE 5760          // 5509
#define SYSTEMPGSIZE 9920           // 9569
#define TEMPPGSIZE 4448             // 4239
#define UPLOADPGSIZE 3200           // 1380
#define ERRORCONFIGSAVEPGSIZE 1024  //

void ms_post_uploadstart(void) {
  mngsrvr->post_uploadstart();
}

void ms_post_uploadfile(void) {
  mngsrvr->post_uploadfile();
}

// ------------------------------------------------------
// MANAGEMENT SERVER CLASS
// ------------------------------------------------------
MANAGEMENT_SERVER::MANAGEMENT_SERVER() {
  _loaded = STATE_NOTLOADED;
  _file_uploaded = false;

  _navbar.reserve(NAVBARSIZE);
  FileList.reserve(LISTPGSIZE);
}


// ------------------------------------------------------
// START MANAGEMENT SERVER
// ------------------------------------------------------
bool MANAGEMENT_SERVER::start() {
  bootmsg_print("MANAGEMENT_SERVER ");
  bootmsg_println(__func__);

  if (filesystemloaded == STATE_NOTLOADED) {
    bootmsg_print(T_ERROR);
    bootmsg_println(T_NOFILESYSTEM);
    reboot_esp32(ControllerData->get_rebootdelay(), false);
  }

  // prevent any attempt to start if already started
  if (_loaded == STATE_LOADED) {
    mngsrvr_println(T_RUNNING);
    return true;
  }

  // check if server already created, if not, create one
  if (_loaded == STATE_NOTLOADED) {
    mserver = new WebServer(ControllerData->get_mngsrvr_port());
  }

  // cache the navbar for admin pages, len: 956
  load_navbar();

  // admin pages
  mngsrvr_println(T_SETLINKS);
  mserver->on("/", HTTP_GET, []() {
    servers_type = GeT;
    mngsrvr->get_servers();
  });

  mserver->on("/", HTTP_POST, []() {
    servers_type = PosT;
    mngsrvr->get_servers();
  });

  mserver->on("/servers", HTTP_GET, []() {
    servers_type = GeT;
    mngsrvr->get_servers();
  });

  mserver->on("/servers", HTTP_POST, []() {
    servers_type = PosT;
    mngsrvr->get_servers();
  });

  mserver->on("/backlash", HTTP_GET, []() {
    backlash_type = GeT;
    mngsrvr->get_backlash();
  });

  mserver->on("/backlash", HTTP_POST, []() {
    backlash_type = PosT;
    mngsrvr->get_backlash();
  });

  // file handling pages
  mserver->on("/delete", HTTP_GET, []() {
    delete_type = GeT;
    mngsrvr->get_deletefile();
  });

  mserver->on("/delete", HTTP_POST, []() {
    delete_type = PosT;
    mngsrvr->get_deletefile();
  });

  mserver->on("/display", HTTP_GET, []() {
    display_type = GeT;
    mngsrvr->get_display();
  });

  mserver->on("/display", HTTP_POST, []() {
    display_type = PosT;
    mngsrvr->get_display();
  });

  mserver->on("/duckdns", HTTP_GET, []() {
    duckdns_type = GeT;
    mngsrvr->get_duckdns();
  });

  mserver->on("/duckdns", HTTP_POST, []() {
    duckdns_type = PosT;
    mngsrvr->get_duckdns();
  });

  mserver->on("/hpsw", HTTP_GET, []() {
    hpsw_type = GeT;
    mngsrvr->get_hpsw();
  });

  mserver->on("/hpsw", HTTP_POST, []() {
    hpsw_type = PosT;
    mngsrvr->get_hpsw();
  });

  mserver->on("/inputs", HTTP_GET, []() {
    inputs_type = GeT;
    mngsrvr->get_inputs();
  });

  mserver->on("/inputs", HTTP_POST, []() {
    inputs_type = PosT;
    mngsrvr->get_inputs();
  });

  mserver->on("/links", HTTP_GET, []() {
    mngsrvr->get_links();
  });

  // legacy
  mserver->on("/list", HTTP_GET, []() {
    mngsrvr->get_filelist();
  });

  mserver->on("/files", HTTP_GET, []() {
    mngsrvr->get_filelist();
  });

  mserver->on("/lock", HTTP_GET, []() {
    lockupdate_type = GeT;
    mngsrvr->get_lock();
  });

  mserver->on("/lock", HTTP_POST, []() {
    lockupdate_type = PosT;
    mngsrvr->get_lock();
  });

  mserver->on("/misc", HTTP_GET, []() {
    misc_type = GeT;
    mngsrvr->get_misc();
  });

  mserver->on("/misc", HTTP_POST, []() {
    misc_type = PosT;
    mngsrvr->get_misc();
  });

  mserver->on("/motor", HTTP_GET, []() {
    motor_type = GeT;
    mngsrvr->get_motor();
  });

  mserver->on("/motor", HTTP_POST, []() {
    motor_type = PosT;
    mngsrvr->get_motor();
  });

  mserver->on("/move", HTTP_GET, []() {
    move_type = GeT;
    mngsrvr->get_move();
  });

  mserver->on("/move", HTTP_POST, []() {
    move_type = PosT;
    mngsrvr->get_move();
  });

  mserver->on("/presets", HTTP_GET, []() {
    mpresets_type = GeT;
    mngsrvr->get_presets();
  });

  mserver->on("/presets", HTTP_POST, []() {
    mpresets_type = PosT;
    mngsrvr->get_presets();
  });

  // reboots page
  // reboot Controller, Alpaca. Debug, TCPIP, Web Servers
  mserver->on("/reboots", HTTP_GET, []() {
    reboots_type = GeT;
    mngsrvr->get_reboots();
  });

  mserver->on("/reboots", HTTP_POST, []() {
    reboots_type = PosT;
    mngsrvr->get_reboots();
  });

  // Reboot uri can be used by Curl-PHP
  // reboot Controller
  mserver->on("/reboot", HTTP_GET, []() {
    mngsrvr->get_reboot();
  });

  mserver->on("/reboottcp", HTTP_GET, []() {
    mngsrvr->get_reboottcp();
  });

  mserver->on("/rebootws", HTTP_GET, []() {
    mngsrvr->get_rebootws();
  });

  mserver->on("/rename", HTTP_GET, []() {
    rename_type = GeT;
    mngsrvr->renamefile();
  });

  mserver->on("/rename", HTTP_POST, []() {
    rename_type = PosT;
    mngsrvr->renamefile();
  });

  mserver->on("/save", HTTP_GET, []() {
    mngsrvr->saveconfig();
  });

  mserver->on("/system", HTTP_GET, []() {
    system_type = GeT;
    mngsrvr->get_system();
  });

  mserver->on("/system", HTTP_POST, []() {
    system_type = PosT;
    mngsrvr->get_system();
  });

  mserver->on("/temp", HTTP_GET, []() {
    temp_type = GeT;
    mngsrvr->get_temp();
  });

  mserver->on("/temp", HTTP_POST, []() {
    temp_type = PosT;
    mngsrvr->get_temp();
  });

  // New File upload drag drop files
  mserver->on("/upload", HTTP_GET, []() {
    mngsrvr->upload();
  });

  mserver->on(
    "/upload", HTTP_POST, []() {
      ms_post_uploadstart();
    },
    ms_post_uploadfile);

  mserver->on("/uri", HTTP_GET, []() {
    mngsrvr->get_uri();
  });

  // not found
  mserver->onNotFound([]() {
    mngsrvr->get_notfound();
  });

  // get set JSON interface
  mserver->on("/cmds", HTTP_GET, []() {
    mngsrvr->handle_cmds();
  });

  // generic get function
  mserver->on("/get", HTTP_GET, []() {
    mngsrvr->handle_get();
  });

  // generic set function
  mserver->on("/set", HTTP_GET, []() {
    mngsrvr->handle_set();
  });

  // reload navbar
  mserver->on("/ln", HTTP_GET, []() {
    mngsrvr->get_navbar();
  });

  // XHTML
  mserver->on("/hea", HTTP_GET, []() {
    mngsrvr->get_heap();
  });  // Free Heap Size
  mserver->on("/im", HTTP_GET, []() {
    mngsrvr->get_ismoving();
  });  // IsMoving
  mserver->on("/po", HTTP_GET, []() {
    mngsrvr->get_position();
  });  // Position
  mserver->on("/rssi", HTTP_GET, []() {
    mngsrvr->get_rssi();
  });  // WiFi Signal Strength dBm
  mserver->on("/su", HTTP_GET, []() {
    mngsrvr->get_sut();
  });  // System Up Time
  mserver->on("/ta", HTTP_GET, []() {
    mngsrvr->get_targetposition();
  });  // Target Position

  // Load color scheme
  if (ControllerData->get_colschenable()) {
    mngsrvr_print(_ColorSchemeEnabledmsg);
    int colscheme = ControllerData->get_colorscheme();
    mngsrvr_println(colscheme);
    mngsrvr_println(_LoadColorSchememsg);
    load_color_scheme(colscheme);
  }

  // admin_username and admin_password come 
  // from /defines/management_defines.h
  // cache these into local:private 
  // if src < 11 then dst is padded with null's
  strncpy(_admin_username, admin_username, BUFFER12LEN - 1);
  strncpy(_admin_password, admin_password, BUFFER12LEN - 1);
  _admin_username[BUFFER12LEN - 1] = '\0'; // Ensure null
  _admin_password[BUFFER12LEN - 1] = '\0'; // Ensure null

  mserver->begin();
  _loaded = STATE_LOADED;
  mngsrvr_status = STATUS_RUNNING;
  mngsrvr_println(T_RUNNING);
  return _loaded;
}

// ------------------------------------------------------
// STOP MANAGEMENT SERVER
// ------------------------------------------------------
void MANAGEMENT_SERVER::stop(void) {
  bootmsg_print("MANAGEMENT_SERVER ");
  bootmsg_println(__func__);
  if (mngsrvr_status == STATUS_RUNNING) {
    mserver->stop();
  }
  if (mserver) {
    delete mserver;
  }
  _loaded = STATE_NOTLOADED;
  mngsrvr_status = STATUS_STOPPED;
}


// ------------------------------------------------------
// CHECK FOR CLIENTS
// ------------------------------------------------------
void MANAGEMENT_SERVER::loop(bool parked) {
  // avoid a crash
  if (_loaded == STATE_NOTLOADED) {
    return;
  }
  // remember park state, passed as argument
  _parkstate = parked;
  if (mngsrvr_status == STATUS_RUNNING) {
    mserver->handleClient();
  }
}


// ------------------------------------------------------
// CHECK IF DIGIT IS HEX
// ------------------------------------------------------
bool MANAGEMENT_SERVER::is_hexdigit(char c) {
  if ((c >= '0') && (c <= '9')) {
    return true;
  }
  if ((c >= 'a') && (c <= 'f')) {
    return true;
  }
  if ((c >= 'A') && (c <= 'F')) {
    return true;
  }
  return false;
}


// ------------------------------------------------------
// LOAD AND CACHE NAVIGATION FOOTER
// ------------------------------------------------------
void MANAGEMENT_SERVER::load_navbar() {
  // cache the navbar for admin pages, len: 1774
  mngsrvr_println(__func__);
  if (LittleFS.exists("/navbar.html")) {
    File tfile = LittleFS.open("/navbar.html", "r");
    // cache scripts into string
    _navbar = tfile.readString();
    tfile.close();
    mngsrvr_print(T_PageLen);
    mngsrvr_println(_navbar.length());
  } else {
    // script file not found
    mngsrvr_println(T_NOTFOUND);
    _navbar = T_SPACE;
  }
}

// ------------------------------------------------------
// LOAD COLOR SCHEME
// This loads the /colors/colorsx.json file stored in LittleFS.
// There is really no need to check hex digits because
// they are already checked, and Save also checks them
// ------------------------------------------------------
void MANAGEMENT_SERVER::load_color_scheme(int idx) {
  mngsrvr_println(__func__);

  String fname;

  switch (idx) {
    case 0:
      fname = "/colors/colors1.json";
      break;
    case 1:
      fname = "/colors/colors2.json";
      break;
    case 2:
      fname = "/colors/colors3.json";
      break;
    case 3:
      fname = "/colors/colors4.json";
      break;
    case 4:
      fname = "/colors/colors5.json";
      break;
    case 5:
      fname = "/colors/colors6.json";
      break;
    default:
      fname = "/colors/colors6.json";
      break;
  }

  mngsrvr_print(Loadmsg);
  mngsrvr_println(fname);

  if (LittleFS.exists(fname) == FILE_NOTFOUND) {
    mngsrvr_println(T_NOTFOUND);
    return;
  }

  // file exists
  bool flag = true;
  String cdata;

  cdata.reserve(512);   // approx 127
  // xxxx.json color data formatted as JSON string
  // { "header":"2B65EC", "title":"8E44AD", "stitle":"3399FF", "text":"DDDD00", "backgnd":"333333", "footer":"ACAEAF" }

  // open file
  File cfile = LittleFS.open(fname, T_READFILE);
  cdata = cfile.readString();
  cfile.close();

  // Allocate a temporary JsonDocument
  JsonDocument doc_color;

  // Deserialize the JSON document
  DeserializationError jerror = deserializeJson(doc_color, cdata);
  if (jerror) {
    mngsrvr_println(T_DESERIALISEERROR);
    return;
  }

  mngsrvr_println(T_DESERIALISEOK);
  String header = doc_color["header"].as<const char *>();
  String title = doc_color["title"].as<const char *>();
  String subtitle = doc_color["stitle"].as<const char *>();
  String text = doc_color["text"].as<const char *>();
  String backgnd = doc_color["backgnd"].as<const char *>();
  String footer = doc_color["footer"].as<const char *>();
  int len;

  // cache new colors and save to ControllerData
  flag = true;

  // header
  // check that all are hex digits 0..9 and A..F
  header.toUpperCase();
  len = header.length();
  for (int i = 0; i < len; i++) {
    char ch = header[i];
    if (is_hexdigit(ch) == false) {
      flag = false;
      mngsrvr_println(_ErrorHeaderColormsg);
      return;
    }
  }
  if (flag) {
    ControllerData->set_headercolor(header);
    header.toCharArray(HeaderColor, header.length() + 1);
  }

  // title
  flag = true;
  // check that all are hex digits 0..9 and A..F
  title.toUpperCase();
  len = title.length();
  for (int i = 0; i < len; i++) {
    char ch = title[i];
    if (is_hexdigit(ch) == false) {
      mngsrvr_println(_ErrorTitleColormsg);
      flag = false;
      return;
    }
  }
  if (flag) {
    ControllerData->set_titlecolor(title);
    title.toCharArray(TitleColor, title.length() + 1);
  }

  // subtitle
  flag = true;
  // check that all are hex digits 0..9 and A..F
  subtitle.toUpperCase();
  len = subtitle.length();
  for (int i = 0; i < len; i++) {
    char ch = subtitle[i];
    if (is_hexdigit(ch) == false) {
      mngsrvr_println(_ErrorSubTitleColormsg);
      flag = false;
      return;
    }
  }
  if (flag) {
    ControllerData->set_subtitlecolor(subtitle);
    subtitle.toCharArray(SubTitleColor, subtitle.length() + 1);
  }

  // text
  flag = true;
  // check that all are hex digits 0..9 and A..F
  text.toUpperCase();
  len = text.length();
  for (int i = 0; i < len; i++) {
    char ch = text[i];
    if (is_hexdigit(ch) == false) {
      mngsrvr_println(_ErrorTextColormsg);
      flag = false;
      return;
    }
  }
  if (flag) {
    ControllerData->set_textcolor(text);
    text.toCharArray(TextColor, text.length() + 1);
  }

  // backgnd
  flag = true;
  // check that all are hex digits 0..9 and A..F
  backgnd.toUpperCase();
  len = backgnd.length();
  for (int i = 0; i < len; i++) {
    char ch = backgnd[i];
    if (is_hexdigit(ch) == false) {
      mngsrvr_println(_ErrorBackgndColormsg);
      flag = false;
      return;
    }
  }
  if (flag) {
    ControllerData->set_backcolor(backgnd);
    backgnd.toCharArray(BackColor, backgnd.length() + 1);
  }

  // footer
  flag = true;
  // check that all are hex digits 0..9 and A..F
  footer.toUpperCase();
  len = footer.length();
  for (int i = 0; i < len; i++) {
    char ch = footer[i];
    if (is_hexdigit(ch) == false) {
      mngsrvr_println(_ErrorFooterColormsg);
      flag = false;
      return;
    }
  }
  if (flag) {
    ControllerData->set_footercolor(footer);
    footer.toCharArray(FooterColor, footer.length() + 1);
  }

  // save this color scheme as default
  // color scheme on next boot
  ControllerData->set_colorscheme(idx);
  mngsrvr_println(_LoadColorSchemeDonemsg);
}


// ------------------------------------------------------
// SAVE COLOR SCHEME
// save file to /colors/filename.json
// ------------------------------------------------------
void MANAGEMENT_SERVER::save_color_scheme(int idx) {
  mngsrvr_println(__func__);

  String fname;

  switch (idx) {
    case 0:
      fname = "/colors/colors1.json";
      break;
    case 1:
      fname = "/colors/colors2.json";
      break;
    case 2:
      fname = "/colors/colors3.json";
      break;
    case 3:
      fname = "/colors/colors4.json";
      break;
    case 4:
      fname = "/colors/colors5.json";
      break;
    case 5:
      fname = "/colors/colors6.json";
      break;
    default:
      fname = "/colors/colors6.json";
      break;
  }

  mngsrvr_print(Savemsg);
  mngsrvr_println(fname);

  // Open file for writing
  mngsrvr_println(Openmsg);
  File cfile = LittleFS.open(fname, T_WRITEFILE);
  if (!cfile) {
    mngsrvr_println(Errormsg);
    return;
  }

  // Allocate a temporary Json Document
  JsonDocument doc;

  // Set the values in the document
  doc["header"] = String(HeaderColor);
  doc["title"] = String(TitleColor);
  doc["stitle"] = String(SubTitleColor);
  doc["text"] = String(TextColor);
  doc["backgnd"] = String(BackColor);
  doc["footer"] = String(FooterColor);

  // save settings to file
  if (serializeJson(doc, cfile) == 0) {
    mngsrvr_println(T_DESERIALISEERROR);
    cfile.close();
  } else {
    mngsrvr_println(T_SAVED);
    cfile.close();
  }

  // save this color scheme as default
  // color scheme on next boot
  ControllerData->set_colorscheme(idx);
  mngsrvr_println(T_SAVED);
}

// ------------------------------------------------------
// CHECK IF EVERYTHING IS OK TO LOAD A PAGE
// ------------------------------------------------------
bool MANAGEMENT_SERVER::check_access(void) {
  mngsrvr_println(__func__);

  if (_loaded == STATE_NOTLOADED) {
    mngsrvr_println(T_NOTLOADED);
    return false;
  }

  if (!mserver->authenticate(_admin_username, _admin_password)) {
    mngsrvr_println(T_ERROR);
    mserver->requestAuthentication();
    return false;
  }
  return true;
}

// -------------------------------------------------------
// SEND PAGE NOT FOUND TO CLIENT
// -------------------------------------------------------
void MANAGEMENT_SERVER::Send_NoPage(void) {
  mngsrvr_println(T_FILENOTFOUND);
  mserver->send(PAGENOT_FOUND, TEXTHTML, H_FILENOTFOUNDSTR);
}

// -------------------------------------------------------
// SEND A REDIRECT PG TO CLIENT
// -------------------------------------------------------
void MANAGEMENT_SERVER::send_redirect(String pg) {
  mserver->sendHeader("Location", pg);
  mserver->send(REDIRECT);
}

// ------------------------------------------------------
// SEND JSON STRING TO CLIENT
// ------------------------------------------------------
void MANAGEMENT_SERVER::send_json(String str) {
  mserver->sendHeader("Access-Control-Allow-Origin", "*");
  mserver->send(REQUESTOK, APPJSON, str);
}

// ------------------------------------------------------
// CONVERT THE FILE EXTENSION TO THE MIME TYPE
// ------------------------------------------------------
String MANAGEMENT_SERVER::get_contenttype(String filename) {
  String retval = "text/plain";
  if (filename.endsWith(".html")) {
    retval = "text/html";
  } else if (filename.endsWith(".css")) {
    retval = "text/css";
  } else if (filename.endsWith(".js")) {
    retval = "application/javascript";
  } else if (filename.endsWith(".json")) {
    retval = "text/json";
  } else if (filename.endsWith(".png")) {
    retval = "image/png";
  } else if (filename.endsWith(".ico")) {
    retval = "image/x-icon";
  }
  //retval = "application/octet-stream";
  return retval;
}

// ------------------------------------------------------
// LOAD NEW NAVIGATION BAR FOOTER FILE AND CACHE NAVBAR
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_navbar() {
  mngsrvr_println(__func__);
  load_navbar();
  send_redirect("/servers");
}

// ------------------------------------------------------
// REBOOT CONTROLLER
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_reboot() {
  mngsrvr_println(__func__);
  mserver->send(REQUESTOK, TEXTHTML, RebootStr);
  reboot_esp32(ControllerData->get_rebootdelay(), true);
}

// ------------------------------------------------------
// REBOOT TCP/IP SERVER
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_reboottcp() {
  mngsrvr_println(__func__);
  if (tcpipsrvr_status == STATUS_RUNNING) {
    tcpipsrvr->stop();
    tcpipsrvr_status = STATUS_STOPPED;

    if (ControllerData->get_tcpipsrvr_enable() == STATE_ENABLED) {
      tcpipsrvr_status = tcpipsrvr->start();
    }
  }
  send_redirect("/");
}

// ------------------------------------------------------
// REBOOT WEB SERVER
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_rebootws() {
  mngsrvr_println(__func__);
  if (websrvr_status == STATUS_RUNNING) {
    websrvr->stop();
    websrvr_status = STATUS_STOPPED;

    if (ControllerData->get_websrvr_enable() == STATE_ENABLED) {
      websrvr_status = websrvr->start();
    }
  }
  send_redirect("/");
}

// ------------------------------------------------------
// REBOOTS
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_reboots() {
  // load reboots.html which has reboot buttons
  String AdminPg;

  mngsrvr_println(__func__);
  AdminPg.reserve(REBOOTPGSIZE);

  if (!check_access()) {
    return;
  }

  // post reboot handler
  if (reboots_type == PosT) {
    String msg;
    mngsrvr_println(T_POST);

    // Controller reboot
    msg = mserver->arg("cntr_rb");
    if (msg != "") {
      mserver->send(REQUESTOK, TEXTHTML, RebootStr);
      reboot_esp32(ControllerData->get_rebootdelay(), true);
      return;
    }

    // Alpaca Server reboot
    msg = mserver->arg("alpsrvr_rb");
    if (msg != "") {
      if (ControllerData->get_alpacasrvr_enable() == STATE_ENABLED) {
        if (alpacasrvr_status) {
          // alpaca is running, so safe to use pointer
          alpacasrvr->stop();
          alpacasrvr_status = STATUS_STOPPED;
          alpacasrvr_status = alpacasrvr->start();
        }
      }
      goto Get_Handler;
    }

    // Debug Server reboot
    msg = mserver->arg("dbsrvr_rb");
    if (msg != "") {
      if (ControllerData->get_debugsrvr_enable() == STATE_ENABLED) {
        if (debugsrvr_status) {
          // debugsrvr is running, so safe to use pointer
          debugsrvr->stop();
          debugsrvr_status = STATUS_STOPPED;
          debugsrvr_status = debugsrvr->start();
        }
      }
      goto Get_Handler;
    }

    // TCP/IP server reboot
    msg = mserver->arg("tcsrvr_rb");
    if (msg != "") {
      if (tcpipsrvr_status == STATUS_RUNNING) {
        tcpipsrvr->stop();
        tcpipsrvr_status = STATUS_STOPPED;
        tcpipsrvr_status = tcpipsrvr->start();
      }
      goto Get_Handler;
    }

    // Web Server reboot
    msg = mserver->arg("wsrvr_rb");
    if (msg != "") {
      if (websrvr_status == STATUS_RUNNING) {
        websrvr->stop();
        websrvr_status = STATUS_STOPPED;
        websrvr_status = websrvr->start();
      }
      goto Get_Handler;
    }
  }

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/reboots.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // Controller reboot

    // Alpaca Server reboot [%AS%]
    // Default config
    if (debugsrvr_status == STATUS_RUNNING) {
      AdminPg.replace("%AS%", T_RUNNING);
    } else {
      AdminPg.replace("%AS%", T_STOPPED);
    }

    // Debug Server reboot [%DS%]
    // Default config
    if (debugsrvr_status == STATUS_RUNNING) {
      AdminPg.replace("%DS%", T_RUNNING);
    } else {
      AdminPg.replace("%DS%", T_STOPPED);
    }

    // TCP/IP Server reboot [%TS%]
    // Default config
    if (tcpipsrvr_status == STATUS_RUNNING) {
      AdminPg.replace("%TS%", T_RUNNING);
    } else {
      AdminPg.replace("%TS%", T_STOPPED);
    }

    // Web Server reboot [%WS%]
    // Default config
    if (websrvr_status == STATUS_RUNNING) {
      AdminPg.replace("%WS%", T_RUNNING);
    } else {
      AdminPg.replace("%WS%", T_STOPPED);
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_REBOOTS);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// SERVERS
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_servers(void) {
  String AdminPg;
  String msg;
  unsigned long newport;

  mngsrvr_println(__func__);
  AdminPg.reserve(SERVERSPGSIZE);

  if (!check_access()) {
    return;
  }

  // post servers handler
  if (servers_type == PosT) {
    mngsrvr_println(T_POST);

    // ALPACA Server name=ascome, value=enable or value=disable
    msg = mserver->arg("ascome");
    if (msg != "") {
      if (msg == TLC_ENABLE) {
        ControllerData->set_alpacasrvr_enable(STATE_ENABLED);
      } else if (msg == TLC_DISABLE) {
        if (alpacasrvr_status == STATUS_RUNNING) {
          alpacasrvr->stop();
        }
        alpacasrvr_status = STATUS_STOPPED;
        ControllerData->set_alpacasrvr_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // ALPACA Server start/stop service, name=ascoms, value=start or value=stop
    msg = mserver->arg("ascoms");
    if (msg != "") {
      if (msg == TLC_START) {
        if (alpacasrvr_status == STATUS_RUNNING) {
          goto Get_Handler;
        }
        if (ControllerData->get_alpacasrvr_enable() == STATE_ENABLED) {
          alpacasrvr_status = alpacasrvr->start();
        }
      } else if (msg == TLC_STOP) {
        if (alpacasrvr_status == STATUS_RUNNING) {
          alpacasrvr->stop();
        }
        alpacasrvr_status = STATUS_STOPPED;
      }
      goto Get_Handler;
    }

    // ALPACA Server port, name=ap, setasport
    msg = mserver->arg("setasport");
    if (msg != "") {
      if (alpacasrvr_status == STATUS_RUNNING) {
        goto Get_Handler;
      }
      String ap = mserver->arg("aport");
      if (ap != "") {
        newport = (unsigned long)ap.toInt();
        mngsrvr_print(AlpacaSrvrmsg);
        mngsrvr_print(Portmsg);
        mngsrvr_println(String(newport));
        ControllerData->set_alpacasrvr_port(newport);
      }
      goto Get_Handler;
    }

    // Debug Server ENABLE | DISABLE
    msg = mserver->arg("debuge");
    if (msg != "") {
      if (msg == TLC_ENABLE) {
        ControllerData->set_debugsrvr_enable(STATE_ENABLED);
      } else if (msg == TLC_DISABLE) {
        if (debugsrvr_status == STATUS_RUNNING) {
          debugsrvr->stop();
        }
        debugsrvr_status = STATUS_STOPPED;
        ControllerData->set_debugsrvr_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // Debug Server start
    msg = mserver->arg("startds");
    if (msg != "") {
      if (debugsrvr_status == STATUS_RUNNING) {
        goto Get_Handler;
      }
      if (ControllerData->get_debugsrvr_enable() == STATE_ENABLED) {
        debugsrvr_status = debugsrvr->start();
        goto Get_Handler;
      }
    }
    // Debug Server stop
    msg = mserver->arg("stopds");
    if (msg != "") {
      if (debugsrvr_status == STATUS_RUNNING) {
        debugsrvr->stop();
      }
      debugsrvr_status = STATUS_STOPPED;
      goto Get_Handler;
    }

    // Debug Server port
    msg = mserver->arg("setdbport");
    if (msg != "") {
      if (debugsrvr_status == STATUS_RUNNING) {
        goto Get_Handler;
      }
      // get new server port number
      String tp = mserver->arg("dbp");
      if (tp != "") {
        newport = (unsigned long)tp.toInt();
        mngsrvr_print(DebgSrvrmsg);
        mngsrvr_print(Portmsg);
        mngsrvr_println(String(newport));
        ControllerData->set_debugsrvr_port(newport);
      }
      goto Get_Handler;
    }

    // Debug Server output, setdbp (port), setdbs (serial)
    msg = mserver->arg("setport");
    if (msg != "") {
      ControllerData->set_debugsrvr_out(DEBUGSERVEROUTPUTPORT);
      goto Get_Handler;
    }
    msg = mserver->arg("setserial");
    if (msg != "") {
      ControllerData->set_debugsrvr_out(DEBUGSERVEROUTPUTSERIAL);
      goto Get_Handler;
    }

    // TCP/IP Server ENABLE | DISABLE
    msg = mserver->arg("tcpe");
    if (msg != "") {
      if (msg == TLC_ENABLE) {
        ControllerData->set_tcpipsrvr_enable(STATE_ENABLED);
      } else if (msg == TLC_DISABLE) {
        if (tcpipsrvr_status == STATUS_RUNNING) {
          tcpipsrvr->stop();
        }
        tcpipsrvr_status = STATUS_STOPPED;
        ControllerData->set_tcpipsrvr_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // TCP/IP Server name=tcps, START | STOP
    msg = mserver->arg("tcps");
    if (msg != "") {
      if (msg == TLC_START) {
        if (tcpipsrvr_status == STATUS_RUNNING) {
          goto Get_Handler;
        }
        if (ControllerData->get_tcpipsrvr_enable() == STATE_ENABLED) {
          tcpipsrvr_status = tcpipsrvr->start();
        }
      } else if (msg == TLC_STOP) {
        if (tcpipsrvr_status == STATUS_RUNNING) {
          tcpipsrvr->stop();
        }
        tcpipsrvr_status = STATUS_STOPPED;
      }
      goto Get_Handler;
    }

    // TCP/IP Server change port
    msg = mserver->arg("settcport");
    if (msg != "") {
      String tp = mserver->arg("tport");
      if (tp != "") {
        newport = (unsigned long)tp.toInt();
        mngsrvr_print(TCPSrvrmsg);
        mngsrvr_print(Portmsg);
        mngsrvr_println(String(newport));
        ControllerData->set_tcpipsrvr_port(newport);
      }
      goto Get_Handler;
    }

    // WEB Server name=webe, value=enable or value=disable
    msg = mserver->arg("webe");
    if (msg != "") {
      if (msg == TLC_ENABLE) {
        ControllerData->set_websrvr_enable(STATE_ENABLED);
      } else if (msg == TLC_DISABLE) {
        if (websrvr_status == STATUS_RUNNING) {
          websrvr->stop();
        }
        websrvr_status = STATUS_STOPPED;
        ControllerData->set_websrvr_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // Web Server name=webs, value=start or value=stop
    msg = mserver->arg("webs");
    if (msg != "") {
      if (msg == TLC_START) {
        if (websrvr_status == STATUS_RUNNING) {
          goto Get_Handler;
        }
        if (ControllerData->get_websrvr_enable() == STATE_ENABLED) {
          // enabled
          websrvr_status = websrvr->start();
          if (websrvr_status == STATUS_RUNNING) {
#if defined(ENABLE_MDNS)
            // name.local
            bootmsg_print(TUC_START);
            bootmsg_print(T_MDNS);
            bootmsg_println(ControllerData->get_mdnsname());
            echo_msg_to_display(MDNSmsg);
            if (!MDNS.begin(ControllerData->get_mdnsname())) {
              bootmsg_println(T_ERROR);
              while (1) {
                delay(1000);
              }
            }
            MDNS.addService("http", "tcp", 80);
#endif  // #if defined(ENABLE_MDNS)
          } else {
            bootmsg_print(Errormsg);
            bootmsg_println(WebSrvrmsg);
          }
        }
      } else if (msg == TLC_STOP) {
        if (websrvr_status == STATUS_RUNNING) {
#if defined(ENABLE_MDNS)
          // name.local
          bootmsg_print(TUC_STOP);
          bootmsg_print(T_MDNS);
          bootmsg_println(ControllerData->get_mdnsname());
          MDNS.end();
#endif  // #if defined(ENABLE_MDNS)
          websrvr->stop();
        }
        websrvr_status = STATUS_STOPPED;
      }
      goto Get_Handler;
    }

    // Web Server change port
    // we should be able to change port if not
    // running or enabled or not enabled
    msg = mserver->arg("setwsport");
    if (msg != "") {
      if (websrvr_status == STATUS_RUNNING) {
        goto Get_Handler;
      }
      String wp = mserver->arg("wport");
      if (wp != "") {
        newport = (unsigned long)wp.toInt();
        mngsrvr_print(AlpacaSrvrmsg);
        mngsrvr_print(Portmsg);
        mngsrvr_println(String(newport));
        ControllerData->set_websrvr_port(newport);
      }
    }
  }  // end of post handler

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/servers.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    //mngsrvr_println(AdminPg);
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // ALPACA Server ENABLE | DISABLE
    if (ControllerData->get_alpacasrvr_enable() == STATE_ENABLED) {
      AdminPg.replace("%ASS%", T_ENABLED);
      AdminPg.replace("%ASE%", TLC_DISABLE);
      AdminPg.replace("%ASEB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%ASS%", T_DISABLED);
      AdminPg.replace("%ASE%", TLC_ENABLE);
      AdminPg.replace("%ASEB%", TUC_ENABLE);
    }

    // ALPACA Server START | STOP
    if (alpacasrvr_status) {
      AdminPg.replace("%ASST%", T_RUNNING);
      AdminPg.replace("%AES%", TLC_STOP);
      AdminPg.replace("%AESB%", TUC_STOP);
    } else {
      AdminPg.replace("%ASST%", T_STOPPED);
      AdminPg.replace("%AES%", TLC_START);
      AdminPg.replace("%AESB%", TUC_START);
    }

    // ALPACA Server change port
    String argval = String(ControllerData->get_alpacasrvr_port());
    AdminPg.replace("%APO%", argval);

    // Debug Server State ENABLE | DISABLE
    if (ControllerData->get_debugsrvr_enable() == STATE_ENABLED) {
      AdminPg.replace("%DBS%", T_ENABLED);
      AdminPg.replace("%DBA%", TLC_DISABLE);
      AdminPg.replace("%DBSB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%DBS%", T_DISABLED);
      AdminPg.replace("%DBA%", TLC_ENABLE);
      AdminPg.replace("%DBSB%", TUC_ENABLE);
    }

    // Debug Server Status START | STOP
    if (debugsrvr_status == STATUS_RUNNING) {
      AdminPg.replace("%DBGS%", T_RUNNING);
      AdminPg.replace("%DGS%", "stopds");
      AdminPg.replace("%DGSB%", TUC_STOP);
    } else {
      AdminPg.replace("%DBGS%", T_STOPPED);
      AdminPg.replace("%DGS%", "startds");
      AdminPg.replace("%DGSB%", TUC_START);
    }

    // Debug Server Port DGP DGPB
    AdminPg.replace("%DGPB%", String(ControllerData->get_debugsrvr_port()));

    // Debug Server Send Output to
    // 0=DEBUGSERVEROUTPUTSERIAL 1=DEBUGSERVEROUTPUTPORT
    if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
      AdminPg.replace("%DST%", TLC_SERIAL);
      AdminPg.replace("%DSTW%", "setport");
      AdminPg.replace("%BDST%", TUC_PORT);
    } else {
      AdminPg.replace("%DST%", TLC_PORT);
      AdminPg.replace("%DSTW%", "setserial");
      AdminPg.replace("%BDST%", TUC_SERIAL);
    }

    // TCP/IP Server ENABLE | DISABLE
    if (ControllerData->get_tcpipsrvr_enable() == STATE_ENABLED) {
      AdminPg.replace("%TCE%", T_ENABLED);
      AdminPg.replace("%TCPE%", TLC_DISABLE);
      AdminPg.replace("%TCEB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%TCE%", T_DISABLED);
      AdminPg.replace("%TCPE%", TLC_ENABLE);
      AdminPg.replace("%TCEB%", TUC_ENABLE);
    }

    // TCP/IP server START | STOP
    if (tcpipsrvr_status == STATUS_RUNNING) {
      AdminPg.replace("%TCPS%", T_RUNNING);
      AdminPg.replace("%TCS%", TLC_STOP);
      AdminPg.replace("%TCSB%", TUC_STOP);
    } else {
      AdminPg.replace("%TCPS%", T_STOPPED);
      AdminPg.replace("%TCS%", TLC_START);
      AdminPg.replace("%TCSB%", TUC_START);
    }
    AdminPg.replace("%tcpc%", String(tcpipsrvr->get_clients()));

    // TCP/IP change port
    // Input text field for port number
    AdminPg.replace("%TPO%", String(ControllerData->get_tcpipsrvr_port()));

    // WEB Server ENABLE | DISABLE
    if (ControllerData->get_websrvr_enable() == STATE_ENABLED) {
      AdminPg.replace("%WSS%", T_ENABLED);
      AdminPg.replace("%WSE%", TLC_DISABLE);
      AdminPg.replace("%WSEB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%WSS%", T_DISABLED);
      AdminPg.replace("%WSE%", TLC_ENABLE);
      AdminPg.replace("%WSEB%", TUC_ENABLE);
    }

    // WEB server START | STOP
    if (websrvr_status == STATUS_RUNNING) {
      AdminPg.replace("%WBS%", T_RUNNING);
      AdminPg.replace("%WBO%", TLC_STOP);
      AdminPg.replace("%WBOB%", TUC_STOP);
    } else {
      AdminPg.replace("%WBS%", T_STOPPED);
      AdminPg.replace("%WBO%", TLC_START);
      AdminPg.replace("%WBOB%", TUC_START);
    }

    // Webserver Port number
    // Input text field
    AdminPg.replace("%wspnum%", String(ControllerData->get_websrvr_port()));

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_SERVERS);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// DUCKDNS
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_duckdns(void) {
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(DUCKDNSPGSIZE);


  if (!check_access()) {
    return;
  }

  // post handler
  if (duckdns_type == PosT) {
    mngsrvr_println(T_POST);

    // DUCKDNS ENABLE | DISABLE
    msg = mserver->arg("dse");
    if (msg != "") {
      if (msg == TLC_ENABLE) {
        ControllerData->set_duckdns_enable(STATE_ENABLED);
      } else if (msg == TLC_DISABLE) {
        // in case server is running, stop server
        if (duckdns_status == STATUS_RUNNING) {
          duckdns_stop();
        }
        duckdns_status = STATUS_STOPPED;
        ControllerData->set_duckdns_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // DUCKDNS START | STOP
    msg = mserver->arg("dss");
    if (msg != "") {
      if (msg == TLC_START) {
        if (duckdns_status == STATUS_RUNNING) {
          goto Get_Handler;
        }
        // if server is enabled
        if (ControllerData->get_duckdns_enable() == STATE_ENABLED) {
          duckdns_status = duckdns_start();
        }
        goto Get_Handler;
      } else if (msg == TLC_STOP) {
        // in case server is running, stop server
        if (duckdns_status == STATUS_RUNNING) {
          duckdns_stop();
        }
        duckdns_status = STATUS_STOPPED;
      }
      goto Get_Handler;
    }

    // DUCKDNS DOMAIN NAME
    msg = mserver->arg("setddnsdom");
    if (msg != "") {
      String dom = mserver->arg("ddomain");
      if (dom != "") {
        ControllerData->set_duckdns_domain(dom);
      }
      goto Get_Handler;
    }

    // DUCKDNS TOKEN
    msg = mserver->arg("setddnstok");
    if (msg != "") {
      String dtok = mserver->arg("dtoken");
      if (dtok != "") {
        ControllerData->set_duckdns_token(dtok);
      }
      goto Get_Handler;
    }

    // DUCKDNS refresh time
    msg = mserver->arg("setduckt");
    if (msg != "") {
      String st = mserver->arg("ddnsr");
      int rt = st.toInt();
      // limit range from 60s to 3600 (1hr), default is 120s
      RangeCheck(&rt, 60, 2600);
      ControllerData->set_duckdns_refreshtime(rt);
      goto Get_Handler;
    }
  }  // end of post handler

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/duckdns.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // DUCKDNS, ENABLE DISABLE
    if (ControllerData->get_duckdns_enable() == STATE_ENABLED) {
      AdminPg.replace("%DUS%", T_ENABLED);
      AdminPg.replace("%DSE%", TLC_DISABLE);
      AdminPg.replace("%DSB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%DUS%", T_DISABLED);
      AdminPg.replace("%DSE%", TLC_ENABLE);
      AdminPg.replace("%DSB%", TUC_ENABLE);
    }

    // DUCKDNS, STATE START-STOP
    if (duckdns_status == STATUS_RUNNING) {
      AdminPg.replace("%DSAT%", T_RUNNING);
      AdminPg.replace("%DSO%", TLC_STOP);
      AdminPg.replace("%DSATB%", TUC_STOP);
    } else {
      AdminPg.replace("%DSAT%", T_STOPPED);
      AdminPg.replace("%DSO%", TLC_START);
      AdminPg.replace("%DSATB%", TUC_START);
    }

    // DUCKDNS domain
    AdminPg.replace("%ddom%", ControllerData->get_duckdns_domain());

    // DUCKDNS token
    AdminPg.replace("%ddtok%", ControllerData->get_duckdns_token());

    // DUCKDNS refresh time
    AdminPg.replace("%ddnst%", String(ControllerData->get_duckdns_refreshtime()));

    // DUCKDNS ip
    if (duckdns_status == STATUS_RUNNING) {
      AdminPg.replace("%DIP%", duckdns_getip());
    } else {
      AdminPg.replace("%DIP%", T_DASHES);
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_DUCKDNS);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// MOTOR SETTINGS
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_motor(void) {
  long tp;
  String AdminPg;

  mngsrvr_println(__func__);
  AdminPg.reserve(MOTORPGSIZE);


  if (!check_access()) {
    return;
  }

  // post handler
  if (motor_type == PosT) {
    mngsrvr_println(T_POST);

    String msg;

    // position set
    msg = mserver->arg("setpos");
    if (msg != "") {
      // get new position value from text field pos
      // this is NOT a move
      String fp = mserver->arg("pos");
      if (fp != "") {
        tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ftargetPosition = tp;
        driverboard->setposition(ftargetPosition);
        ControllerData->set_fposition(ftargetPosition);
        goto Get_Handler;
      }
    }

    // position goto
    msg = mserver->arg("gopos");
    if (msg != "") {
      // get new position value from text field pos
      // set target position: this is a move
      String fp = mserver->arg("pos");
      if (fp != "") {
        tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ftargetPosition = tp;
        portENTER_CRITICAL(&isMovingMux);
        isMoving = true;
        portEXIT_CRITICAL(&isMovingMux);
        goto Get_Handler;
      }
    }

    // maxsteps // EH Feb 2025, Jimboh
    msg = mserver->arg("setmax");
    if (msg != "") {
      String newmaxpos = mserver->arg("max");
      if (newmaxpos != "") {
        // get maxStep arg
        tp = newmaxpos.toInt();
        // test if below or equal to position
        long cpos = driverboard->getposition();
        RangeCheck(&tp, cpos, FOCUSERUPPERLIMIT);
        ControllerData->set_maxstep(tp);
      }
      goto Get_Handler;
    }

    // coil power enable cpst on off
    msg = mserver->arg("cpst");
    if (msg != "") {
      if (msg == TLC_OFF) {
        ControllerData->set_coilpower_enable(STATE_DISABLED);
        driverboard->releasemotor();
      } else if (msg = TLC_ON) {
        ControllerData->set_coilpower_enable(STATE_ENABLED);
        driverboard->enablemotor();
      }
      goto Get_Handler;
    }

    // DelayAfterMove on, off
    msg = mserver->arg("damen");
    if (msg != "") {
      if (msg == TLC_OFF) {
        ControllerData->set_delayaftermove_enable(STATE_DISABLED);
      } else if (msg == TLC_ON) {
        ControllerData->set_delayaftermove_enable(STATE_ENABLED);
      }
      goto Get_Handler;
    }

    // DelayAfterMove Time Interval 0-250ms
    msg = mserver->arg("setdamt");
    if (msg != "") {
      String tdam = mserver->arg("damt");
      if (tdam != "") {
        int damtime = tdam.toInt();
        RangeCheck(&damtime, 0, 250);
        ControllerData->set_delayaftermove_time(damtime);
      }
      goto Get_Handler;
    }

    // update motorspeed
    msg = mserver->arg("ms");
    if (msg != "") {
      int mspd = msg.toInt();
      RangeCheck(&mspd, SLOW, FAST);
      ControllerData->set_motorspeed(mspd);
      goto Get_Handler;
    }

    // motor speed delay 1000-14000
    msg = mserver->arg("setmsd");
    if (msg != "") {
      String msd = mserver->arg("msd");
      if (msd != "") {
        unsigned long newdelay = (unsigned long)msd.toInt();
        RangeCheck(&newdelay, 1000, 14000);
        ControllerData->set_brdmsdelay(newdelay);
      }
      goto Get_Handler;
    }

    // park enable on, off
    msg = mserver->arg("park");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_park_enable(STATE_ENABLED);
      } else if (msg = TLC_OFF) {
        ControllerData->set_park_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // park time in seconds
    msg = mserver->arg("setpat");
    if (msg != "") {
      String ti = mserver->arg("pat");
      int pt = ti.toInt();
      // range check 30s to 300s (5m)
      RangeCheck(&pt, 30, 300);
      ControllerData->set_parktime(pt);
      // update park_maxcount
      portENTER_CRITICAL(&parkMux);
      park_maxcount = pt * 10;
      portEXIT_CRITICAL(&parkMux);
      goto Get_Handler;
    }

    // reverse direction rdst on off
    msg = mserver->arg("rdst");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_reverse_enable(STATE_ENABLED);
      } else if (msg = TLC_OFF) {
        ControllerData->set_reverse_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // stepmode half stepper, FULL or 1/2
    msg = mserver->arg("seths");
    if (msg != "") {
      int stepm = msg.toInt();
      driverboard->setstepmode(stepm);
      goto Get_Handler;
    }

    // stepmode 1-256 : setstepmode checks range for the board
    msg = mserver->arg("stepm");
    if (msg != "") {
      int stepm = msg.toInt();
      int smtmp = ControllerData->get_brdmaxstepmode();
      RangeCheck(&stepm, STEP1, smtmp);
      driverboard->setstepmode(stepm);
      goto Get_Handler;
    }

    // stepsize enable/disable
    msg = mserver->arg("sss");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_stepsize_enable(STATE_ENABLED);
      } else if (msg == TLC_OFF) {
        ControllerData->set_stepsize_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // stepsize value
    msg = mserver->arg("setss");
    if (msg != "") {
      String st = mserver->arg("ssv");
      float steps = st.toFloat();
      ControllerData->set_stepsize(steps);
      goto Get_Handler;
    }
  }  // end of post handler

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/motor.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // Position
    AdminPg.replace("%CPO%", String(driverboard->getposition()));
    AdminPg.replace("%TPO%", String(ftargetPosition));
    AdminPg.replace("%MOV%", String(ftargetPosition));




    // Maxsteps
    AdminPg.replace("%posi%", String(driverboard->getposition() + 1));
    AdminPg.replace("%maxval%", String(ControllerData->get_maxstep()));

    // Coil Power
    if (ControllerData->get_coilpower_enable() == STATE_ENABLED) {
      AdminPg.replace("%CPS%", T_ENABLED);
      AdminPg.replace("%CPV%", TLC_OFF);
      AdminPg.replace("%CPSB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%CPS%", T_DISABLED);
      AdminPg.replace("%CPV%", TLC_ON);
      AdminPg.replace("%CPSB%", TUC_ENABLE);
    }

    // Delay after move enable/disable, use button
    if (ControllerData->get_delayaftermove_enable() == STATE_ENABLED) {
      AdminPg.replace("%DAMS%", T_ENABLED);
      AdminPg.replace("%DSO%", TLC_OFF);
      AdminPg.replace("%DSOB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%DAMS%", T_DISABLED);
      AdminPg.replace("%DSO%", TLC_ON);
      AdminPg.replace("%DSOB%", TUC_ENABLE);
    }

    // Delay after move interval time (0-250ms)
    AdminPg.replace("%damnum%", String(ControllerData->get_delayaftermove_time()));

    // Motor Speed
    switch (ControllerData->get_motorspeed()) {
      case 0:
        AdminPg.replace("%MSS%", T_CHECKED);
        AdminPg.replace("%MSM%", T_SPACE);
        AdminPg.replace("%MSF%", T_SPACE);
        break;
      case 1:
        AdminPg.replace("%MSS%", T_SPACE);
        AdminPg.replace("%MSM%", T_CHECKED);
        AdminPg.replace("%MSF%", T_SPACE);
        break;
      case 2:
        AdminPg.replace("%MSS%", T_SPACE);
        AdminPg.replace("%MSM%", T_SPACE);
        AdminPg.replace("%MSF%", T_CHECKED);
        break;
      default:
        AdminPg.replace("%MSS%", T_SPACE);
        AdminPg.replace("%MSM%", T_SPACE);
        AdminPg.replace("%MSF%", T_CHECKED);
        break;
    }

    // Motor Speed Delay value %MSD%
    AdminPg.replace("%msdnum%", String(ControllerData->get_brdmsdelay()));

    // Park, State
    if (ControllerData->get_park_enable() == STATE_ENABLED) {
      AdminPg.replace("%PTS%", T_ENABLED);
      AdminPg.replace("%PKO%", TLC_OFF);
      AdminPg.replace("%PKOB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%PTS%", T_DISABLED);
      AdminPg.replace("%PKO%", TLC_ON);
      AdminPg.replace("%PKOB%", TUC_ENABLE);
    }

    // Park status %PAS%
    if (_parkstate == NOT_PARKED) {
      AdminPg.replace("%PAS%", T_NOTPARKED);
    } else {
      AdminPg.replace("%PAS%", T_PARKED);
    }

    // Park, Timeout in seconds (0-600)
    AdminPg.replace("%panum%", String(ControllerData->get_parktime()));

    // Reverse Direction
    if (ControllerData->get_reverse_enable() == STATE_ENABLED) {
      AdminPg.replace("%RDS%", T_ENABLED);
      AdminPg.replace("%RV%", TLC_OFF);
      AdminPg.replace("%RVB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%RDS%", T_DISABLED);
      AdminPg.replace("%RV%", TLC_ON);
      AdminPg.replace("%RVB%", TUC_ENABLE);
    }

    int sm = ControllerData->get_brdstepmode();
    // SMV=Current mode, SMF=Form Start,
    // SMI=stepmodeselect SMB=button
    // STEP MODE [%SMV%] %SMF%<td> %SMI% <td> %SMB%

    // FIXED STEP MODE Boards
    if ((BoardID == PRO2ESP32R3WEMOS)
        || (BoardID == PRO2ESP32WEMOSDRV8825H)
        || (BoardID == PRO2ESP32DIY38PDRV8825)
        || (BoardID == PRO2ESP32DIY38PCL42T)
        || (BoardID == PRO2ESP32DIY38PST6128)
        || (BoardID == PRO2ESP32ST6128)
        || (BoardID == PRO2ESP32CL42T)
        || (BoardID == PRO2ESP32LOLINS2MINI)) {
      AdminPg.replace("%SMV%", String(sm));
      AdminPg.replace("%SMF%", "");
      AdminPg.replace("%SMI%", "Fixed");
      AdminPg.replace("%SMB%", "");
    }

    // HALF STEP Boards SM1..2
    else if ((BoardID == PRO2ESP32ULN2003)
             || (BoardID == PRO2ESP32L298N)
             || (BoardID == PRO2ESP32L293DMINI)
             || (BoardID == PRO2ESP32L9110S)
             || (BoardID == PRO2ESP32DIY38PL298N)
             || (BoardID == PRO2ESP32DIY38PULN2003)) {
      // half stepper boards, Button switches bewteen Step1, Step2
      if (sm == 1) {
        // Current Step mode [%SMV%]
        AdminPg.replace("%SMV%", String(sm));
        // HTML Code "<form action=\"/motor\" method=\"post\">"
        AdminPg.replace("%SMF%", "");
        // step mode select value from list, SMI
        AdminPg.replace("%SMI%", SM02);
        // button SMB
        AdminPg.replace("%SMB%", SM0B);
        AdminPg.replace("%SMT%", "1/2");
      } else {
        // Current value [%SMV%]
        AdminPg.replace("%SMV%", String(sm));
        // form SMF
        AdminPg.replace("%SMF%", "");
        // value SMI
        AdminPg.replace("%SMI%", SM01);
        // button SMB
        AdminPg.replace("%SMB%", SM0B);
        AdminPg.replace("%SMT%", "Full");
      }
    } else {
      // Stepmode 1 - 256
      // ADD S3 C6
      String smbuffer;
      smbuffer.reserve(600);  // 306-02
      int sm = ControllerData->get_brdstepmode();
      // all other boards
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
      AdminPg.replace("%SMV%", String(sm));  // current step mode
      AdminPg.replace("%SMF%", MSMF);        // form start
      AdminPg.replace("%SMI%", smbuffer);    //
      AdminPg.replace("%SMB%", SMBT);        // form end + btn
      AdminPg.replace("%SMBTN%", TUC_SET);   // btn text
    }

    // Step size enable state, shows as 0 or 1
    if (ControllerData->get_stepsize_enable() == STATE_ENABLED) {
      AdminPg.replace("%SSEV%", T_ENABLED);
      AdminPg.replace("%SSO%", TLC_OFF);
      AdminPg.replace("%SSEB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%SSEV%", T_DISABLED);
      AdminPg.replace("%SSO%", TLC_ON);
      AdminPg.replace("%SSEB%", TUC_ENABLE);
    }

    // Step Size value
    String ssv = String(ControllerData->get_stepsize());
    AdminPg.replace("%ssnum%", ssv);

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_MOTOR);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// BACKLASH
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_backlash(void) {
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(BACKLASHPGSIZE);

  if (!check_access()) {
    return;
  }

  // post handler
  if (backlash_type == PosT) {
    mngsrvr_println(T_POST);

    // backlash in enable/disable
    msg = mserver->arg("blinst");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_backlash_in_enable(STATE_ENABLED);
      } else if (msg == TLC_OFF) {
        ControllerData->set_backlash_in_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // backlash out enable/disable
    msg = mserver->arg("bloutst");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_backlash_out_enable(STATE_ENABLED);
      } else if (msg == TLC_OFF) {
        ControllerData->set_backlash_out_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // backlash in steps, setblis, blis,
    msg = mserver->arg("setblis");
    if (msg != "") {
      String st = mserver->arg("blis");
      byte steps = st.toInt();  // no need to test for < 0 and > 255 as it is a byte value
      ControllerData->set_backlashsteps_in(steps);
      goto Get_Handler;
    }

    // backlash out steps, setbos, bos
    msg = mserver->arg("setblos");
    if (msg != "") {
      String st = mserver->arg("blos");
      byte steps = st.toInt();
      ControllerData->set_backlashsteps_out(steps);
      goto Get_Handler;
    }
  }  // end of post handler

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/backlash.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    if (ControllerData->get_backlash_in_enable() == STATE_ENABLED) {
      AdminPg.replace("%BLIE%", T_ENABLED);
      AdminPg.replace("%BIE%", TLC_OFF);
      AdminPg.replace("%BIEB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%BLIE%", T_DISABLED);
      AdminPg.replace("%BIE%", TLC_ON);
      AdminPg.replace("%BIEB%", TUC_ENABLE);
    }

    AdminPg.replace("%blinum%", String(ControllerData->get_backlashsteps_in()));

    if (ControllerData->get_backlash_out_enable() == STATE_ENABLED) {
      AdminPg.replace("%BLOE%", T_ENABLED);
      AdminPg.replace("%BOE%", TLC_OFF);
      AdminPg.replace("%BOEB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%BLOE%", T_DISABLED);
      AdminPg.replace("%BOE%", TLC_ON);
      AdminPg.replace("%BOEB%", TUC_ENABLE);
    }

    AdminPg.replace("%blonum%", String(ControllerData->get_backlashsteps_out()));

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_BACKLASH);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// HPSW, STALL GUARD, TMC2209/TMC2225 CURRENT
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_hpsw(void) {
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(HPSWPGSIZE);

  if (!check_access()) {
    return;
  }

  // post handler
  if (hpsw_type == PosT) {
    mngsrvr_println(T_POST);

    // HOME POSITION SWITCH hpsw enable state on off
    msg = mserver->arg("hpswst");
    if (msg != "") {
      if ((msg == TLC_ON) || (msg == TLC_OFF)) {
        // is hpsw pin available for this board
        if (ControllerData->get_brdhpswpin() == -1) {
          mngsrvr_println(T_NOTSUPPORTED);
        } else {
          // hpsw pin is available
          if (msg == TLC_ON) {
            // enable hpsw
            ControllerData->set_hpswitch_enable(STATE_ENABLED);
          } else if (msg == TLC_OFF) {
            // disable hpsw
            ControllerData->set_hpswitch_enable(STATE_DISABLED);
          }
          // now call driverboard to init the hpsw
          if (driverboard->init_hpsw() == false) {
            mngsrvr_println(T_NOTINIT);
          }
        }
      }  // if( msg == TLC_ON || msg == TLC_OFF)
      goto Get_Handler;
    }

    // tmc interpolation
    msg = mserver->arg("ipst");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_tmcinterpolation_state(true);
        driverboard->setinterpolation(true);
      } else if (msg == TLC_OFF) {
        ControllerData->set_tmcinterpolation_state(false);
        driverboard->setinterpolation(true);
      }
      goto Get_Handler;
    }

    // tmc2209 stall guard STATE
    msg = mserver->arg("stg");
    if (msg != "") {
      // only for tmc2209 chips

      if ((BoardID == PRO2ESP32TMC2209)
          || (BoardID == PRO2ESP32TMC2209P)
          || (BoardID == PRO2ESP32TMC2209LGTM)
          || (BoardID == PRO2ESP32TMC2209XIAOC3)) {
        String st = mserver->arg("stgs");
        int sg = st.toInt();
        mngsrvr_println(StallGuardmsg);
        if (sg == 0) {
          ControllerData->set_stallguard_state(Use_Stallguard);
          mngsrvr_println(T_Use_Stallguard);
        } else if (sg == 1) {
          ControllerData->set_stallguard_state(Use_Physical_Switch);
          mngsrvr_println(T_Use_Physical_Switch);
        } else if (sg == 2) {
          ControllerData->set_stallguard_state(Use_None);
          mngsrvr_println(T_Use_None);
        } else {
          // error
          ControllerData->set_stallguard_state(Use_None);
        }
        // call driverboard to init the hpsw after
        // changing tmc2209 mode
        if (driverboard->init_hpsw() == false) {
          mngsrvr_println(T_NOTINIT);
        }
        goto Get_Handler;
      } else {
        // stall guard not supported on these boards
        mngsrvr_println(T_NOTSUPPORTED);
        // set stallguard to none
        ControllerData->set_stallguard_state(Use_None);
        goto Get_Handler;
      }
    }

    // stall guard value
    msg = mserver->arg("setsgv");
    if (msg != "") {
      String dom = mserver->arg("sgv");
      if (dom != "") {
        int sgval = dom.toInt();
        RangeCheck(&sgval, 0, 255);
        driverboard->setstallguardvalue((byte)sgval);
      }
      goto Get_Handler;
    }

    // tmc2209 current
    msg = mserver->arg("set09c");
    if (msg != "") {
      String dom = mserver->arg("2209c");
      if (dom != "") {
        int val = dom.toInt();
        driverboard->settmc2209current(val);
      }
      goto Get_Handler;
    }

    // tmc2225 current
    msg = mserver->arg("set25c");
    if (msg != "") {
      String dom = mserver->arg("2225c");
      if (dom != "") {
        int val = dom.toInt();
        driverboard->settmc2225current(val);
      }
      goto Get_Handler;
    }
  }  // end of post handler

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/hpsw.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // Home Position Switch Enable-Disable
    if (ControllerData->get_hpswitch_enable() == STATE_ENABLED) {
      AdminPg.replace("%HPI%", T_ENABLED);
      AdminPg.replace("%HPE%", TLC_OFF);
      AdminPg.replace("%HPIB%", TUC_DISABLE);
      bool hpswstatus = !((bool)digitalRead(ControllerData->get_brdhpswpin()));
      if (hpswstatus) {
        AdminPg.replace("%HPSS%", T_Closedmsg);
      } else {
        AdminPg.replace("%HPSS%", T_Openmsg);
      }
    } else {
      // hpsw is disabled
      AdminPg.replace("%HPI%", T_DISABLED);
      AdminPg.replace("%HPE%", TLC_ON);
      AdminPg.replace("%HPIB%", TUC_ENABLE);
      AdminPg.replace("%HPSS%", T_Openmsg);
    }

    // TMC2209 Stall guard
    mngsrvr_print("stallquard = ");
    mngsrvr_println(ControllerData->get_stallguard_state());
    switch (ControllerData->get_stallguard_state()) {
      case Use_Stallguard:
        AdminPg.replace("%USG%", T_CHECKED);
        AdminPg.replace("%PSW%", T_SPACE);
        AdminPg.replace("%NSW%", T_SPACE);
        break;
      case Use_Physical_Switch:
        AdminPg.replace("%USG%", T_SPACE);
        AdminPg.replace("%PSW%", T_CHECKED);
        AdminPg.replace("%NSW%", T_SPACE);
        break;
      case Use_None:
        AdminPg.replace("%USG%", T_SPACE);
        AdminPg.replace("%PSW%", T_SPACE);
        AdminPg.replace("%NSW%", T_CHECKED);
        break;
      default:
        AdminPg.replace("%USG%", T_SPACE);
        AdminPg.replace("%PSW%", T_SPACE);
        AdminPg.replace("%NSW%", T_CHECKED);
        break;
    }

    // stall guard value
    AdminPg.replace("%sgval%", String(ControllerData->get_stallguard_value()));

    // tmc2209 current mA
    AdminPg.replace("%c09%", String(ControllerData->get_tmc2209current()));

    // tmc2225 current mA
    AdminPg.replace("%c25%", String(ControllerData->get_tmc2225current()));

    // Interpolation
    if (ControllerData->get_tmcinterpolation_state()) {
      AdminPg.replace("%TIS%", T_ENABLED);
      AdminPg.replace("%ips%", TLC_OFF);
      AdminPg.replace("%IPB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%TIS%", T_DISABLED);
      AdminPg.replace("%ips%", TLC_ON);
      AdminPg.replace("%IPB%", TUC_ENABLE);
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_HPSW);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// LEDS,PB,JOYSTICKS
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_inputs(void) {
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(INPUTSPGSIZE);

  if (!check_access()) {
    return;
  }

  // post handler
  if (inputs_type == PosT) {
    mngsrvr_println(T_POST);

    // LEDS ENABLE/DISABLE leds, on, off
    msg = mserver->arg("ledst");
    if (msg != "") {
      if (msg == TLC_ON) {
        driverboard->set_leds(STATE_ENABLED);
      } else if (msg == TLC_OFF) {
        driverboard->set_leds(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // LED MODE, move or pulse
    msg = mserver->arg("lmode");
    if (msg != "") {
      if (msg == "mov") {
        ControllerData->set_inoutled_mode(LEDMOVE);
      }
      if (msg == "pul") {
        ControllerData->set_inoutled_mode(LEDPULSE);
      }
      goto Get_Handler;
    }

    // push buttons enable/disable
    msg = mserver->arg("pbst");
    if (msg != "") {
      mngsrvr_print(PushButtonsmsg);
      if (msg == TLC_ON) {
        // if current state is disabled then enable
        if (driverboard->set_pushbuttons(STATE_ENABLED) == true) {
          mngsrvr_println(T_TRUE);
        }
      } else if (msg == TLC_OFF) {
        if (driverboard->set_pushbuttons(STATE_DISABLED) == true) {
          mngsrvr_println(T_FALSE);
        }
      }
      goto Get_Handler;
    }

    // push button steps
    msg = mserver->arg("setpbn");
    if (msg != "") {
      String st = mserver->arg("pbn");
      int pt = st.toInt();
      int limit = ControllerData->get_stepsize() / 2;
      RangeCheck(&pt, 1, limit);
      ControllerData->set_pushbutton_steps(pt);
      goto Get_Handler;
    }

    // joystick1 enable/disable
    msg = mserver->arg("j1st");
    if (msg != "") {
      mngsrvr_print(Joystickmsg);
      mngsrvr_println("1");
      if (msg == TLC_ON) {
        if (driverboard->set_joystick1(STATE_ENABLED) == true) {
          mngsrvr_println(T_TRUE);
        }
      } else if (msg == TLC_OFF) {
        if (driverboard->set_joystick1(STATE_DISABLED) == true) {
          mngsrvr_println(T_FALSE);
        }
      }
      goto Get_Handler;
    }

    // joystick2 enable/disable
    msg = mserver->arg("j2st");
    if (msg != "") {
      mngsrvr_print(Joystickmsg);
      mngsrvr_println("2");
      if (msg == TLC_ON) {
        if (driverboard->set_joystick2(STATE_ENABLED) == true) {
          mngsrvr_println(T_TRUE);
        }
      } else if (msg == TLC_OFF) {
        if (driverboard->set_joystick2(STATE_DISABLED) == true) {
          mngsrvr_println(T_FALSE);
        }
      }
      goto Get_Handler;
    }
  }  // end of post handler

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/inputs.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // In-out LEDs Enable/Disable IOS ION IOB
    if (ControllerData->get_inoutled_enable() == STATE_ENABLED) {
      AdminPg.replace("%IOS%", T_ENABLED);
      AdminPg.replace("%ION%", TLC_OFF);
      AdminPg.replace("%IOB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%IOS%", T_DISABLED);
      AdminPg.replace("%ION%", TLC_ON);
      AdminPg.replace("%IOB%", TUC_ENABLE);
    }

    // In-out LEDs Mode IOM MOV MOVB
    if (ControllerData->get_inoutled_mode() == LEDPULSE) {
      AdminPg.replace("%IOM%", T_PULSE);
      AdminPg.replace("%MOV%", "mov");
      AdminPg.replace("%MOVB%", TUC_MOVE);
    } else {
      AdminPg.replace("%IOM%", T_MOVE);
      AdminPg.replace("%MOV%", "pul");
      AdminPg.replace("%MOVB%", TUC_PULSE);
    }

    // IRREMOTE STATUS
    if (irremote_status) {
      AdminPg.replace("%IRS%", T_RUNNING);
    } else {
      AdminPg.replace("%IRS%", T_STOPPED);
    }

    // Joystick1 state %J1S% J1O button %BJ1S%
    if (ControllerData->get_joystick1_enable() == STATE_ENABLED) {
      AdminPg.replace("%J1S%", T_ENABLED);
      AdminPg.replace("%J1O%", TLC_OFF);
      AdminPg.replace("%J1B%", TUC_DISABLE);
    } else {
      AdminPg.replace("%J1S%", T_DISABLED);
      AdminPg.replace("%J1O%", TLC_ON);
      AdminPg.replace("%J1B%", TUC_ENABLE);
    }

    // Joystick2 state %J2S% button %BJ2S%
    if (ControllerData->get_joystick2_enable() == STATE_ENABLED) {
      AdminPg.replace("%J2S%", T_ENABLED);
      AdminPg.replace("%J2O%", TLC_OFF);
      AdminPg.replace("%J2B%", TUC_DISABLE);
    } else {
      AdminPg.replace("%J2S%", T_DISABLED);
      AdminPg.replace("%J2O%", TLC_ON);
      AdminPg.replace("%J2B%", TUC_ENABLE);
    }

    //  Push Buttons state Enable-disable
    if (ControllerData->get_pushbutton_enable() == STATE_ENABLED) {
      AdminPg.replace("%PBS%", T_ENABLED);
      AdminPg.replace("%PBO%", TLC_OFF);
      AdminPg.replace("%PBB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%PBS%", T_DISABLED);
      AdminPg.replace("%PBO%", TLC_ON);
      AdminPg.replace("%PBB%", TUC_ENABLE);
    }

    // Push Buttons value Input field Steps
    AdminPg.replace("%pbnum%", String(ControllerData->get_pushbutton_steps()));

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_INPUTS);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// DISPLAY
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_display(void) {
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(DISPLAYPGSIZE);

  if (!check_access()) {
    return;
  }

  // post handler
  if (display_type == PosT) {
    mngsrvr_println(T_POST);

#if defined(DISPLAYTYPE)
    // display state ENABLED DISABLED
    msg = mserver->arg("en");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_display_enable(STATE_ENABLED);
      } else if (msg == TLC_OFF) {
        // check if display is running, if so stop the display
        if (display_status == STATUS_RUNNING) {
          display_clear();
          display_stop();
        }
        ControllerData->set_display_enable(STATE_DISABLED);
        display_status = STATUS_STOPPED;
        _display_screen_status = DisplayOff;
      }
      goto Get_Handler;
    }

    // display state start RUNNING STOPPED
    msg = mserver->arg("st");
    if (msg != "") {
      if (msg == TLC_START) {
        if (display_status == STATUS_RUNNING) {
          goto Get_Handler;
        }
        if (ControllerData->get_display_enable() == STATE_ENABLED) {
          display_status = display_start();
        }
      } else if (msg == TLC_STOP) {
        // check if display is running, if so stop the display
        if (display_status == STATUS_RUNNING) {
          display_clear();
          display_stop();
        }
        display_status = STATUS_STOPPED;
        _display_screen_status = DisplayOff;
      }
      goto Get_Handler;
    }
#endif  // #if defined(DISPLAYTYPE)

    // display update position when moving
    // state enable disable
    msg = mserver->arg("up");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_display_updateonmove(STATE_ENABLED);
      } else if (msg == TLC_OFF) {
        ControllerData->set_display_updateonmove(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // display page time update
    // comes from select list on page,
    // no need to rangecheck
    msg = mserver->arg("dpt");
    if (msg != "") {
      int pgtime = msg.toInt();
      ControllerData->set_display_pagetime(pgtime);
      // update display_maxcount
      portENTER_CRITICAL(&displaytimeMux);
      display_maxcount = pgtime * 10;
      portEXIT_CRITICAL(&displaytimeMux);
      goto Get_Handler;
    }

    // text     8 pages
    // lilygo   2 pages, position, temperature
    // graphics 1 page

    // brightness
    // page display option
#if defined(DISPLAYTYPE)
#if (DISPLAYTYPE == TEXT_OLED12864)
    // set brightness level, name="sbr", btn name="setbr"
    msg = mserver->arg("setbr");
    if (msg != "") {
      String br = mserver->arg("sbr");
      if (br != "") {
        byte brlevel = (byte)br.toInt();
        ControllerData->set_display_brightness(brlevel);
        display_brightness(brlevel);
      }
      goto Get_Handler;
    }

    // display page option, pg1 is at [7], 11111111b
    String pageoption = ControllerData->get_display_pageoption();
    if (pageoption == "") {
      pageoption = "00000001";
      ControllerData->set_display_pageoption(pageoption);
    }
    // make sure there are 8 digits, pad leading 0's if necessary
    while (pageoption.length() < 8) {
      pageoption = '0' + pageoption;
    }

    // when a form is submitted, only checkboxes which are currently checked are submitted to the server,
    // with the value on by default
    msg = mserver->arg("spo");
    if (msg != "") {
      msg = mserver->arg("pg1");
      if (msg == TLC_ON) {
        pageoption[7] = '1';
      } else {
        pageoption[7] = '0';
      }

      msg = mserver->arg("pg2");
      if (msg == TLC_ON) {
        pageoption[6] = '1';
      } else {
        pageoption[6] = '0';
      }

      msg = mserver->arg("pg3");
      if (msg == TLC_ON) {
        pageoption[5] = '1';
      } else {
        pageoption[5] = '0';
      }

      msg = mserver->arg("pg4");
      if (msg == TLC_ON) {
        pageoption[4] = '1';
      } else {
        pageoption[4] = '0';
      }

      msg = mserver->arg("pg5");
      if (msg == TLC_ON) {
        pageoption[3] = '1';
      } else {
        pageoption[3] = '0';
      }

      msg = mserver->arg("pg6");
      if (msg == TLC_ON) {
        pageoption[2] = '1';
      } else {
        pageoption[2] = '0';
      }

      msg = mserver->arg("pg7");
      if (msg == TLC_ON) {
        pageoption[1] = '1';
      } else {
        pageoption[1] = '0';
      }

      msg = mserver->arg("pg8");
      if (msg == TLC_ON) {
        pageoption[0] = '1';
      } else {
        pageoption[0] = '0';
      }
      ControllerData->set_display_pageoption(pageoption);
      goto Get_Handler;
    }
#endif  // #if (DISPLAYTYPE == TEXT_OLED12864)
#endif  // #if defined(DISPLAYTYPE)
  }     // end of post handler

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/display.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // DisplayType
    switch (_display_type) {
      case TEXT_OLED12864:
        AdminPg.replace("%TY%", "TEXT");
        break;
      case LILYGO_OLED6432:
        AdminPg.replace("%TY%", "LilyGo");
        break;
      case GRAPHIC_OLED12864:
        AdminPg.replace("%TY%", "Graphic");
        break;
      default:
        AdminPg.replace("%TY%", "N/A");
        break;
    }

#if defined(DISPLAYTYPE)
    // DISPLAY State Enabled Disabled
    if (ControllerData->get_display_enable() == STATE_ENABLED) {
      AdminPg.replace("%DST%", T_ENABLED);
      AdminPg.replace("%DSE%", TLC_OFF);
      AdminPg.replace("%DSB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%DST%", T_DISABLED);
      AdminPg.replace("%DSE%", TLC_ON);
      AdminPg.replace("%DSB%", TUC_ENABLE);
    }

    // DISPLAY Start/Stop Form
    if (display_status) {
      AdminPg.replace("%DSS%", T_RUNNING);
      AdminPg.replace("%DS%", TLC_STOP);
      AdminPg.replace("%DB%", TUC_STOP);
    } else {
      AdminPg.replace("%DSS%", T_STOPPED);
      AdminPg.replace("%DS%", TLC_START);
      AdminPg.replace("%DB%", TUC_START);
    }
#else
    // display not defined
    if (ControllerData->get_display_enable() == STATE_ENABLED) {
      AdminPg.replace("%DST%", T_ENABLED);
      AdminPg.replace("%DSE%", TLC_OFF);
      AdminPg.replace("%DSB%", T_DASHES);
    } else {
      AdminPg.replace("%DST%", T_DISABLED);
      AdminPg.replace("%DSE%", TLC_ON);
      AdminPg.replace("%DSB%", T_DASHES);
    }

    // DISPLAY Start/Stop Form
    if (display_status) {
      AdminPg.replace("%DSS%", T_RUNNING);
      AdminPg.replace("%DS%", TLC_STOP);
      AdminPg.replace("%DB%", T_DASHES);
    } else {
      AdminPg.replace("%DSS%", T_STOPPED);
      AdminPg.replace("%DS%", TLC_START);
      AdminPg.replace("%DB%", T_DASHES);
    }
#endif  // #if defined(DISPLAYTYPE)

    // Show Position when moving
    // Enable/Disable
    if (ControllerData->get_display_updateonmove() == STATE_ENABLED) {
      AdminPg.replace("%DSPM%", T_ENABLED);
      AdminPg.replace("%SPE%", TLC_OFF);
      AdminPg.replace("%SPB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%DSPM%", T_DISABLED);
      AdminPg.replace("%SPE%", TLC_ON);
      AdminPg.replace("%SPB%", TUC_ENABLE);
    }

    // Page display time value
    int pt = ControllerData->get_display_pagetime();
    String ptbuffer;
    ptbuffer.reserve(1024);
    switch (pt) {
      case 2:
        ptbuffer = ptbuffer + DPT2Y;
        ptbuffer = ptbuffer + DPT4N;
        ptbuffer = ptbuffer + DPT6N;
        ptbuffer = ptbuffer + DPT8N;
        ptbuffer = ptbuffer + DPT10N;
        break;
      case 4:
        ptbuffer = ptbuffer + DPT2N;
        ptbuffer = ptbuffer + DPT4Y;
        ptbuffer = ptbuffer + DPT6N;
        ptbuffer = ptbuffer + DPT8N;
        ptbuffer = ptbuffer + DPT10N;
        break;
      case 6:
        ptbuffer = ptbuffer + DPT2N;
        ptbuffer = ptbuffer + DPT4N;
        ptbuffer = ptbuffer + DPT6Y;
        ptbuffer = ptbuffer + DPT8N;
        ptbuffer = ptbuffer + DPT10N;
        break;
      case 8:
        ptbuffer = ptbuffer + DPT2N;
        ptbuffer = ptbuffer + DPT4N;
        ptbuffer = ptbuffer + DPT6N;
        ptbuffer = ptbuffer + DPT8Y;
        ptbuffer = ptbuffer + DPT10N;
        break;
      case 10:
        ptbuffer = ptbuffer + DPT2N;
        ptbuffer = ptbuffer + DPT4N;
        ptbuffer = ptbuffer + DPT6N;
        ptbuffer = ptbuffer + DPT8N;
        ptbuffer = ptbuffer + DPT10Y;
        break;
      default:
        ptbuffer = ptbuffer + DPT2N;
        ptbuffer = ptbuffer + DPT4Y;
        ptbuffer = ptbuffer + DPT6N;
        ptbuffer = ptbuffer + DPT8N;
        ptbuffer = ptbuffer + DPT10N;
        break;
    }
    AdminPg.replace("%PTI%", ptbuffer);

    // Brightness, Text Display Only, %PBR%
    // DisplayType Text
    if (_display_type == TEXT_OLED12864) {
      AdminPg.replace("%PBR%", P_BR);
      AdminPg.replace("%br%", String(ControllerData->get_display_brightness()));
      // Page Options, Text Display
      AdminPg.replace("%PDO%", P_DO);
      AdminPg.replace("%TIC%", TitleColor);  // required because P_DO has a header
      // This code only works for text display
      // page display options
      // %P1% to %P8%
      // need to get display options
      // and then set each checkbox
      String pageoption = ControllerData->get_display_pageoption();
      // now build the page option html code
      // start with page1, which is right most bit
      // if 0, then unchecked, else if 1 then checked
      // read it in reverse order
      if (pageoption[7] == '0') {
        AdminPg.replace("%P1%", H_PAGE1_UNCHECKED);
      } else {
        AdminPg.replace("%P1%", H_PAGE1_CHECKED);
      }
      if (pageoption[6] == '0') {
        AdminPg.replace("%P2%", H_PAGE2_UNCHECKED);
      } else {
        AdminPg.replace("%P2%", H_PAGE2_CHECKED);
      }
      if (pageoption[5] == '0') {
        AdminPg.replace("%P3%", H_PAGE3_UNCHECKED);
      } else {
        AdminPg.replace("%P3%", H_PAGE3_CHECKED);
      }
      if (pageoption[4] == '0') {
        AdminPg.replace("%P4%", H_PAGE4_UNCHECKED);
      } else {
        AdminPg.replace("%P4%", H_PAGE4_CHECKED);
      }
      if (pageoption[3] == '0') {
        AdminPg.replace("%P5%", H_PAGE5_UNCHECKED);
      } else {
        AdminPg.replace("%P5%", H_PAGE5_CHECKED);
      }
      if (pageoption[2] == '0') {
        AdminPg.replace("%P6%", H_PAGE6_UNCHECKED);
      } else {
        AdminPg.replace("%P6%", H_PAGE6_CHECKED);
      }
      if (pageoption[1] == '0') {
        AdminPg.replace("%P7%", H_PAGE7_UNCHECKED);
      } else {
        AdminPg.replace("%P7%", H_PAGE7_CHECKED);
      }
      if (pageoption[0] == '0') {
        AdminPg.replace("%P8%", H_PAGE8_UNCHECKED);
      } else {
        AdminPg.replace("%P8%", H_PAGE8_CHECKED);
      }
    } else {
      // for all other displays LilyGo Graphics
      AdminPg.replace("%PBR%", " ");
      AdminPg.replace("%PDO%", " ");
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_DISPLAY);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// TEMPERATURE
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_temp(void) {
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(TEMPPGSIZE);

  if (!check_access()) {
    return;
  }

  // post handler
  if (temp_type == PosT) {
    mngsrvr_println(T_POST);

    // Temperature Probe ENABLE/DISABLE, tps, enabled. not enabled
    msg = mserver->arg("tps");
    if (msg != "") {
      if (msg == TLC_ON) {
        ControllerData->set_tempprobe_enable(STATE_ENABLED);
      } else if (msg == TLC_OFF) {
        // if running then stop it first
        if (tempprobe_status == STATUS_RUNNING) {
          tempprobe->stop();
        }
        tempprobe_status = STATUS_STOPPED;
        ControllerData->set_tempprobe_enable(STATE_DISABLED);
      }
      goto Get_Handler;
    }

    // PROBE START-STOP
    msg = mserver->arg("tpru");
    if (msg != "") {
      if (msg == "start") {
        if (ControllerData->get_brdtemppin() != -1) {
          if (ControllerData->get_tempprobe_enable() == STATE_ENABLED) {
            tempprobe_status = tempprobe->start();
          }
        }
      } else if (msg == "stop") {
        if (tempprobe_status) {
          tempprobe->stop();
        }
        tempprobe_status = STATUS_STOPPED;
      }
      goto Get_Handler;
    }

    // Temperature probe celsius/fahrenheit
    msg = mserver->arg("tm");
    if (msg != "") {
      if (msg == "cel") {
        ControllerData->set_tempmode(CELSIUS);
      } else if (msg == "fah") {
        ControllerData->set_tempmode(FAHRENHEIT);
      }
      goto Get_Handler;
    }

    // Temperature probe resolution
    // comes from list on page, no need to check
    msg = mserver->arg("tpr");
    if (msg != "") {
      int tr = msg.toInt();
      ControllerData->set_tempresolution((byte)tr);
      goto Get_Handler;
    }

    // Temperature Compensation Direction
    msg = mserver->arg("tcd");
    if (msg != "") {
      if (msg == "in") {
        ControllerData->set_tcdirection(TC_DIRECTION_IN);
      } else if (msg == "out") {
        ControllerData->set_tcdirection(TC_DIRECTION_OUT);
      }
      goto Get_Handler;
    }

    // Temperature Coefficient 0-100
    msg = mserver->arg("settc");
    if (msg != "") {
      String st = mserver->arg("tce");
      int tc = st.toInt();
      RangeCheck(&tc, 0, 100);
      ControllerData->set_tempcoefficient(tc);
      goto Get_Handler;
    }

    // Temp Comp On Load
    String msg = mserver->arg("tcl");
    if (msg != "") {
      if (msg == TLC_ENABLE) {
        ControllerData->set_tempcomp_onload(STATE_ENABLED);
      } else if (msg == TLC_DISABLE) {
        ControllerData->set_tempcomp_onload(STATE_DISABLED);
      }
      goto Get_Handler;
    }
  }  // end of post handler

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/temp.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // Temperature Probe State Enable/Disable
    if (ControllerData->get_tempprobe_enable() == STATE_ENABLED) {
      AdminPg.replace("%TPS%", T_ENABLED);
      AdminPg.replace("%TPE%", TLC_OFF);
      AdminPg.replace("%TPEB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%TPS%", T_DISABLED);
      AdminPg.replace("%TPE%", TLC_ON);
      AdminPg.replace("%TPEB%", TUC_ENABLE);
    }

    // Temperature Probe Status Start/Stop
    if (tempprobe_status == STATUS_RUNNING) {
      AdminPg.replace("%TPR%", T_RUNNING);
      AdminPg.replace("%TPG%", TLC_STOP);
      AdminPg.replace("%TPGB%", TUC_STOP);
    } else {
      AdminPg.replace("%TPR%", T_STOPPED);
      AdminPg.replace("%TPG%", TLC_START);
      AdminPg.replace("%TPGB%", TUC_START);
    }

    // Temperature Mode %TPM%, %BTPM%
    // Celcius=1, Fahrenheit=0
    if (ControllerData->get_tempmode() == CELSIUS) {
      // celsius - Change to Fahrenheit
      AdminPg.replace("%TPM%", T_CELSIUS);
      AdminPg.replace("%TM%", "fah");
      AdminPg.replace("%TMB%", T_F);
    } else {
      // Fahrenheit - change to celsius
      AdminPg.replace("%TPM%", T_FAHRENHEIT);
      AdminPg.replace("%TM%", "cel");
      AdminPg.replace("%TMB%", T_C);
    }

    // Temperature Resolution
    String resv;

    int tr = ControllerData->get_tempresolution();

    if (tr == 9) {
      resv = "0.5d";
      AdminPg.replace("%TRV%", resv);
      AdminPg.replace("%TR9%", T_SELECTED);
      AdminPg.replace("%TR10%", T_SPACE);
      AdminPg.replace("%TR11%", T_SPACE);
      AdminPg.replace("%TR12%", T_SPACE);
    } else if (tr == 10) {
      resv = "0.25d";
      AdminPg.replace("%TRV%", resv);
      AdminPg.replace("%TR9%", T_SPACE);
      AdminPg.replace("%TR10%", T_SELECTED);
      AdminPg.replace("%TR11%", T_SPACE);
      AdminPg.replace("%TR12%", T_SPACE);
    } else if (tr == 11) {
      resv = "0.125d";
      AdminPg.replace("%TRV%", resv);
      AdminPg.replace("%TR9%", T_SPACE);
      AdminPg.replace("%TR10%", T_SPACE);
      AdminPg.replace("%TR11%", T_SELECTED);
      AdminPg.replace("%TR12%", T_SPACE);
    } else if (tr == 12) {
      resv = "0.0625";
      AdminPg.replace("%TRV%", resv);
      AdminPg.replace("%TR9%", T_SPACE);
      AdminPg.replace("%TR10%", T_SPACE);
      AdminPg.replace("%TR11%", T_SPACE);
      AdminPg.replace("%TR12%", T_SELECTED);
    } else {
      resv = "0.25d";
      AdminPg.replace("%TRV%", resv);
      AdminPg.replace("%TR9%", T_SPACE);
      AdminPg.replace("%TR10%", T_SELECTED);
      AdminPg.replace("%TR11%", T_SPACE);
      AdminPg.replace("%TR12%", T_SPACE);
    }

    // Temperature Compensation Direction value %TCD% %BTCD%
    // TC_DIRECTION_IN or TC_DIRECTION_OUT
    if (ControllerData->get_tcdirection() == TC_DIRECTION_IN) {
      AdminPg.replace("%TCD%", T_IN);
      AdminPg.replace("%TCO%", TLC_OUT);
      AdminPg.replace("%TCOB%", TUC_OUT);
    } else {
      AdminPg.replace("%TCD%", T_OUT);
      AdminPg.replace("%TCO%", TLC_IN);
      AdminPg.replace("%TCOB%", TUC_IN);
    }

    // Temp Comp Coefficent
    AdminPg.replace("%tcnum%", String(ControllerData->get_tempcoefficient()));

    // Temp Comp On Load
    if (ControllerData->get_tempcomp_onload() == STATE_ENABLED) {
      AdminPg.replace("%TOL%", T_ENABLED);
      AdminPg.replace("%TCL%", TLC_DISABLE);
      AdminPg.replace("%TCLB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%TOL%", T_DISABLED);
      AdminPg.replace("%TCL%", TLC_ENABLE);
      AdminPg.replace("%TCLB%", TUC_ENABLE);
    }

    // Temp Comp Available
    if (tempcomp_available) {
      AdminPg.replace("%TCA%", T_TRUE);
    } else {
      AdminPg.replace("%TCA%", T_FALSE);
    }

    // Temp Comp State
    if (tempcomp_state) {
      AdminPg.replace("%TCS%", T_TRUE);
    } else {
      AdminPg.replace("%TCS%", T_FALSE);
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_TEMP);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// MISC
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_misc(void) {
  String AdminPg;

  mngsrvr_println(__func__);
  AdminPg.reserve(MISCPGSIZE);

  if (!check_access()) {
    return;
  }

  // post handler
  if (misc_type == PosT) {
    mngsrvr_println(T_POST);

    String msg;

    // DeviceName
    msg = mserver->arg("setdname");
    if (msg != "") {
      String dom = mserver->arg("dname");
      if (dom != "") {
        if (dom.length() < 12) {
          ControllerData->set_devicename(dom);
          dom.toCharArray(DeviceName, dom.length() + 1);
#if defined(USE_DEVICENAME_AS_HOSTNAME)
          String Host_Name = ControllerData->get_devicename();
          Host_Name.toCharArray(Controller_HostName, Host_Name.length() + 1);
          WiFi.setHostname(Controller_HostName);  // Marco
#endif
        } else {
          mngsrvr_print(Errormsg);
          mngsrvr_println(DeviceNamemsg);
        }
      }
      goto Get_Handler;
    }

    // MDNS Name
    msg = mserver->arg("mdna");
    if (msg != "") {
      String newname = msg;
      if (msg.length() > MDNSNAME_MAXLENGTH) {
        newname = msg.substring(0, MDNSNAME_MAXLENGTH);
      } else {
        mngsrvr_print(Errormsg);
        mngsrvr_println(MDNSNamemsg);
      }
      // update cached entry
      newname.toCharArray(MDNSName, newname.length() + 1);
      ControllerData->set_mdnsname(newname);
      goto Get_Handler;
    }

    // reboot delay 0-10
    msg = mserver->arg("setrd");
    if (msg != "") {
      String dly = mserver->arg("rb");
      if (dly != "") {
        int delay = dly.toInt();
        RangeCheck(&delay, 0, 10);
        ControllerData->set_rebootdelay(delay);
      }
      goto Get_Handler;
    }

    // set header color
    msg = mserver->arg("hcset");
    if (msg != "") {
      String str = mserver->arg("hci");
      if (str != "") {
        bool flag = true;
        // check that all are hex digits 0..9 and a..f
        int len = str.length();
        for (int i = 0; i < len; i++) {
          char ch = str[i];
          if (is_hexdigit(ch) == false) {
            flag = false;
          }
        }
        if (flag) {
          ControllerData->set_headercolor(str);
          str.toCharArray(HeaderColor, str.length() + 1);
        }
      }
      goto Get_Handler;
    }

    // set page title color
    msg = mserver->arg("tiset");
    if (msg != "") {
      String str = mserver->arg("tic");
      if (str != "") {
        bool flag = true;
        // check that all are hex digits 0..9 and a..f
        int len = str.length();
        for (int i = 0; i < len; i++) {
          char ch = str[i];
          if (is_hexdigit(ch) == false) {
            flag = false;
          }
        }
        if (flag) {
          ControllerData->set_titlecolor(str);
          str.toCharArray(TitleColor, str.length() + 1);
        }
      }
      goto Get_Handler;
    }

    // set page subtitle color
    msg = mserver->arg("stiset");
    if (msg != "") {
      String str = mserver->arg("stic");
      if (str != "") {
        bool flag = true;
        // check that all are hex digits 0..9 and a..f
        int len = str.length();
        for (int i = 0; i < len; i++) {
          char ch = str[i];
          if (is_hexdigit(ch) == false) {
            flag = false;
          }
        }
        if (flag) {
          ControllerData->set_subtitlecolor(str);
          str.toCharArray(SubTitleColor, str.length() + 1);
        }
      }
      goto Get_Handler;
    }

    // set text color
    msg = mserver->arg("tecset");
    if (msg != "") {
      String str = mserver->arg("tci");
      if (str != "") {
        bool flag = true;
        // check that all are hex digits 0..9 and a..f
        int len = str.length();
        for (int i = 0; i < len; i++) {
          char ch = str[i];
          if (is_hexdigit(ch) == false) {
            flag = false;
          }
        }
        if (flag) {
          ControllerData->set_textcolor(str);
          str.toCharArray(TextColor, str.length() + 1);
        }
      }
      goto Get_Handler;
    }

    // set background color
    msg = mserver->arg("bcset");
    if (msg != "") {
      String str = mserver->arg("bci");
      if (str != "") {
        bool flag = true;
        // check that all are hex digits 0..9 and a..f
        int len = str.length();
        for (int i = 0; i < len; i++) {
          char ch = str[i];
          if (is_hexdigit(ch) == false) {
            flag = false;
          }
        }
        if (flag) {
          ControllerData->set_backcolor(str);
          str.toCharArray(BackColor, str.length() + 1);
        }
      }
      goto Get_Handler;
    }

    // set footer color
    msg = mserver->arg("fcset");
    if (msg != "") {
      String str = mserver->arg("fci");
      if (str != "") {
        bool flag = true;
        // check that all are hex digits 0..9 and a..f
        int len = str.length();
        for (int i = 0; i < len; i++) {
          char ch = str[i];
          if (is_hexdigit(ch) == false) {
            flag = false;
          }
        }
        if (flag) {
          ControllerData->set_footercolor(str);
          str.toCharArray(FooterColor, str.length() + 1);
        }
      }
      goto Get_Handler;
    }

    // load color scheme
    msg = mserver->arg("cload");
    if (msg != "") {
      // get index
      String cs = mserver->arg("lcs");
      int idx = cs.toInt();
      mngsrvr_print(_LoadColorSchememsg);
      mngsrvr_println(idx);
      ControllerData->set_colorscheme(idx - 1);
      load_color_scheme(idx - 1);
      goto Get_Handler;
    }

    // Save Color Scheme
    msg = mserver->arg("csave");
    if (msg != "") {
      // get index
      String cs = mserver->arg("lcs");
      int idx = cs.toInt();
      mngsrvr_print(_SaveColorSchememsg);
      mngsrvr_println(cs);
      ControllerData->set_colorscheme(idx);
      mngsrvr_print(_SetColorSchememsg);
      mngsrvr_println(idx);
      // save the color scheme file
      // get the name of the selected file
      // idx 0 = colors1.json
      // idx 5 = colors6.json
      save_color_scheme(idx - 1);
      goto Get_Handler;
    }
  }  // end of post handler

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/misc.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // CONTROLLER MODE
    if (myfp2esp32mode == ACCESSPOINT) {
      AdminPg.replace("%MOD%", T_ACCESSPOINT);
    } else {
      AdminPg.replace("%MOD%", T_STATION);
    }

    // STATIC IP
#if defined(IPADDRESSMODE)
    if (IPADDRESSMODE == STATICIP) {
      AdminPg.replace("%IPS%", T_ON);
    } else {
      AdminPg.replace("%IPS%", T_OFF);
    }
#else
    AdminPg.replace("%IPS%", T_NOTDEFINED);
#endif  // #if defined(IPADDRESSMODE)

    // DEVICE NAME
    AdminPg.replace("%dnam%", DeviceName);

    // MDNS Name
    AdminPg.replace("%MDN%", ControllerData->get_mdnsname());

    // REBOOT DELAY
    AdminPg.replace("%rbd%", String(ControllerData->get_rebootdelay()));

    // build pg form for web page colors

    // Header Group Color
    AdminPg.replace("%HC%", String(ControllerData->get_headercolor()));
    AdminPg.replace("%hcnum%", ControllerData->get_headercolor());

    // Title Color default
    AdminPg.replace("%TC%", String(ControllerData->get_titlecolor()));
    AdminPg.replace("%tinum%", ControllerData->get_titlecolor());

    // Sub-Title Color default
    AdminPg.replace("%STC%", String(ControllerData->get_subtitlecolor()));
    AdminPg.replace("%stinum%", ControllerData->get_subtitlecolor());

    // Text Color
    AdminPg.replace("%EC%", String(ControllerData->get_textcolor()));
    AdminPg.replace("%tcnum%", ControllerData->get_textcolor());

    // Footer color input text field
    AdminPg.replace("%FC%", ControllerData->get_footercolor());
    AdminPg.replace("%fcnum%", ControllerData->get_footercolor());

    // Background color input text field
    AdminPg.replace("%BC%", ControllerData->get_backcolor());
    AdminPg.replace("%bcnum%", ControllerData->get_backcolor());

    // Load On Boot: Color Scheme Enable
    if (ControllerData->get_colschenable()) {
      AdminPg.replace("%lcsb%", T_ENABLED);
      AdminPg.replace("%LCS%", TLC_OFF);
      AdminPg.replace("%CSB%", TUC_DISABLE);
    } else {
      AdminPg.replace("%lcsb%", T_DISABLED);
      AdminPg.replace("%LCS%", TLC_ON);
      AdminPg.replace("%CSB%", TUC_ENABLE);
    }

    // LOAD default color scheme file
    String csbuffer;
    String csname;
    csbuffer.reserve(1024);
    // Default Scheme
    int colorindex = ControllerData->get_colorscheme();
    mngsrvr_print(_ColorSchememsg);
    mngsrvr_println(colorindex);
    switch (colorindex) {
      case 0:
        csname = "/colors/colors1.json";
        csbuffer += CS1S;
        csbuffer += CS2N;
        csbuffer += CS3N;
        csbuffer += CS4N;
        csbuffer += CS5N;
        csbuffer += CS6N;
        break;
      case 1:
        csname = "/colors/colors2.json";
        csbuffer += CS1N;
        csbuffer += CS2S;
        csbuffer += CS3N;
        csbuffer += CS4N;
        csbuffer += CS5N;
        csbuffer += CS6N;
        break;
      case 2:
        csname = "/colors/colors3.json";
        csbuffer += CS1N;
        csbuffer += CS2N;
        csbuffer += CS3S;
        csbuffer += CS4N;
        csbuffer += CS5N;
        csbuffer += CS6N;
        break;
      case 3:
        csname = "/colors/colors4.json";
        csbuffer += CS1N;
        csbuffer += CS2N;
        csbuffer += CS3N;
        csbuffer += CS4S;
        csbuffer += CS5N;
        csbuffer += CS6N;
        break;
      case 4:
        csname = "/colors/colors5.json";
        csbuffer += CS1N;
        csbuffer += CS2N;
        csbuffer += CS3N;
        csbuffer += CS4N;
        csbuffer += CS5S;
        csbuffer += CS6N;
        break;
      case 5:
        csname = "/colors/colors6.json";
        csbuffer += CS1N;
        csbuffer += CS2N;
        csbuffer += CS3N;
        csbuffer += CS4N;
        csbuffer += CS5N;
        csbuffer += CS6S;
        break;
      default:
        csname = "/colors/colors6.json";
        csbuffer += CS1N;
        csbuffer += CS2N;
        csbuffer += CS3N;
        csbuffer += CS4N;
        csbuffer += CS5N;
        csbuffer += CS6S;
    }

    // Default Color Scheme
    AdminPg.replace("%DCDF%", csname);
    mngsrvr_print(_ColorSchememsg);
    mngsrvr_println(csbuffer);
    // Drop Down List
    AdminPg.replace("%CS%", csbuffer);

    // filename for load is inline
    // filename for save is inline

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_MISC);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// void listDir(const char *, uint8_t);
// recursive scan of filesystem
// ------------------------------------------------------
void MANAGEMENT_SERVER::listDir(const char *dirname, uint8_t levels) {
  mngsrvr_println(__func__);
  mngsrvr_println(dirname);

  File root = LittleFS.open(dirname);
  if (!root) {
    mngsrvr_println(_ErrorOpenDirectorymsg);
    mngsrvr_println(dirname);
    return;
  }
  if (!root.isDirectory()) {
    mngsrvr_println(_EIsNotDirectorymsg);
    return;
  }

  File file = root.openNextFile();
  while (file) {
    if (file.isDirectory()) {
      FileList += "dir:  /";
      FileList += file.name();
      //FileList += "\" }, \n";
      FileList += "</br>";
      if (levels) {
        listDir(file.path(), levels - 1);
      }
    } else {
      // this is a file
      FileList += "file: ";
      if (dirname != "/") {
        FileList += String(dirname) + "/";
      } else {
        FileList += String(dirname);
      }
      FileList += file.name();
      FileList += ", size: ";
      //FileList += String(file.size()) + " }, \n";
      FileList += String(file.size()) + "</br>";
    }
    file = root.openNextFile();
  }
}

// ------------------------------------------------------
// void get_filelist(void);
// lists all files in file system
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_filelist(void) {
  String AdminPg;

  mngsrvr_println(__func__);

  if (!check_access()) {
    return;
  }

  AdminPg.reserve(FILESPGSIZE);
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/filelist.html", T_READFILE);
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);
    
    FileList = "</br>";
    listDir("/", 2);    // is recursive to 2 levels
    FileList += "</br>";

    AdminPg += FileList;
    AdminPg += "<p></p><a id=\"_btm\"></a><a href=\"#_top\">_top</a>";
    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
    //mserver->send(REQUESTOK, "text/javascript; charset=utf-8", AdminPg);
    mngsrvr_print(Sizemsg);
    mngsrvr_println(AdminPg.length());    
    mserver->send(REQUESTOK, TEXTHTML, AdminPg); 
  }
}


// ------------------------------------------------------
// MOVE
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_move(void) {
  bool imstate;
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(MOVEPGSIZE);

  if (!check_access()) {
    return;
  }

  if (move_type == PosT) {
    mngsrvr_println(T_POST);

    // cache maxstep
    long max = (long)ControllerData->get_maxstep();

    // check for HALT request
    String tmp = mserver->arg("ha");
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
      } else {
        mngsrvr_println(_EHaltNotMovingmsg);
      }
      goto Get_Handler;
    }

    // check for moves
    long pos = 0;
    if (mserver->arg("mvl500") != "") {
      pos = -500;
    } else if (mserver->arg("mvl100") != "") {
      pos = -100;
    } else if (mserver->arg("mvl10") != "") {
      pos = -10;
    } else if (mserver->arg("mvl1") != "") {
      pos = -1;
    } else if (mserver->arg("mvp1") != "") {
      pos = 1;
    } else if (mserver->arg("mvp10") != "") {
      pos = 10;
    } else if (mserver->arg("mvp100") != "") {
      pos = 100;
    } else if (mserver->arg("mvp500") != "") {
      pos = 500;
    }
    if (pos != 0) {
      // a move button was pressed, so now process the move
      // get current focuser position
      long curpos = driverboard->getposition();
      // calculate target
      long target = curpos + pos;
      // range check target position
      RangeCheck(&target, 0L, max);
      // apply the move
      ftargetPosition = target;
      goto Get_Handler;
    }

    // so it was not a move button. check for the goto button
    // handle goto
    String fp = mserver->arg("pos");
    if (fp != "") {
      long target = fp.toInt();
      RangeCheck(&target, 0L, max);
      // apply the move
      ftargetPosition = target;
      goto Get_Handler;
    }

    // update motorspeed
    msg = mserver->arg("ms");
    if (msg != "") {
      int mspd = msg.toInt();
      RangeCheck(&mspd, SLOW, FAST);
      ControllerData->set_motorspeed(mspd);
      goto Get_Handler;
    }

    // motor speed delay 1000-14000
    msg = mserver->arg("setmsd");
    if (msg != "") {
      String msd = mserver->arg("msd");
      if (msd != "") {
        unsigned long newdelay = (unsigned long)msd.toInt();
        RangeCheck(&newdelay, 1000, 14000);
        ControllerData->set_brdmsdelay(newdelay);
      }
      goto Get_Handler;
    }
  }
  // end of move_post

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/adminmove.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    String pos = String(driverboard->getposition());
    AdminPg.replace("%CPO%", pos);
    pos = String(ControllerData->get_maxstep());
    AdminPg.replace("%MAX%", pos);
    AdminPg.replace("%TPO%", String(ftargetPosition));

    portENTER_CRITICAL(&isMovingMux);
    imstate = isMoving;
    portEXIT_CRITICAL(&isMovingMux);
    if (imstate) {
      AdminPg.replace("%MOV%", T_TRUE);
    } else {
      AdminPg.replace("%MOV%", T_FALSE);
    }
    // Move form
    // now buttons -500 to +500, each button is its own form

    // position and goto position button
    // Position [value span id POS2 %CP%] Input Field %PI% button %BP%
    pos = String(driverboard->getposition());
    AdminPg.replace("%CP%", pos);

    // motorspeed
    int mspd = ControllerData->get_motorspeed();

    switch (mspd) {
      case 0:
        AdminPg.replace("%MSS%", T_CHECKED);
        AdminPg.replace("%MSM%", T_SPACE);
        AdminPg.replace("%MSF%", T_SPACE);
        break;
      case 1:
        AdminPg.replace("%MSS%", T_SPACE);
        AdminPg.replace("%MSM%", T_CHECKED);
        AdminPg.replace("%MSF%", T_SPACE);
        break;
      case 2:
        AdminPg.replace("%MSS%", T_SPACE);
        AdminPg.replace("%MSM%", T_SPACE);
        AdminPg.replace("%MSF%", T_CHECKED);
        break;
      default:
        AdminPg.replace("%MSS%", T_SPACE);
        AdminPg.replace("%MSM%", T_SPACE);
        AdminPg.replace("%MSF%", T_CHECKED);
        break;
    }

    // motor speed delay value %MSD%
    AdminPg.replace("%msdnum%", String(ControllerData->get_brdmsdelay()));

    // Halt in motor.html file

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_MOVE);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// LINKS
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_links(void) {
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(LINKSPGSIZE);

  if (!check_access()) {
    return;
  }

  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/links.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_LINKS);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}


// ------------------------------------------------------
// LOCK
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_lock(void) {
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(LOCKPGSIZE);

  if (!check_access()) {
    return;
  }

  // post handler
  if (lockupdate_type == PosT) {
    String msg;

    // lock-update
    msg = mserver->arg("startloc");
    if (msg != "") {
      ControllerData->set_updatelock(LOCKED);
      mngsrvr_println(_TLC_Lockedmsg);
      goto Get_Handler;
    }
    msg = mserver->arg("stoploc");
    if (msg != "") {
      ControllerData->set_updatelock(NOT_LOCKED);
      mngsrvr_println(_TLC_Unlockedmsg);
      goto Get_Handler;
    }

    // delete controller config files
    // only delete if lock is true
    if (ControllerData->get_updatelock() == LOCKED) {
      // Cntlr Board Data
      LittleFS.remove("/cntlr_board.json");
      // Cntlr Focuser Data
      LittleFS.remove("/cntlr_focuser.json");
      // Cntlr Position/Direction
      //LittleFS.remove("/cntlr_var.json";
    } else {
      mngsrvr_println(_ErrorDeleteWhenUnlockedmsg);
    }

    // reboot controller
    // only reboot if lock is true
    if (ControllerData->get_updatelock() == LOCKED) {
      reboot_esp32(ControllerData->get_rebootdelay(), false);
    } else {
      mngsrvr_println(_ErrorDeleteWhenUnlockedmsg);
    }
  }

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/lock.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    if (ControllerData->get_updatelock() == STATE_ENABLED) {
      AdminPg.replace("%LOC%", _TLC_Lockedmsg);
      AdminPg.replace("%SLOC%", "stoploc");
      AdminPg.replace("%LOCT%", _TUC_UNLOCK);
    } else {
      AdminPg.replace("%LOC%", _TLC_Unlockedmsg);
      AdminPg.replace("%SLOC%", "startloc");
      AdminPg.replace("%LOCT%", _TUC_LOCK);
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_LINKS);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}


// ------------------------------------------------------
// PRESETS
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_presets(void) {
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(PRESETSPGSIZE);

  if (!check_access()) {
    return;
  }

  // post handler
  if (mpresets_type == PosT) {
    mngsrvr_println(T_POST);

    // if a HALT request
    String halt_str = mserver->arg("ha");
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
        mngsrvr_println(NotMovingHalt);
      }
      goto Get_Handler;
    }

    // Clear all
    String clr = mserver->arg("clr");
    if (clr != "") {
      mngsrvr_println(ClearPresetsmsg);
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
    String fp_str = mserver->arg("setp0");
    if (fp_str != "") {
      String fp = mserver->arg("p0");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(0, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 0
    fp_str = mserver->arg("gop0");
    if (fp_str != "") {
      String fp = mserver->arg("p0");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(0, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 1
    fp_str = mserver->arg("setp1");
    if (fp_str != "") {
      String fp = mserver->arg("p1");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(1, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 1
    fp_str = mserver->arg("gop1");
    if (fp_str != "") {
      String fp = mserver->arg("p1");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(1, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 2
    fp_str = mserver->arg("setp2");
    if (fp_str != "") {
      String fp = mserver->arg("p2");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(2, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 2
    fp_str = mserver->arg("gop2");
    if (fp_str != "") {
      String fp = mserver->arg("p2");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(2, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 3
    fp_str = mserver->arg("setp3");
    if (fp_str != "") {
      String fp = mserver->arg("p3");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(3, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 3
    fp_str = mserver->arg("gop3");
    if (fp_str != "") {
      String fp = mserver->arg("p3");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(3, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 4
    fp_str = mserver->arg("setp4");
    if (fp_str != "") {
      String fp = mserver->arg("p4");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(4, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 4
    fp_str = mserver->arg("gop4");
    if (fp_str != "") {
      String fp = mserver->arg("p4");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(4, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 5
    fp_str = mserver->arg("setp5");
    if (fp_str != "") {
      String fp = mserver->arg("p5");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(5, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 5
    fp_str = mserver->arg("gop5");
    if (fp_str != "") {
      String fp = mserver->arg("p5");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(5, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 6
    fp_str = mserver->arg("setp6");
    if (fp_str != "") {
      String fp = mserver->arg("p6");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(6, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 6
    fp_str = mserver->arg("gop6");
    if (fp_str != "") {
      String fp = mserver->arg("p6");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(6, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 7
    fp_str = mserver->arg("setp7");
    if (fp_str != "") {
      String fp = mserver->arg("p7");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(7, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 7
    fp_str = mserver->arg("gop7");
    if (fp_str != "") {
      String fp = mserver->arg("p7");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(7, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 8
    fp_str = mserver->arg("setp8");
    if (fp_str != "") {
      String fp = mserver->arg("p8");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(8, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 8
    fp_str = mserver->arg("gop8");
    if (fp_str != "") {
      String fp = mserver->arg("p8");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(8, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

    // if set focuser preset 9
    fp_str = mserver->arg("setp9");
    if (fp_str != "") {
      String fp = mserver->arg("p9");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(9, tp);
      }
      goto Get_Handler;
    }

    // if goto focuser preset 9
    fp_str = mserver->arg("gop9");
    if (fp_str != "") {
      String fp = mserver->arg("p9");
      if (fp != "") {
        long tp = (long) fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(9, tp);
        ftargetPosition = tp;
      }
      goto Get_Handler;
    }

/*    
    // if set focuser preset 0
    String fp_str = mserver->arg("setp0");
    if (fp_str != "") {
      mngsrvr_println("presets:setp0");
      String fp = mserver->arg("p0");
      if (fp != "") {
        mngsrvr_println("presets:setp0:arg:");
        mngsrvr_println(fp);
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        mngsrvr_println("presets:setp0:val:");
        mngsrvr_println(tp);
        ControllerData->set_focuserpreset(0, tp);
      }
      goto Get_Handler;
    }

    // if set focuser preset 1
    fp_str = mserver->arg("setp1");
    if (fp_str != "") {
      String fp = mserver->arg("p1");
      if (fp != "") {
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(1, tp);
      }
      goto Get_Handler;
    }

    // if set focuser preset 2
    fp_str = mserver->arg("setp2");
    if (fp_str != "") {
      String fp = mserver->arg("p2");
      if (fp != "") {
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(2, tp);
      }
      goto Get_Handler;
    }

    // if set focuser preset 3
    fp_str = mserver->arg("setp3");
    if (fp_str != "") {
      String fp = mserver->arg("p3");
      if (fp != "") {
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(3, tp);
      }
      goto Get_Handler;
    }

    // if set focuser preset 4
    fp_str = mserver->arg("setp4");
    if (fp_str != "") {
      String fp = mserver->arg("p4");
      if (fp != "") {
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(4, tp);
      }
      goto Get_Handler;
    }

    // if set focuser preset 5
    fp_str = mserver->arg("setp5");
    if (fp_str != "") {
      String fp = mserver->arg("p5");
      if (fp != "") {
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(5, tp);
      }
      goto Get_Handler;
    }

    // if set focuser preset 6
    fp_str = mserver->arg("setp6");
    if (fp_str != "") {
      String fp = mserver->arg("p6");
      if (fp != "") {
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(6, tp);
      }
      goto Get_Handler;
    }

    // if set focuser preset 7
    fp_str = mserver->arg("setp7");
    if (fp_str != "") {
      String fp = mserver->arg("p7");
      if (fp != "") {
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(7, tp);
      }
      goto Get_Handler;
    }

    // if set focuser preset 8
    fp_str = mserver->arg("setp8");
    if (fp_str != "") {
      String fp = mserver->arg("p8");
      if (fp != "") {
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(8, tp);
      }
      goto Get_Handler;
    }

    // if set focuser preset 9
    fp_str = mserver->arg("setp9");
    if (fp_str != "") {
      String fp = mserver->arg("p9");
      if (fp != "") {
        long tp = (long)fp.toInt();
        RangeCheck(&tp, 0L, ControllerData->get_maxstep());
        ControllerData->set_focuserpreset(9, tp);
      }
      goto Get_Handler;
    }
    */
  }  // end of presets post

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/mpresets.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    AdminPg.replace("%CPO%", String(driverboard->getposition()));
    AdminPg.replace("%TPO%", String(ftargetPosition));
    bool imstate;
    portENTER_CRITICAL(&isMovingMux);
    imstate = isMoving;
    portEXIT_CRITICAL(&isMovingMux);
    if (imstate) {
      AdminPg.replace("%MOV%", T_TRUE);
    }
    else {
      AdminPg.replace("%MOV%", T_FALSE);
    }

    AdminPg.replace("%p0num%", String(ControllerData->get_focuserpreset(0)));
    AdminPg.replace("%p1num%", String(ControllerData->get_focuserpreset(1)));
    AdminPg.replace("%p2num%", String(ControllerData->get_focuserpreset(2)));
    AdminPg.replace("%p3num%", String(ControllerData->get_focuserpreset(3)));
    AdminPg.replace("%p4num%", String(ControllerData->get_focuserpreset(4)));
    AdminPg.replace("%p5num%", String(ControllerData->get_focuserpreset(5)));
    AdminPg.replace("%p6num%", String(ControllerData->get_focuserpreset(6)));
    AdminPg.replace("%p7num%", String(ControllerData->get_focuserpreset(7)));
    AdminPg.replace("%p8num%", String(ControllerData->get_focuserpreset(8)));
    AdminPg.replace("%p9num%", String(ControllerData->get_focuserpreset(9)));

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_PRESETS);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}


// ------------------------------------------------------
// SYSTEM
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_system(void) {
  bool imstate;
  String AdminPg;
  String msg;

  mngsrvr_println(__func__);
  AdminPg.reserve(SYSTEMPGSIZE);

  if (!check_access()) {
    return;
  }

  if (system_type == PosT) {
    String rtype;

    mngsrvr_println("POST");

    rtype = mserver->arg("alpr");
    if (rtype != "") {
      TimeStampAlpSrvr = 0;
      goto Get_Handler;
    }

    rtype = mserver->arg("rsetdegr");
    if (rtype != "") {
      TimeStampDbgSrvr = 0;
      goto Get_Handler;
    }

    rtype = mserver->arg("rsetmngr");
    if (rtype != "") {
      TimeStampMngSrvr = 0;
      goto Get_Handler;
    }

    rtype = mserver->arg("rsettcpr");
    if (rtype != "") {
      TimeStampTCPSrvr = 0;
      goto Get_Handler;
    }

    rtype = mserver->arg("rsetwebr");
    if (rtype != "") {
      TimeStampWebSrvr = 0;
      goto Get_Handler;
    }
  }

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/system.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    AdminPg.replace("%prjname%", Project_Name);
    AdminPg.replace("%prjver%", Project_Version);
    AdminPg.replace("%prjauth%", Project_Author);

    if (myfp2esp32mode == ACCESSPOINT) {
      AdminPg.replace("%cmde%", String(T_ACCESSPOINT));
    } else if (myfp2esp32mode == STATION) {
      AdminPg.replace("%cmde%", String(T_STATION));
    } else {
      AdminPg.replace("%cmde%", String(T_ERROR));
    }

    // Board Name
    AdminPg.replace("%brdn%", ControllerData->get_brdname());
    // Board Number
    AdminPg.replace("%mybrd%", String(ControllerData->get_brdnum()));
    // BoardDrvChip
    AdminPg.replace("%brddc%", String(ControllerData->get_brddrv()));

    // I2C pins scope is local to this method
    int sdaval;
    int sclval;
    ControllerData->get_i2cpins(&sdaval, &sclval);
    AdminPg.replace("%mysda%", String(sdaval));
    AdminPg.replace("%myscl%", String(sclval));

    // Steps Per Revolution
    AdminPg.replace("%myspr%", String(ControllerData->get_brdstepsperrev()));
    // Fixed Step Mode
    AdminPg.replace("%fsm%", String(ControllerData->get_brdfixedstepmode()));
    // Max Step Mode
    AdminPg.replace("%maxsm%", String(ControllerData->get_brdmaxstepmode()));
    // USE DEVICENAME AS HOSTNAME?
#if defined(USE_DEVICENAME_AS_HOSTNAME)
    AdminPg.replace("%udnh%", T_ENABLED);
#else
    AdminPg.replace("%udnh%", T_DISABLED);
#endif
    // Host Name
    AdminPg.replace("%hna%", String(Controller_HostName));
    // Device Name
    AdminPg.replace("%dna%", ControllerData->get_devicename());
    // MDNS Enabled?

#if defined(ENABLE_MDNS)
    AdminPg.replace("%mdne%", T_ENABLED);
#else
    AdminPg.replace("%mdne%", T_DISABLED);
#endif
    // MDNSName
    AdminPg.replace("%mdna%", ControllerData->get_mdnsname());

    // CHIP + FILESYSTEM
    // Chip Model Expressif ESP.getChipModel()
    AdminPg.replace("%ccm%", Controller_ChipModel);
    // Chip cores
    AdminPg.replace("%cco%", String(ESP.getChipCores()));
    // Chip Frequency
    AdminPg.replace("%cpuf%", String(ESP.getCpuFreqMHz()));
    // Chip Revision
    AdminPg.replace("%ccr%", String(ESP.getChipRevision()));
    // Heap Free
    AdminPg.replace("%hpf%", String(ESP.getFreeHeap()));
    // Heap Size
    AdminPg.replace("%hpz%", String(ESP.getHeapSize()));
    // Flash Size
    AdminPg.replace("%fsz%", String(ESP.getFlashChipSize()));
    // Sketch Free Space
    AdminPg.replace("%skfs%", String(ESP.getFreeSketchSpace()));
    // Sketch Size
    AdminPg.replace("%sksz%", String(ESP.getSketchSize()));

    // LittleFS Total Size
    long flashsize = LittleFS.totalBytes();
    AdminPg.replace("%lfst%", String(flashsize));
    // LittleFS Used Bytes
    long flashused = LittleFS.usedBytes();
    AdminPg.replace("%lfsu%", String(flashused));
    // LittleFS Free Bytes
    long flashfree = flashsize - flashused;
    AdminPg.replace("%lff%", String(flashfree));

    // reboot start
    if (reboot_start) {
      AdminPg.replace("%rbs%", T_TRUE);
    } else {
      AdminPg.replace("%rbs%", T_FALSE);
    }

    // FOCUSER
    // Position
    AdminPg.replace("%pos%", String(driverboard->getposition()));
    // Target
    AdminPg.replace("%tpos%", String(ftargetPosition));
    // Direction
    AdminPg.replace("%fdir%", String(ControllerData->get_focuserdirection()));
    // MaxStep
    AdminPg.replace("%mstp%", String(ControllerData->get_maxstep()));
    // IsMoving
    portENTER_CRITICAL(&isMovingMux);
    imstate = isMoving;
    portEXIT_CRITICAL(&isMovingMux);
    if (imstate) {
      AdminPg.replace("%ism%", T_TRUE);
    } else {
      AdminPg.replace("%ism%", T_FALSE);
    }
    // Coil Power
    if (ControllerData->get_coilpower_enable()) {
      AdminPg.replace("%cp%", T_ON);
    } else {
      AdminPg.replace("%cp%", T_OFF);
    }
    // delayaftermove enable
    if (ControllerData->get_delayaftermove_enable()) {
      AdminPg.replace("%dame%", T_ENABLED);
    } else {
      AdminPg.replace("%dame%", T_DISABLED);
    }
    // delayaftermove time
    AdminPg.replace("%dant%", String(ControllerData->get_delayaftermove_time()));

    // halt_alert
    bool ha;
    portENTER_CRITICAL(&halt_alertMux);
    ha = halt_alert;
    portEXIT_CRITICAL(&halt_alertMux);
    if (ha) {
      AdminPg.replace("%hlta%", T_TRUE);
    } else {
      AdminPg.replace("%hlta%", T_FALSE);
    }
    // hpsw enabled
    if (ControllerData->get_hpswitch_enable()) {
      AdminPg.replace("%hpse%", T_ENABLED);
    } else {
      AdminPg.replace("%hpse%", T_DISABLED);
    }
    // hpsw_status
    if (driverboard->hpsw_alert() == 0) {
      AdminPg.replace("%hps%", Openmsg);
    } else {
      AdminPg.replace("%hps%", Closedmsg);
    }
    // hpsw pin
    AdminPg.replace("%hpsp%", String(ControllerData->get_brdhpswpin()));

    // MotorSpeed
    String tmp = String(motor_speed[ControllerData->get_motorspeed()][0]);
    AdminPg.replace("%ms%", tmp);
    // MotorSpeed delay
    AdminPg.replace("%msd%", String(ControllerData->get_brdmsdelay()));
    // Park Enable
    if (ControllerData->get_park_enable()) {
      AdminPg.replace("%pke%", T_ENABLED);
    } else {
      AdminPg.replace("%pke%", T_DISABLED);
    }
    // Park Delay Time
    AdminPg.replace("%pkd%", String(ControllerData->get_parktime()));
    // Parked Flag State
    int t_mux;
    portENTER_CRITICAL(&parkMux);
    t_mux = park_flag;
    portEXIT_CRITICAL(&parkMux);
    AdminPg.replace("%pkfs%", String(t_mux));
    // Parked State
    if (_parkstate) {
      AdminPg.replace("%pks%", T_PARKED);
    } else {
      AdminPg.replace("%pks%", T_NOTPARKED);
    }
    // Reverse
    if (ControllerData->get_reverse_enable()) {
      AdminPg.replace("%rev%", T_ENABLED);
    } else {
      AdminPg.replace("%rev%", T_DISABLED);
    }
    // StepMode
    AdminPg.replace("%stpm%", String(ControllerData->get_brdstepmode()));
    // Stepsize Enable
    if (ControllerData->get_stepsize_enable()) {
      AdminPg.replace("%sse%", T_ENABLED);
    } else {
      AdminPg.replace("%sse%", T_DISABLED);
    }
    // StepSize
    AdminPg.replace("%ssv%", String(ControllerData->get_stepsize()));
    // TMC Interpolation
    if (ControllerData->get_tmcinterpolation_state()) {
      AdminPg.replace("%tmci%", T_ON);
    } else {
      AdminPg.replace("%tmci%", T_OFF);
    }
    // TMC2225 current
    AdminPg.replace("%tmc5c%", String(ControllerData->get_tmc2225current()));
    // TMC2209 current
    AdminPg.replace("%tmc9c%", String(ControllerData->get_tmc2209current()));
    // TMC2209 Stallguard values
    AdminPg.replace("%tmcsgv%", String(ControllerData->get_stallguard_value()));

    // SNAPSHOTS
    AdminPg.replace("%alpss%", String(TimeStampAlpSrvr));
    AdminPg.replace("%debss%", String(TimeStampDbgSrvr));
    AdminPg.replace("%manss%", String(TimeStampMngSrvr));
    AdminPg.replace("%tcpss%", String(TimeStampTCPSrvr));
    AdminPg.replace("%webss%", String(TimeStampWebSrvr));

    // STATUS FLAGS
    if (alpacasrvr_status) {
      AdminPg.replace("%ass%", T_RUNNING);
    } else {
      AdminPg.replace("%ass%", T_STOPPED);
    }
    if (debugsrvr_status) {
      AdminPg.replace("%dss%", T_RUNNING);
    } else {
      AdminPg.replace("%dss%", T_STOPPED);
    }
#if defined(DISPLAYTYPE)
    if (_display_screen_status) {
      AdminPg.replace("%diss%", T_ON);
    } else {
      AdminPg.replace("%diss%", T_OFF);
    }
    if (display_status) {
      AdminPg.replace("%dis%", T_RUNNING);
    } else {
      AdminPg.replace("%dis%", T_STOPPED);
    }
#else
    AdminPg.replace("%diss%", T_ON);
    AdminPg.replace("%dis%", T_RUNNING);
#endif  // #if defined(DISPLAYTYPE)

    if (duckdns_status) {
      AdminPg.replace("%dds%", T_RUNNING);
    } else {
      AdminPg.replace("%dds%", T_STOPPED);
    }
    if (driverboard->hpsw_alert()) {
      AdminPg.replace("%hps%", T_TRUE);
    } else {
      AdminPg.replace("%hps%", T_FALSE);
    }
    if (irremote_status) {
      AdminPg.replace("%irs%", T_RUNNING);
    } else {
      AdminPg.replace("%irs%", T_STOPPED);
    }
    if (mngsrvr_status) {
      AdminPg.replace("%mgs%", T_RUNNING);
    } else {
      AdminPg.replace("%mgs%", T_STOPPED);
    }
    if (tcpipsrvr_status) {
      AdminPg.replace("%tcss%", T_RUNNING);
    } else {
      AdminPg.replace("%tcss%", T_STOPPED);
    }
    if (tempcomp_state) {
      AdminPg.replace("%tcs%", T_TRUE);
    } else {
      AdminPg.replace("%tcs%", T_FALSE);
    }
    if (tempcomp_available) {
      AdminPg.replace("%tca%", T_TRUE);
    } else {
      AdminPg.replace("%tca%", T_FALSE);
    }
    if (tempprobe_status) {
      AdminPg.replace("%tps%", T_RUNNING);
    } else {
      AdminPg.replace("%tps%", T_STOPPED);
    }
    if (websrvr_status) {
      AdminPg.replace("%wss%", T_RUNNING);
    } else {
      AdminPg.replace("%wss%", T_STOPPED);
    }

#if defined(WIFICONFIGTYPE)
#if (WIFICONFIGTYPE == MULTIAP)
    if (MultiAP_state) {
      AdminPg.replace("%mas%", T_RUNNING);
    } else {
      AdminPg.replace("%mas%", T_STOPPED);
    }
#else
    AdminPg.replace("%mas%", T_NOTDEFINED);
#endif  // #if (WIFICONFIGTYPE == MULTIAP)
#if (WIFICONFIGTYPE == READWIFICONFIG)
    AdminPg.replace("%wic%", T_ENABLED);
#else
    // WIFICONFIGTYPE is not defined
    AdminPg.replace("%wic%", T_NOTDEFINED);
#endif  // #if (WIFICONFIGTYPE == READWIFICONFIG)
#else
    // WIFICONFIGTYPE NOT DEFINED
    AdminPg.replace("%mas%", T_NOTDEFINED);
    AdminPg.replace("%wic%", T_NOTDEFINED);
#endif  // #if defined(WIFICONFIGTYPE)

    // ALL PORTS
    AdminPg.replace("%ASP%", String(ControllerData->get_alpacasrvr_port()));
    AdminPg.replace("%ADP%", String(ALPACADISCOVERYPORT));
    AdminPg.replace("%DSP%", String(ControllerData->get_debugsrvr_port()));
    AdminPg.replace("%MSP%", String(ControllerData->get_mngsrvr_port()));
    AdminPg.replace("%TCP%", String(ControllerData->get_tcpipsrvr_port()));
    if (tcpipsrvr) {
      if (tcpipsrvr_status) {
        AdminPg.replace("%TCc%", String(tcpipsrvr->get_clients()));
      } else {
        AdminPg.replace("%TCc%", "0");
      }
    } else {
      AdminPg.replace("%TCc%", "0");
    }
    AdminPg.replace("%WSP%", String(ControllerData->get_websrvr_port()));

    // BACKLASH
    // In Enable
    if (ControllerData->get_backlash_in_enable()) {
      AdminPg.replace("%bkie%", T_ENABLED);
    } else {
      AdminPg.replace("%bkie%", T_DISABLED);
    }
    // Out Enable
    if (ControllerData->get_backlash_out_enable()) {
      AdminPg.replace("%bkoe%", T_ENABLED);
    } else {
      AdminPg.replace("%bkoe%", T_DISABLED);
    }
    // In Steps
    AdminPg.replace("%bkis%", String(ControllerData->get_backlashsteps_in()));
    // Out Steps
    AdminPg.replace("%bkos%", String(ControllerData->get_backlashsteps_out()));

    // DISPLAY
    // defined
#if defined(DISPLAYTYPE)
    AdminPg.replace("%dif%", T_YES);
#else
    AdminPg.replace("%dif%", T_NO);
#endif  // #if defined(DISPLAYTYPE)
    // Enable
    if (ControllerData->get_display_enable()) {
      AdminPg.replace("%dise%", T_ENABLED);
    } else {
      AdminPg.replace("%dise%", T_DISABLED);
    }
    // Type
#if defined(DISPLAYTYPE)
    switch (_display_type) {
      case TEXT_OLED12864:
        AdminPg.replace("%dist%", TextDisplaymsg);
        break;
      case LILYGO_OLED6432:
        AdminPg.replace("%dist%", LilyGoDisplaymsg);
        break;
      case GRAPHIC_OLED12864:
        AdminPg.replace("%dist%", GraphicDisplaymsg);
        break;
      default:
        AdminPg.replace("%dist%", T_DASHES);
        break;
    }
#else
    AdminPg.replace("%dist%", T_NOTDEFINED);
#endif  // #if defined(DISPLAYTYPE)
    if (_display_screen_status) {
      AdminPg.replace("%diss%", T_RUNNING);
    } else {
      AdminPg.replace("%diss%", T_STOPPED);
    }
    // screen status
    if (display_status) {
      AdminPg.replace("%dis%", T_RUNNING);
    } else {
      AdminPg.replace("%dis%", T_STOPPED);
    }
    // Brightness
    AdminPg.replace("%dbr%", String(ControllerData->get_display_brightness()));
    // Page Options
    AdminPg.replace("%dpo%", String(ControllerData->get_display_pageoption()));
    // Page Time
    AdminPg.replace("%dpt%", String(ControllerData->get_display_pagetime()));
    // Update Pos when moving
    AdminPg.replace("%dum%", String(ControllerData->get_display_updateonmove()));

    // DUCKDNS
    // defined
#if defined(ENABLE_DUCKDNS)
    AdminPg.replace("%ddf%", T_YES);
#else
    AdminPg.replace("%ddf%", T_NO);
#endif  // #if defined(ENABLE_DUCKDNS)
    // Enable
    if (ControllerData->get_duckdns_enable()) {
      AdminPg.replace("%dde%", T_ENABLED);
    } else {
      AdminPg.replace("%dde%", T_DISABLED);
    }
    // Status
    if (duckdns_status) {
      AdminPg.replace("%dis%", T_RUNNING);
    } else {
      AdminPg.replace("%dis%", T_STOPPED);
    }
    // Domain
    AdminPg.replace("%ddd%", String(ControllerData->get_duckdns_domain()));
    // Token
    AdminPg.replace("%ddt%", String(ControllerData->get_duckdns_token()));
    // Refresh rate
    AdminPg.replace("%ddu%", String(ControllerData->get_duckdns_refreshtime()));
    // IP via helper .ino
    if (duckdns_status == STATUS_RUNNING) {
      AdminPg.replace("%ddnsi%", duckdns_getip());
    } else {
      AdminPg.replace("%ddnsi%", T_DASHES);
    }

    // INPUTS
    // IN-OUT LEDs
    // Enable
    if (ControllerData->get_inoutled_enable()) {
      AdminPg.replace("%iole%", T_ENABLED);
    } else {
      AdminPg.replace("%iole%", T_DISABLED);
    }
    // Mode Move or Pulse
    if (ControllerData->get_inoutled_mode() == LEDMOVE) {
      AdminPg.replace("%iolm%", T_MOVE);
    } else {
      AdminPg.replace("%iolm%", T_PULSE);
    }
    // LED Pins
    AdminPg.replace("%ioin%", String(ControllerData->get_brdinledpin()));
    AdminPg.replace("%ioout%", String(ControllerData->get_brdoutledpin()));

    // IR Remote
#if defined(ENABLE_IRREMOTE)
    AdminPg.replace("%irrd%", T_DEFINED);
#else
    AdminPg.replace("%irrd%", T_NOTDEFINED);
#endif  // #if defined(ENABLE_IRREMOTE)
    if (irremote_status) {
      AdminPg.replace("%irst%", T_RUNNING);
    } else {
      AdminPg.replace("%irst%", T_STOPPED);
    }
    // IRR pin
    AdminPg.replace("%irrp%", String(ControllerData->get_brdirpin()));

    // Joy1 enable
    if (ControllerData->get_joystick1_enable()) {
      AdminPg.replace("%joy1e%", T_ENABLED);
    } else {
      AdminPg.replace("%joy1e%", T_DISABLED);
    }
    // Joy2 enable
    if (ControllerData->get_joystick2_enable()) {
      AdminPg.replace("%joy2e%", T_ENABLED);
    } else {
      AdminPg.replace("%joy2e%", T_DISABLED);
    }

    // PUSHBUTTONS
    // Enable
    if (ControllerData->get_pushbutton_enable()) {
      AdminPg.replace("%pbe%", T_ENABLED);
    } else {
      AdminPg.replace("%pbe%", T_DISABLED);
    }
    // Steps
    AdminPg.replace("%pbs%", String(ControllerData->get_pushbutton_steps()));
    // PB Pins
    AdminPg.replace("%pbin%", String(ControllerData->get_brdpb1pin()));
    AdminPg.replace("%pbout%", String(ControllerData->get_brdpb2pin()));

    // TEMPERATURE
    // Enable
    if (ControllerData->get_tempprobe_enable()) {
      AdminPg.replace("%tpen%", T_ENABLED);
    } else {
      AdminPg.replace("%tpen%", T_DISABLED);
    }
    // temp pin
    AdminPg.replace("%tpin%", String(ControllerData->get_brdtemppin()));
    // temp probe found
    if (tempprobe->get_found()) {
      AdminPg.replace("%tpf%", T_FOUND);
    } else {
      AdminPg.replace("%tpf%", T_NOTFOUND);
    }
    // temp probe status
    if (tempprobe_status) {
      AdminPg.replace("%tps%", T_RUNNING);
    } else {
      AdminPg.replace("%tps%", T_STOPPED);
    }
    // temp comp state
    if (tempcomp_state) {
      AdminPg.replace("%tcs%", TLC_ON);
    } else {
      AdminPg.replace("%tcs%", TLC_OFF);
    }
    // temp comp available
    if (tempcomp_available) {
      AdminPg.replace("%tca%", T_TRUE);
    } else {
      AdminPg.replace("%tca%", T_FALSE);
    }
    // Mode C or F
    if (ControllerData->get_tempmode() == CELSIUS) {
      AdminPg.replace("%tms%", T_CELSIUS);
    } else {
      AdminPg.replace("%tms%", T_FAHRENHEIT);
    }
    // Coefficient
    AdminPg.replace("%tcoe%", String(ControllerData->get_tempcoefficient()));
    // Resolution
    switch (ControllerData->get_tempresolution()) {
      case 9:
        AdminPg.replace("%tmpr%", "0.5°");
        break;
      case 10:
        AdminPg.replace("%tmpr%", "0.25°");
        break;
      case 11:
        AdminPg.replace("%tmpr%", "0.125°");
        break;
      case 12:
        AdminPg.replace("%tmpr%", "0.0625°");
        break;
      default:
        AdminPg.replace("%tmpr%", "0.25°");
        break;
    }
    // Temp Comp Direction
    if (ControllerData->get_tcdirection()) {
      AdminPg.replace("%tcdi%", T_IN);
    } else {
      AdminPg.replace("%tcdi%", T_OUT);
    }
    // Temp Comp On Load
    if (ControllerData->get_tempcomp_onload()) {
      AdminPg.replace("%tcol%", T_TRUE);
    } else {
      AdminPg.replace("%tcol%", T_FALSE);
    }
    // Temperature
    AdminPg.replace("%tmpv%", String(temp, 2));

    if (ControllerData->get_tempmode() == CELSIUS) {
      AdminPg.replace("%tmpm%", "c");
    } else {
      AdminPg.replace("%tmpm%", "f");
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_SYSTEM);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// SAVE CONFIG TO FILESYSTEM
// ------------------------------------------------------
void MANAGEMENT_SERVER::saveconfig(void) {
  mngsrvr_println(__func__);

  if (!check_access()) {
    return;
  }

  // save the focuser settings immediately
  if (ControllerData->SaveNow(driverboard->getposition(), driverboard->getdirection()) == true) {
    String AdminPg;
    AdminPg.reserve(SAVEPGSIZE);

    mngsrvr_println(Openmsg);
    File file = LittleFS.open("/configsaved.html", "r");
    if (!file) {
      mngsrvr_println(Errormsg);
      Send_NoPage();
      return;
    } else {
      mngsrvr_println(Readmsg);
      AdminPg = file.readString();
      file.close();

      AdminPg.replace(T_TXC, TextColor);
      AdminPg.replace(T_BKC, BackColor);
      AdminPg.replace(T_HEC, HeaderColor);
      AdminPg.replace(T_HDR, DeviceName);
      AdminPg.replace(T_TIC, TitleColor);
      AdminPg.replace(T_STC, SubTitleColor);

      AdminPg += _navbar;

      // footer
      AdminPg.replace(T_FTR, FooterColor);
      AdminPg.replace(T_NAM, ControllerData->get_brdname());
      AdminPg.replace(T_VER, Project_Version);
      AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
      get_systemuptime();
      AdminPg.replace(T_SUT, systemuptime);
      AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
    }
    mngsrvr_print(T_CONFIGSAVED);
    mngsrvr_println(AdminPg.length());
    mserver->send(REQUESTOK, TEXTHTML, AdminPg);
    return;
  } else {
    String AdminPg;
    AdminPg.reserve(ERRORCONFIGSAVEPGSIZE);

    mngsrvr_println(Openmsg);
    File file = LittleFS.open("/confignotsaved.html", "r");
    if (!file) {
      mngsrvr_println(Errormsg);
      Send_NoPage();
      return;
    } else {
      mngsrvr_println(Readmsg);
      AdminPg = file.readString();
      file.close();

      AdminPg.replace(T_TXC, TextColor);
      AdminPg.replace(T_BKC, BackColor);
      AdminPg.replace(T_HEC, HeaderColor);
      AdminPg.replace(T_HDR, DeviceName);
      AdminPg.replace(T_TIC, TitleColor);
      AdminPg.replace(T_STC, SubTitleColor);

      AdminPg += _navbar;

      // footer
      AdminPg.replace(T_FTR, FooterColor);
      AdminPg.replace(T_NAM, ControllerData->get_brdname());
      AdminPg.replace(T_VER, Project_Version);
      AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
      get_systemuptime();
      AdminPg.replace(T_SUT, systemuptime);
      AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
    }
    mngsrvr_print(T_CONFIGNOTSAVED);
    mngsrvr_println(AdminPg.length());
    mserver->send(REQUESTOK, TEXTHTML, AdminPg);
  }
}


// ------------------------------------------------------
// LIST ALL GET AND SET COMMANDS
// ------------------------------------------------------
void MANAGEMENT_SERVER::handle_cmds(void) {
  String AdminPg;

  mngsrvr_println(__func__);
  AdminPg.reserve(CMDSPGSIZE);

  if (!check_access()) {
    return;
  }

  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/cmds.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    // get board config
    File bfile = LittleFS.open("/cntlr_board.json", "r");
    if (!bfile) {
      mngsrvr_println(T_FILENOTFOUND);
      AdminPg.replace("%brdc%", T_FILENOTFOUND);
    }  // if (!bfile)
    else {
      String fdata;
      fdata.reserve(BOARDDATASIZE);
      fdata = bfile.readString();
      bfile.close();
      if (fdata == "") {
        mngsrvr_println(T_FILENULL);
        AdminPg.replace("%brdc%", T_FILENULL);
      } else {
        AdminPg.replace("%brdc%", fdata);
      }
    }

    // get focuser config
    bfile = LittleFS.open("/cntlr_focuser.json", "r");
    if (!bfile) {
      mngsrvr_println(T_FILENOTFOUND);
      AdminPg.replace("%brdf%", T_FILENOTFOUND);
    }  // if (!bfile)
    else {
      String fdata;
      fdata.reserve(FOCUSERDATASIZE);
      fdata = bfile.readString();
      bfile.close();
      if (fdata == "") {
        mngsrvr_println(T_FILENULL);
        AdminPg.replace("%brdf%", T_FILENULL);
      } else {
        AdminPg.replace("%brdf%", fdata);
      }
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_CMDS);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// RENAME FILE
// ------------------------------------------------------
void MANAGEMENT_SERVER::renamefile(void) {
  String AdminPg;
  String ActionResult;

  mngsrvr_println(__func__);
  AdminPg.reserve(RENAMEFILEPGSIZE);  // 2582

  if (!check_access()) {
    return;
  }

  if (rename_type == PosT) {
    mngsrvr_println(T_POST);
    String Oldname;
    Oldname.reserve(64);
    String Newname;
    Newname.reserve(64);

    ActionResult = Oldname + " renamed to " + Newname;
    String msg = mserver->arg("orgname");
    if (msg != "") {
      Oldname = msg;
      mngsrvr_print("File: ");
      mngsrvr_println(Oldname);
      // get new name
      String Newname = mserver->arg("newname");
      if (Newname != "") {
        // this is a straight rename.
        // does not check if a file of
        // that name already exists
        if (LittleFS.rename(Oldname, Newname)) {
          mngsrvr_println("File renamed");
          ActionResult = Oldname + " renamed to " + Newname;
          goto Get_Handler;
        } else {
          ActionResult = "Error renaming " + Oldname;
          mngsrvr_println("E File rename");
        }
      } else {
        ActionResult = "E newfilename is Null";
        mngsrvr_println("E newfilename is Null");
      }
    } else {
      ActionResult = "E orgfilename is Null";
      mngsrvr_println("E orgfilename is Null");
    }
    goto Get_Handler;
  }

Get_Handler:
  mngsrvr_println(Openmsg);

  File file = LittleFS.open("/rename.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    //mngsrvr_print("Contents: ");
    //mngsrvr_println(AdminPg);

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    if (rename_type == PosT) {
      // replace %STA% with action response
      AdminPg.replace("%STA%", ActionResult);
    } else {
      AdminPg.replace("%STA%", " ");
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_RENAME);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}


// ------------------------------------------------------
// COPY FILE TO A BACKUP FILE
// ------------------------------------------------------
bool MANAGEMENT_SERVER::copytobak(String fil) {
  mngsrvr_println(__func__);

  // first read origin file and copy content
  File bfile = LittleFS.open(fil, "r");
  if (!bfile) {
    mngsrvr_println(T_FILENOTFOUND);
    return false;
  }  // if (!bfile)
  else {
    String fdata;
    fdata.reserve(9280);  // currently the largest file
    fdata = bfile.readString();
    bfile.close();

    mngsrvr_print("Contents: ");
    mngsrvr_println(fdata);

    String bakupfile = fil + ".bak";
    mngsrvr_print("Bak filename: ");
    mngsrvr_println(bakupfile);
    // write bak file
    File bakw = LittleFS.open(bakupfile, "w");
    if (bakw) {
      bakw.print(fdata);
      bakw.close();
      mngsrvr_println("Bak file saved");
      return true;
    } else {
      mngsrvr_println("E saving BAK ");
      return false;
    }
  }
}

// ------------------------------------------------------
// DELETE FILE
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_deletefile() {
  String AdminPg;
  String ActionResult;

  mngsrvr_println(__func__);
  AdminPg.reserve(DELETEPGSIZE);

  if (!check_access()) {
    return;
  }

  // check for POST
  if (delete_type == PosT) {
    mngsrvr_println(T_POST);

    // check server arguments, df has filename
    String df = mserver->arg("fname");
    if (df != "") {
      if (df[0] != '/') {
        df = '/' + df;
      }

      String backup = mserver->arg("back");
      bool bak = false;
      //mngsrvr_print("Checkbox = ");
      if (backup == "") {
        //mngsrvr_println(T_FALSE);
      } else {
        bak = true;
        //mngsrvr_println(T_TRUE);
      }
      if (bak) {
        bool state = copytobak(df);
        if (!state) {
          mngsrvr_print("E: file ");
          mngsrvr_print(df);
          mngsrvr_println(" could not be copied to BAK file");
          goto Get_Handler;
        } else {
          mngsrvr_println("Created BAK file");
        }
      }

      ActionResult = df + " ";
      if (LittleFS.exists(df)) {
        if (LittleFS.remove(df)) {
          ActionResult += "deleted.";
        } else {
          ActionResult += "E cannot delete file";
        }
      } else {
        // file does not exist
        ActionResult += T_NOTFOUND;
      }
    }
  }  // end of post

Get_Handler:
  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/delete.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    AdminPg.replace(T_TXC, TextColor);
    AdminPg.replace(T_BKC, BackColor);
    AdminPg.replace(T_HEC, HeaderColor);
    AdminPg.replace(T_HDR, DeviceName);
    AdminPg.replace(T_TIC, TitleColor);
    AdminPg.replace(T_STC, SubTitleColor);

    if (delete_type == PosT) {
      // replace %STA% with action response
      AdminPg.replace("%STA%", ActionResult);
    } else {
      AdminPg.replace("%STA%", " ");
    }

    AdminPg += _navbar;

    // footer
    AdminPg.replace(T_FTR, FooterColor);
    AdminPg.replace(T_NAM, ControllerData->get_brdname());
    AdminPg.replace(T_VER, Project_Version);
    AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    get_systemuptime();
    AdminPg.replace(T_SUT, systemuptime);
    AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
  }
  mngsrvr_print(T_DELETE);
  mngsrvr_println(AdminPg.length());
  mserver->send(REQUESTOK, TEXTHTML, AdminPg);
}

// ------------------------------------------------------
// NEW UPLOAD FILE DRAG DROP + Progress Bar
// Dependancies: script.js style.css
// ------------------------------------------------------
void MANAGEMENT_SERVER::upload(void) {
  String AdminPg;

  mngsrvr_println(__func__);
  AdminPg.reserve(UPLOADPGSIZE);

  mngsrvr_println(Openmsg);
  File file = LittleFS.open("/upload.html", "r");
  if (!file) {
    mngsrvr_println(Errormsg);
    Send_NoPage();
    return;
  } else {
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();

    // NOT COMPLETED
    //AdminPg.replace(T_TXC, TextColor);
    //AdminPg.replace(T_BKC, BackColor);
    //AdminPg.replace(T_HEC, HeaderColor);
    //AdminPg.replace(T_HDR, DeviceName);
    //AdminPg.replace(T_TIC, TitleColor);
    //AdminPg.replace(T_STC, SubTitleColor);

    //AdminPg += _navbar;

    // footer
    //AdminPg.replace(T_FTR, FooterColor);
    //AdminPg.replace(T_NAM, ControllerData->get_brdname());
    //AdminPg.replace(T_VER, Project_Version);
    //AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
    //get_systemuptime();
    //AdminPg.replace(T_SUT, systemuptime);
    //AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
    mngsrvr_print(T_UPLOAD);
    mngsrvr_println(AdminPg.length());
    // send header
    mserver->sendHeader("Content-Type", "text/html; charset=utf-8");
    mserver->sendHeader("Cache-Control", "no-cache");
    mserver->sendHeader("X-Content-Type-Options", "nosniff");
    mserver->send(REQUESTOK, TEXTHTML, AdminPg);
  }
}

// ----------------------------------------------------------------------
// void post_uploadstart(void);
// handles request to upload file
// ----------------------------------------------------------------------
void MANAGEMENT_SERVER::post_uploadstart(void) {
  if (_loaded == false) {
    return;
  }

  if (_file_uploaded) {
    _file_uploaded = false;
    mngsrvr_println("send redirect");
    send_redirect("/success");
    return;
  }

  // inform client to send data now
  mngsrvr_println("MS::post_uploadstart()");
  mserver->send(200);
}


// ----------------------------------------------------------------------
// void post_uploadfile(void);
// writes the upload file
// ----------------------------------------------------------------------
void MANAGEMENT_SERVER::post_uploadfile(void) {
  mngsrvr_println(__func__);

  if (!check_access()) {
    return;
  }

  HTTPUpload &upload = mserver->upload();
  if (upload.status == UPLOAD_FILE_START) {
    _file_uploaded = false;
    _uploadfilename = upload.filename;
    if (!_uploadfilename.startsWith("/")) {
      _uploadfilename = "/" + _uploadfilename;
    }
    mngsrvr_print("MS-FileUpload ");
    mngsrvr_println(_uploadfilename);
    _fsUploadFile = LittleFS.open(_uploadfilename, "w");
    _uploadfilename = String();
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    mngsrvr_println("post_uploadfile: Writing file...");
    if (_fsUploadFile) {
      _fsUploadFile.write(upload.buf, upload.currentSize);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    mngsrvr_println("post_uploadfile: UPLOAD_FILE_END");
    if (_fsUploadFile) {
      // If the file was successfully created
      _file_uploaded = true;
      mngsrvr_println("post_uploadfile: File was successfully created, close file");
      _fsUploadFile.close();
      mngsrvr_print("File: ");
      mngsrvr_print(_uploadfilename);
      mngsrvr_print(", size ");
      mngsrvr_println(upload.totalSize);
    } else {
      mngsrvr_println("Error: _fsUploadFile was false");
      mserver->send(INTERNAL_ERROR, String(TEXTPLAIN), "Err: create file");
      _file_uploaded = false;
    }
  }
}

// ------------------------------------------------------
// NOT FOUND HTML PAGE
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_notfound(void) {
  String AdminPg;
  String CType;

  mngsrvr_println(__func__);

  if (!check_access()) {
    return;
  }

  // can we get server args to determine the filename?
  String p = mserver->uri();
  mngsrvr_print("-uri !found ");
  mngsrvr_println(p);

  if (p == "/cntlr_focuser.json") {
    mngsrvr_println(Openmsg);
    File file = LittleFS.open("/cntlr_focuser.json", "r");
    if (!file) {
      mngsrvr_println(Errormsg);
      Send_NoPage();
      return;
    } else {
      mngsrvr_println(Readmsg);
      AdminPg = file.readString();
      file.close();
    }
    mngsrvr_print("/cntlr_focuser.json ");
    mngsrvr_println(AdminPg.length());
    send_json(AdminPg);
    return;
  } else if (p == "/cntlr_board.json") {
    mngsrvr_println(Openmsg);
    File file = LittleFS.open("/cntlr_board.json", "r");
    if (!file) {
      mngsrvr_println(Errormsg);
      Send_NoPage();
      return;
    } else {
      mngsrvr_println(Readmsg);
      AdminPg = file.readString();
      file.close();
    }
    mngsrvr_print("/cntlr_board.json ");
    mngsrvr_println(AdminPg.length());
    send_json(AdminPg);
    return;
  } else if (p == "/cntlr_var.json") {
    mngsrvr_println(Openmsg);
    File file = LittleFS.open("/cntlr_var.json", "r");
    if (!file) {
      mngsrvr_println(Errormsg);
      Send_NoPage();
      return;
    } else {
      mngsrvr_println(Readmsg);
      AdminPg = file.readString();
      file.close();
    }
    mngsrvr_print("/cntlr_var.json ");
    mngsrvr_println(AdminPg.length());
    send_json(AdminPg);
    return;
  } 
  else if (p == "/wificonfig.json") {
    mngsrvr_println(Openmsg);
    File file = LittleFS.open("/wificonfig.json", "r");
    if (!file) {
      mngsrvr_println(Errormsg);
      Send_NoPage();
      return;
    } else {
      mngsrvr_println(Readmsg);
      AdminPg = file.readString();
      file.close();
    }
    mngsrvr_print("/wificonfig.json ");
    mngsrvr_println(AdminPg.length());
    send_json(AdminPg);
    return;
  }    
  else if (p == "/wifimulticonfig.json") {
    mngsrvr_println(Openmsg);
    File file = LittleFS.open("/wifimulticonfig.json", "r");
    if (!file) {
      mngsrvr_println(Errormsg);
      Send_NoPage();
      return;
    } else {
      mngsrvr_println(Readmsg);
      AdminPg = file.readString();
      file.close();
    }
    mngsrvr_print("/wifimulticonfig.json ");
    mngsrvr_println(AdminPg.length());
    send_json(AdminPg);
    return;
  }

  // get the file type
  String contenttype = get_contenttype(p);
  if (LittleFS.exists(p)) {
    mngsrvr_print("-File ");
    mngsrvr_print(p);
    mngsrvr_println(" found");
    AdminPg.reserve(8000);  // in case the file exists

    mngsrvr_println(Openmsg);

    // get file extension
    int dotIndex = p.lastIndexOf('.');
    if (dotIndex == -1) {
      // this should never happen
      mngsrvr_println("E no extension");
      Send_NoPage();
      return;
    }

    String Extension = p.substring(dotIndex);
    Extension.toLowerCase();

    mngsrvr_print("File: ");
    mngsrvr_print(p);
    mngsrvr_print(", extension: ");
    mngsrvr_println(Extension);

    // set correct content type header based on filename extension
    if (Extension.equals(".png")) {
      CType = "\"image/png\"";
    } else if (Extension.equals(".ico")) {
      CType = "\"image/x-icon\"";
    } else if (Extension.equals(".js")) {
      CType = "\"text/javascript; charset=UTF-8\"";
    } else if (Extension.equals(".css")) {
      CType = "\"text/css; charset=UTF-8\"";
    } else if (Extension.equals(".htm")) {
      CType = "\"text/html; charset=UTF-8\"";
    } else if (Extension.equals(".html")) {
      CType = "\"text/html; charset=UTF-8\"";
    } else if (Extension.equals(".txt")) {
      CType = "\"text/plain; charset=UTF-8\"";
    } else if (Extension.equals(".jsn")) {
      CType = "\"application/json; charset=UTF-8\"";
    } else if (Extension.equals(".json")) {
      CType = "\"application/json; charset=UTF-8\"";
    } else {
      CType = "\"text/plain; charset=UTF-8\"";
    }

    mngsrvr_print(ContentType);
    mngsrvr_print(", ");
    mngsrvr_println(CType);
    File file = LittleFS.open(p, "r");
    mngsrvr_println(Readmsg);
    AdminPg = file.readString();
    file.close();
    mngsrvr_print("-sending file ");
    mngsrvr_println(p);
    mserver->sendHeader(ContentType, CType);
    if (Extension.equals(".png") || Extension.equals(".ico") || Extension.equals(".css")) {
      // dont sent cachecontrol header
    } else {
      mserver->sendHeader(CacheControl, CacheParam);
    }
    mserver->sendHeader("X-Content-Type-Options", "nosniff");
    mserver->send(REQUESTOK, contenttype, AdminPg);
    return;
  } else {
    mngsrvr_println(T_ADMINNOTFOUND);

    // file does not exist, so use notfound html file
    mngsrvr_println(Openmsg);
    File file = LittleFS.open("/adminnotfound.html", "r");
    if (!file) {
      mngsrvr_println(Errormsg);
      Send_NoPage();
      return;
    } else {
      AdminPg.reserve(2304);  // 2218
      mngsrvr_println(Readmsg);
      AdminPg = file.readString();
      file.close();

      AdminPg.replace(T_TXC, TextColor);
      AdminPg.replace(T_BKC, BackColor);
      AdminPg.replace(T_HEC, HeaderColor);
      AdminPg.replace(T_HDR, DeviceName);
      AdminPg.replace(T_TIC, TitleColor);
      AdminPg.replace(T_STC, SubTitleColor);

      AdminPg += _navbar;

      // footer
      AdminPg.replace(T_FTR, FooterColor);
      AdminPg.replace(T_NAM, ControllerData->get_brdname());
      AdminPg.replace(T_VER, Project_Version);
      AdminPg.replace(T_HEA, String(ESP.getFreeHeap()));
      get_systemuptime();
      AdminPg.replace(T_SUT, systemuptime);
      AdminPg.replace(T_WiFi, String(WiFi.RSSI()));
    }
    mngsrvr_print(T_ADMINNOTFOUND);
    mngsrvr_println(AdminPg.length());
    mserver->sendHeader(ContentType, "text/html; charset=utf-8");
    mserver->sendHeader(CacheControl, CacheParam);
    mserver->sendHeader("X-Content-Type-Options", "nosniff");
    mserver->send(REQUESTOK, TEXTHTML, AdminPg);
  }
}


// ------------------------------------------------------
// GET URI request
// ------------------------------------------------------
String MANAGEMENT_SERVER::get_uri(void) {
  mngsrvr_println(__func__);

  String p = mserver->uri();
  mngsrvr_print(T_Urimsg);
  mngsrvr_println(p);
  return p;
}


// ------------------------------------------------------
// GENERIC HANDLER GET CLIENT REQUESTS
// ------------------------------------------------------
void MANAGEMENT_SERVER::handle_get(void) {
  mngsrvr_println(__func__);

  if (!check_access()) {
    return;
  }

  // return json string of state, on or off or value
  String jsonstr;

  mngsrvr_print("-get ");
  mngsrvr_println(mserver->argName(0));

  // get?alpaca=
  if (mserver->argName(0) == "alpacaserver") {
    // ascom alpaca server
    jsonstr = "{\"alpacaserver\":";
    if (ControllerData->get_alpacasrvr_enable() == STATE_ENABLED) {
      jsonstr = jsonstr + "\"enabled\", ";
    } else {
      jsonstr = jsonstr + "\"disabled\", ";
    }
    jsonstr = jsonstr + "\"alpacastatus\":";
    if (alpacasrvr_status == STATUS_RUNNING) {
      jsonstr = jsonstr + "\"running\", ";
    } else {
      jsonstr = jsonstr + "\"stopped\", ";
    }
    jsonstr = jsonstr + "\"alpacaport\":" + String(ControllerData->get_alpacasrvr_port()) + " }";
    send_json(jsonstr);
    return;
  }

  // get?boardconfig=
  else if (mserver->argName(0) == "boardconfig") {
    // Problem: this is the file. If var was just set then after 30s it
    // is written to file. We are not reading from cache
    File bfile = LittleFS.open("/cntlr_board.json", "r");
    if (!bfile) {
      jsonstr = "{ \"err\":\"unable to read file\" }";
    } else {
      jsonstr = bfile.readString();
      bfile.close();
    }
    send_json(jsonstr);
    return;
  }

  // get?coilpower=
  else if (mserver->argName(0) == "coilpower") {
    if (ControllerData->get_coilpower_enable() == STATE_ENABLED) {
      jsonstr = "{ \"coilpower\":\"enabled\" }";
    } else {
      jsonstr = "{ \"coilpower\":\"disabled\" }";
    }
    send_json(jsonstr);
    return;
  }

  // get?focuserconfig=
  else if (mserver->argName(0) == "focuserconfig") {
    // Problem: this is the file. If var was just set then after 30s it
    // is written to file. We are not reading from cache
    File bfile = LittleFS.open("/cntlr_focuser.json", "r");
    if (!bfile) {
      jsonstr = "{ \"err\":\"unable to read file\" }";
    } else {
      jsonstr = bfile.readString();
      bfile.close();
    }
    send_json(jsonstr);
    return;
  }

  // get?display=
  else if (mserver->argName(0) == "display") {
    if (ControllerData->get_display_enable() == STATE_ENABLED) {
      jsonstr = "{ \"display\":\"enabled\", ";
    } else {
      jsonstr = "{ \"display\":\"disabled\", ";
    }
    if (display_status == STATUS_RUNNING) {
      jsonstr = jsonstr + "\"displaystatus\":\"running\" }";
    } else {
      jsonstr = jsonstr + "\"displaystatus\":\"stopped\" }";
    }
    send_json(jsonstr);
    return;
  }

  // get?hpsw=
  else if (mserver->argName(0) == "hpsw") {
    bool state = driverboard->hpsw_alert();
    if (ControllerData->get_hpswitch_enable() == STATE_ENABLED) {
      if (state) {
        jsonstr = "{ \"hpsw\":1 }";
      } else {
        jsonstr = "{ \"hpsw\":0 }";
      }
    } else {
      jsonstr = "{ \"hpsw\": -1 }";
    }
    send_json(jsonstr);
    return;
  }

  // get?ismoving=
  else if (mserver->argName(0) == "ismoving") {
    bool imstate;
    portENTER_CRITICAL(&isMovingMux);
    imstate = isMoving;
    portEXIT_CRITICAL(&isMovingMux);
    jsonstr = "{ \"ismoving\":" + String(imstate) + " }";
    send_json(jsonstr);
    return;
  }

  // get?leds=
  else if (mserver->argName(0) == "leds") {
    if (ControllerData->get_inoutled_enable() == STATE_ENABLED) {
      jsonstr = "{ \"leds\":\"enabled\", ";
    } else {
      jsonstr = "{ \"leds\":\"disabled\", ";
    }
    if (ControllerData->get_inoutled_mode() == LEDPULSE) {
      jsonstr = jsonstr + "\"ledmode\":\"pulse\" }";
    } else {
      jsonstr = jsonstr + "\"ledmode\":\"move\" }";
    }
    send_json(jsonstr);
    return;
  }

  // get?motorspeed=
  else if (mserver->argName(0) == "motorspeed") {
    jsonstr = "{ \"motorspeed\":" + String(ControllerData->get_motorspeed()) + ", ";
  }

  // get?motorspeeddelay=
  else if (mserver->argName(0) == "motorspeeddelay") {
    jsonstr = jsonstr + "\"motorspeeddelay\":" + String(ControllerData->get_brdmsdelay()) + " }";
    send_json(jsonstr);
    return;
  }

  // get?park=
  else if (mserver->argName(0) == "park") {
    if (ControllerData->get_park_enable() == STATE_ENABLED) {
      jsonstr = "{ \"park\":\"enabled\", \"parktime\":" + String(ControllerData->get_parktime()) + " }";
    } else {
      jsonstr = "{ \"park\":\"disabled\", \"parktime\":" + String(ControllerData->get_parktime()) + " }";
    }
    send_json(jsonstr);
    return;
  }

  // get?position=
  else if (mserver->argName(0) == "position") {
    bool imstate;
    portENTER_CRITICAL(&isMovingMux);
    imstate = isMoving;
    portEXIT_CRITICAL(&isMovingMux);
    jsonstr = "{ \"position\":" + String(ControllerData->get_fposition())
              + ", \"maxsteps\":" + String(ControllerData->get_maxstep())
              + ", \"ismoving\":" + String(imstate) + " }";
    send_json(jsonstr);
    return;
  }

  // get?reverse=
  else if (mserver->argName(0) == "reverse") {
    if (ControllerData->get_reverse_enable() == STATE_ENABLED) {
      jsonstr = "{ \"reverse\":\"enabled\" }";
    } else {
      jsonstr = "{ \"reverse\":\"disabled\" }";
    }
    send_json(jsonstr);
    return;
  }

  // get?rssi=
  else if (mserver->argName(0) == "rssi") {
    jsonstr = "{ \"rssi\":" + String(WiFi.RSSI()) + " }";
    send_json(jsonstr);
    return;
  }

  // get?stepmode=
  else if (mserver->argName(0) == "stepmode") {
    jsonstr = "{ \"stepmode\":" + String(ControllerData->get_brdstepmode()) + " }";
    send_json(jsonstr);
    return;
  }

  // get?stallguard=
  else if (mserver->argName(0) == "stallguard") {
    byte sgval = driverboard->getstallguardvalue();
    byte sg = ControllerData->get_stallguard_state();
    if (sg == Use_Stallguard) {
      jsonstr = "{ \"stallguardstate\":\"Use_Stallguard\", ";
    } else if (sg == Use_Physical_Switch) {
      jsonstr = "{ \"stallguardstate\":\"Use_Physical_Switch\", ";
    } else if (sg == Use_None) {
      jsonstr = "{ \"stallguardstate\":\"Use_None\", ";
    } else {
      // error
      jsonstr = "{ \"sg_state\":\"error\", ";
    }
    jsonstr = jsonstr + "\"sg_value\":" + String(sgval) + " }";
    send_json(jsonstr);
    return;
  }

  // get?temp=
  else if (mserver->argName(0) == "temp") {
    if (ControllerData->get_tempprobe_enable() == STATE_ENABLED) {
      jsonstr = "{ \"tprobe\":\"enabled\", ";
    } else {
      jsonstr = "{ \"tprobe\":\"disabled\", ";
    }
    if (tempprobe_status == STATUS_RUNNING) {
      jsonstr = jsonstr + "\"tprobestatus\":\"running\", ";
    } else {
      jsonstr = jsonstr + "\"tprobestatus\":\"stopped\", ";
    }
    jsonstr = jsonstr + "\"temperature\":" + String(temp, 2) + " }";
    send_json(jsonstr);
    return;
  }

  // get?tcpipserver=
  else if (mserver->argName(0) == "tcpipserver") {
    jsonstr = "{ \"tcpipserver\":";
    if (ControllerData->get_tcpipsrvr_enable() == STATE_ENABLED) {
      jsonstr = jsonstr + "\"enabled\", ";
    } else {
      jsonstr = jsonstr + "\"disabled\", ";
    }
    jsonstr = jsonstr + "\"tcpipstatus\":";
    if (tcpipsrvr_status == STATUS_RUNNING) {
      jsonstr = jsonstr + "\"running\", \"tcpipport\":" + String(ControllerData->get_tcpipsrvr_port()) + " }";
    } else {
      jsonstr = jsonstr + "\"stopped\", \"tcpipport\":" + String(ControllerData->get_tcpipsrvr_port()) + " }";
    }
    send_json(jsonstr);
    return;
  }

  // get?tmc2209current=
  else if (mserver->argName(0) == "tmc2209current") {
    jsonstr = "{\"tmc2209current\":" + String(ControllerData->get_tmc2209current()) + " }";
    send_json(jsonstr);
    return;
  }

  // get?tmc2225current=
  else if (mserver->argName(0) == "tmc2225current") {
    jsonstr = "{\"tmc2225current\":" + String(ControllerData->get_tmc2225current()) + " }";
    send_json(jsonstr);
    return;
  }

  // get?webserver=
  else if (mserver->argName(0) == "webserver") {
    jsonstr = "{ \"webserver\":";
    if (ControllerData->get_websrvr_enable() == STATE_ENABLED) {
      jsonstr = jsonstr + "\"enabled\", ";
    } else {
      jsonstr = jsonstr + "\"disabled\", ";
    }
    jsonstr = jsonstr + "\"webstatus\":";
    if (websrvr_status == STATUS_RUNNING) {
      jsonstr = jsonstr + "\"running\", \"webport\":" + String(ControllerData->get_websrvr_port()) + " }";
    } else {
      jsonstr = jsonstr + "\"stopped\", \"webport\":" + String(ControllerData->get_websrvr_port()) + " }";
    }
    send_json(jsonstr);
    return;
  } else {
    mngsrvr_print("-err arg ");
    mngsrvr_println(mserver->argName(0));
    jsonstr = "{ \"error\":\"unknown-command\" }";
    send_json(jsonstr);
    return;
  }
}

// ------------------------------------------------------
// GENERIC HANDLER SET CLIENT COMMANDS
// ------------------------------------------------------
void MANAGEMENT_SERVER::handle_set(void) {
  mngsrvr_println(__func__);

  if (!check_access()) {
    return;
  }

  // get parameter after ?
  String jsonstr;
  String va;
  String drvbrd = ControllerData->get_brdname();

  // alpaca server
  va = mserver->arg("alpacaserver");
  if (va != "") {
    if (va == TLC_ENABLE) {
      ControllerData->set_alpacasrvr_enable(STATE_ENABLED);
      jsonstr = "{ \"alpacaserver\":\"enabled\" }";
    } else if (va == TLC_DISABLE) {
      if (alpacasrvr_status == STATUS_RUNNING) {
        alpacasrvr->stop();
      }
      alpacasrvr_status = STATUS_STOPPED;
      ControllerData->set_alpacasrvr_enable(STATE_DISABLED);
      jsonstr = "{ \"alpacaserver\":\"disabled\" }";
    } else if (va == TLC_START) {
      if (ControllerData->get_alpacasrvr_enable() == STATE_ENABLED) {
        alpacasrvr_status = alpacasrvr->start();
        if (alpacasrvr_status == STATUS_RUNNING) {
          jsonstr = "{ \"alpacastatus\":\"running\" }";
        } else {
          jsonstr = "{ \"alpacastatus\":\"stopped\" }";
        }
      }
    } else if (va == TLC_STOP) {
      if (alpacasrvr_status == STATUS_RUNNING) {
        alpacasrvr->stop();
      }
      alpacasrvr_status = STATUS_STOPPED;
      jsonstr = "{ \"alpacastatus\":\"stopped\" }";
    }
    send_json(jsonstr);
    return;
  }

  va = mserver->arg("alpacaport");
  if (va != "") {
    if (alpacasrvr_status == STATUS_STOPPED) {
      unsigned long tmp = va.toInt();
      ControllerData->set_alpacasrvr_port(tmp);
      jsonstr = "{ \"alpacaport\":" + String(tmp) + " }";
    } else {
      jsonstr = "{ \"alpacaport\": \"error-not-set\" }";
    }
    send_json(jsonstr);
    return;
  }

  // coilpower
  va = mserver->arg("coilpower");
  if (va != "") {
    if (va == TLC_ENABLE) {
      ControllerData->set_coilpower_enable(STATE_ENABLED);
      driverboard->enablemotor();
      jsonstr = "{ \"coilpower\":\"enabled\" }";
    } else if (va == TLC_DISABLE) {
      ControllerData->set_coilpower_enable(STATE_DISABLED);
      driverboard->releasemotor();
      jsonstr = "{ \"coilpower\":\"disabled\" }";
    }
    send_json(jsonstr);
    return;
  }

  // display enable/disable
  va = mserver->arg("display");
  if (va != "") {
    if (va == TLC_ENABLE) {
      ControllerData->set_display_enable(STATE_ENABLED);
      jsonstr = "{ \"display\":\"enabled\" }";
    } else if (va == TLC_DISABLE) {
      // stop the display if running
      if (display_status == STATUS_RUNNING) {
        display_stop();
      }
      display_status = STATUS_STOPPED;
      ControllerData->set_display_enable(STATE_DISABLED);
      jsonstr = "{ \"display\":\"disabled\" }";
    }
    send_json(jsonstr);
    return;
  }

  // display status RUNNING, STOPPED, start, stop
  va = mserver->arg("displaystatus");
  if (va != "") {
    if (va == TLC_START) {
      if (ControllerData->get_display_enable() == STATE_ENABLED) {
        display_status = display_start();
        if (display_status == STATUS_RUNNING) {
          jsonstr = "{ \"displaystatus\":\"running\" }";
        } else {
          jsonstr = "{ \"displaystatus\":\"stopped\" }";
        }
      } else {
        jsonstr = "{ \"displaystatus\":\"stopped\" }";
      }
    } else if (va == TLC_STOP) {
      // stop the display
      if (display_status == STATUS_RUNNING) {
        display_clear();
        display_stop();
      }
      display_status = STATUS_STOPPED;
      jsonstr = "{ \"display\":\"stopped\" }";
    }
    send_json(jsonstr);
    return;
  }

  // halt
  va = mserver->arg("halt");
  if (va != "") {
    if (va == "yes") {
      bool imstate;
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux);
      if (imstate) {
        portENTER_CRITICAL(&halt_alertMux);
        halt_alert = true;
        portEXIT_CRITICAL(&halt_alertMux);
        ftargetPosition = driverboard->getposition();
      } else {
        mngsrvr_println("MS:Focuser is NOT moving: Do NOT issue halt_alert");
      }
    }
    jsonstr = "{ \"halt\":" + String(driverboard->getposition()) + " }";
    send_json(jsonstr);
    return;
  }

  // home position switch enable
  va = mserver->arg("hpsw");
  if (va != "") {
    if (va == TLC_ENABLE) {
      ControllerData->set_hpswitch_enable(STATE_ENABLED);
      if (driverboard->init_hpsw()) {
        jsonstr = "{ \"hpsw\":\"enabled\" }";
      } else {
        jsonstr = "{ \"hpsw\":\"disabled\" }";
      }
    } else if (va == TLC_DISABLE) {
      ControllerData->set_hpswitch_enable(STATE_DISABLED);
      jsonstr = "{ \"hpsw\":\"off\" }";
    }
    send_json(jsonstr);
    return;
  }

  // leds in out enable
  va = mserver->arg("leds");
  if (va != "") {
    if (va == TLC_ENABLE) {
      if (driverboard->set_leds(STATE_ENABLED)) {
        jsonstr = "{ \"leds\":\"enabled\" }";
      } else {
        // error could not be set
        jsonstr = "{ \"leds\":\"disabled\" }";
      }
    } else if (va == TLC_DISABLE) {
      if (driverboard->set_leds(STATE_DISABLED)) {
        jsonstr = "{ \"leds\":\"disabled\" }";
      } else {
        // error could not be disabled
        jsonstr = "{ \"leds\":\"enabled\" }";
      }
    }
    send_json(jsonstr);
    return;
  }

  // leds mode, pulse or move
  va = mserver->arg("ledmode");
  if (va != "") {
    if (va == "pulse") {
      ControllerData->set_inoutled_mode(LEDPULSE);
      jsonstr = "{ \"ledmode\":\"pulse\" }";
    } else if (va == "move") {
      ControllerData->set_inoutled_mode(LEDMOVE);
      jsonstr = "{ \"ledmode\":\"move\" }";
    }
    send_json(jsonstr);
    return;
  }

  // motorspeed
  va = mserver->arg("motorspeed");
  if (va != "") {
    int tmp = va.toInt();
    RangeCheck(&tmp, SLOW, FAST);
    ControllerData->set_motorspeed(tmp);
    jsonstr = "{ \"motorspeed\":" + String(tmp) + " }";
    send_json(jsonstr);
    return;
  }

  // motorspeeddelay value
  va = mserver->arg("motorspeeddelay");
  if (va != "") {
    unsigned long tmp = va.toInt();
    ControllerData->set_brdmsdelay(tmp);
    jsonstr = "{ \"motorspeeddelay\":" + String(tmp) + " }";
    send_json(jsonstr);
    return;
  }

  // move - moves focuser position
  va = mserver->arg("move");
  if (va != "") {
    long tmp = va.toInt();
    RangeCheck(&tmp, 0, ControllerData->get_maxstep());
    ftargetPosition = tmp;
    jsonstr = "{ \"move\":" + String(ftargetPosition) + " }";
    send_json(jsonstr);
    return;
  }

  // park enabled state
  va = mserver->arg("park");
  if (va != "") {
    if (va == TLC_ENABLE) {
      ControllerData->set_park_enable(STATE_ENABLED);
      jsonstr = "{ \"park\":\"enabled\" }";
    } else if (va == TLC_DISABLE) {
      ControllerData->set_park_enable(STATE_DISABLED);
      jsonstr = "{ \"park\":\"disabled\" }";
    }
    send_json(jsonstr);
    return;
  }

  // Park time
  va = mserver->arg("parktime");
  if (va != "") {
    int pt = va.toInt();
    // range check 0 - 300 (5m)
    RangeCheck(&pt, 0, 600);
    ControllerData->set_parktime(pt);
    // update park_maxcount
    portENTER_CRITICAL(&parkMux);
    park_maxcount = pt * 10;  // convert to timeslices
    portEXIT_CRITICAL(&parkMux);
    jsonstr = "{ \"parktime\":" + String(pt) + " }";
    send_json(jsonstr);
    return;
  }

  // position - does not move focuser
  va = mserver->arg("position");
  if (va != "") {
    long tmp = va.toInt();
    RangeCheck(&tmp, 0, ControllerData->get_maxstep());
    ftargetPosition = tmp;
    ControllerData->set_fposition(ftargetPosition);  // current position in LittleFS
    driverboard->setposition(ftargetPosition);       // current position in driver board
    jsonstr = "{ \"position\":" + String(ftargetPosition) + " }";
    send_json(jsonstr);
    return;
  }

  // reverse direction
  va = mserver->arg("reverse");
  if (va != "") {
    if (va == TLC_ENABLE) {
      ControllerData->set_reverse_enable(STATE_ENABLED);
      jsonstr = "{ \"reverse\":\"enabled\" }";
    } else if (va == TLC_DISABLE) {
      ControllerData->set_reverse_enable(STATE_DISABLED);
      jsonstr = "{ \"reverse\":\"disabled\" }";
    }
    send_json(jsonstr);
    return;
  }

  va = mserver->arg("stallguardstate");
  if (va != "") {
    jsonstr = "{ \"state\": \"not implemented yet\" }";
    //Use_Stallguard, Use_Physical_Switch, Use_None
    if (va == "stallguard") {
      tmc2209stallguard thisstate = Use_Stallguard;
      // save stallguard source
      ControllerData->set_stallguard_state(thisstate);
      // set stallguard value
      driverboard->setstallguardvalue(ControllerData->get_stallguard_value());
      // enable hpsw
      ControllerData->set_hpswitch_enable(STATE_ENABLED);
      // reset hpsw
      driverboard->init_hpsw();
      mngsrvr_println(T_Use_Stallguard);
      jsonstr = "{ \"state\": \"Use_Stallguard\" }";
    } else if (va == "switch") {
      tmc2209stallguard thisstate = Use_Physical_Switch;
      // save stallguard source
      ControllerData->set_stallguard_state(thisstate);
      // enable hpsw
      ControllerData->set_hpswitch_enable(STATE_ENABLED);
      // disable stallguard for tmc2209
      driverboard->setstallguardvalue(0);
      // reset hpsw
      driverboard->init_hpsw();
      mngsrvr_println(T_Use_Physical_Switch);
      jsonstr = "{ \"state\": \"Use_Physical_Switch\" }";
    } else if (va == "none") {
      tmc2209stallguard thisstate = Use_None;
      // save state
      ControllerData->set_stallguard_state(thisstate);
      // disable hpsw
      ControllerData->set_hpswitch_enable(STATE_DISABLED);
      // disable stallguard for tmc2209
      driverboard->setstallguardvalue(0);
      // reset hpsw
      driverboard->init_hpsw();
      mngsrvr_println(T_Use_None);
      jsonstr = "{ \"state\": \"Use_None\" }";
    } else {
      // error
    }
    send_json(jsonstr);
    return;
  }

  // stall guard value
  va = mserver->arg("stallguardvalue");
  if (va != "") {
    int tmp = va.toInt();
    // write value to 2209 registers and update ControllerData
    driverboard->setstallguardvalue((byte)tmp);
    tmp = ControllerData->get_stallguard_value();
    jsonstr = "{ \"sg_value\":" + String(tmp) + " }";
    send_json(jsonstr);
    return;
  }

  // stepmode
  va = mserver->arg("stepmode");
  if (va != "") {
    int tmp = va.toInt();
    // write to pins and update mySetupData
    driverboard->setstepmode(tmp);
    // read actual stepmode set by driverboard
    tmp = ControllerData->get_brdstepmode();
    jsonstr = "{ \"stepmode\":" + String(tmp) + " }";
    send_json(jsonstr);
    return;
  }

  // tcpip server
  va = mserver->arg("tcpipserver");
  if (va != "") {
    if (va == TLC_ENABLE) {
      ControllerData->set_tcpipsrvr_enable(STATE_ENABLED);
      jsonstr = "{ \"tcpipserver\":\"enabled\" }";
    } else if (va == TLC_DISABLE) {
      if (tcpipsrvr_status) {
        tcpipsrvr->stop();
      }
      tcpipsrvr_status = STATUS_STOPPED;
      ControllerData->set_tcpipsrvr_enable(STATE_DISABLED);
      jsonstr = "{ \"tcpipserver\":\"disabled\" }";
    } else if (va == TLC_START) {
      tcpipsrvr_status = tcpipsrvr->start();
      if (tcpipsrvr_status == STATUS_RUNNING) {
        jsonstr = "{ \"tcpipstatus\":\"running\" }";
      } else {
        jsonstr = "{ \"tcpipstatus\":\"stopped\" }";
      }
    } else if (va == TLC_STOP) {
      if (tcpipsrvr_status == STATUS_RUNNING) {
        tcpipsrvr->stop();
      }
      tcpipsrvr_status = STATUS_STOPPED;
      jsonstr = "{ \"tcpipstatus\":\"stopped\" }";
    }
    send_json(jsonstr);
    return;
  }

  va = mserver->arg("tcpipport");
  if (va != "") {
    if (tcpipsrvr_status == STATUS_RUNNING) {
      jsonstr = "{ \"tcpipport\":\"error-not-set\" }";
    } else {
      unsigned long tmp = va.toInt();
      ControllerData->set_tcpipsrvr_port(tmp);
      jsonstr = "{ \"tcpipport\":" + String(tmp) + " }";
    }
  }

  // temperature probe enable/disable
  va = mserver->arg("tempprobe");
  if (va != "") {
    if (va == TLC_ENABLE) {
      ControllerData->set_tempprobe_enable(STATE_ENABLED);
      jsonstr = "{ \"tempprobe\":\"enabled\" }";
    } else if (va == TLC_DISABLE) {
      if (tempprobe_status == STATUS_RUNNING) {
        tempprobe->stop();
      }
      tempprobe_status = STATUS_STOPPED;
      ControllerData->set_tempprobe_enable(STATE_DISABLED);
      jsonstr = "{ \"tempprobe\":\"disabled\" }";
    }
    send_json(jsonstr);
    return;
  }

  // temperature probe start stop
  va = mserver->arg("tempprobe");
  if (va != "") {
    if (va == TLC_START) {
      if (ControllerData->get_tempprobe_enable() == STATE_ENABLED) {
        tempprobe_status = tempprobe->start();
        if (tempprobe_status == STATUS_RUNNING) {
          jsonstr = "{ \"tempprobe\":\"running\" }";
        } else {
          jsonstr = "{ \"tempprobe\":\"stopped\" }";
        }
      } else {
        jsonstr = "{ \"tempprobe\":\"disabled\" }";
      }
    } else if (va == TLC_STOP) {
      // is it running, if so then stop it
      if (tempprobe_status == STATUS_RUNNING) {
        tempprobe->stop();
      }
      tempprobe_status = STATUS_STOPPED;
      jsonstr = "{ \"tempprobe\":\"stopped\" }";
    }
    send_json(jsonstr);
    return;
  }

  // tmc2209current
  va = mserver->arg("tmc2209current");
  if (va != "") {
    int tmp = va.toInt();
    // write current value to tmc22xx, call ControllerData->set_tmc2209current(temp);
    driverboard->settmc2209current(tmp);
    jsonstr = "{ \"tmc2209current\":" + String(tmp) + " }";
    send_json(jsonstr);
    return;
  }

  // tmc2225current
  va = mserver->arg("tmc2225current");
  if (va != "") {
    int tmp = va.toInt();
    // write current value to tmc22xx, call ControllerData->set_tmc2225current(temp);
    driverboard->settmc2225current(tmp);
    jsonstr = "{ \"tmc2225current\":" + String(tmp) + " }";
    send_json(jsonstr);
    return;
  }

  // web server
  va = mserver->arg("webserver");
  if (va != "") {
    if (va == TLC_ENABLE) {
      ControllerData->set_websrvr_enable(STATE_ENABLED);
      jsonstr = "{ \"webserver\":\"enabled\" }";
    } else if (va == TLC_DISABLE) {
      if (websrvr_status == STATUS_RUNNING) {
        websrvr->stop();
      }
      websrvr_status = STATUS_STOPPED;
      ControllerData->set_websrvr_enable(STATE_DISABLED);
      jsonstr = "{ \"webserver\":\"disabled\" }";
    } else if (va == TLC_START) {
      if (websrvr_status == STATUS_RUNNING) {
        jsonstr = "{ \"webstatus\":\"running\" }";
      } else {
        // web server not running
        // attempt to start the web server
        websrvr_status == websrvr->start();
        if (websrvr_status == STATUS_RUNNING) {
          jsonstr = "{ \"webstatus\":\"running\" }";
        } else {
          jsonstr = "{ \"webstatus\":\"stopped\" }";
        }
      }
    } else if (va == TLC_STOP) {
      // is it on?
      if (websrvr_status == STATUS_RUNNING) {
        websrvr->stop();
      }
      websrvr_status = STATUS_STOPPED;
      jsonstr = "{ \"webstatus\":\"stopped\" }";
    }
    send_json(jsonstr);
    return;
  }

  // web server port
  va = mserver->arg("webport");
  if (va != "") {
    if (websrvr_status == STATUS_STOPPED) {
      unsigned long tmp = va.toInt();
      ControllerData->set_websrvr_port(tmp);
      jsonstr = "{ \"webport\":" + String(tmp) + " }";
    } else {
      jsonstr = "{ \"webport\":\"error-not-set\" }";
    }
    send_json(jsonstr);
    return;
  }

  if (jsonstr != "") {
    send_json(jsonstr);
  } else {
    send_json("{ \"error\":\"not set\" }");
  }
}

// ------------------------------------------------------
// GET POSITION AND SEND TO WEB CLIENT
// XHTML
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_position() {
  mserver->send(REQUESTOK, TEXTPLAIN, String(driverboard->getposition()));
}

// ------------------------------------------------------
// GET ISMOVING AND SEND TO WEB CLIENT
// xhtml
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_ismoving() {
  bool imstate;

  portENTER_CRITICAL(&isMovingMux);
  imstate = isMoving;
  portEXIT_CRITICAL(&isMovingMux);

  if (imstate) {
    mserver->send(REQUESTOK, TEXTPLAIN, T_TRUE);
  } else {
    mserver->send(REQUESTOK, TEXTPLAIN, T_FALSE);
  }
}

// ------------------------------------------------------
// GET TARGET POSITION AND SEND TO WEB CLIENT
// xhtml
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_targetposition() {
  mserver->send(REQUESTOK, TEXTPLAIN, String(ftargetPosition));
}

// ------------------------------------------------------
// GET HEAP AND SEND TO CLIENT
// xhtml
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_heap() {
  mserver->send(REQUESTOK, TEXTPLAIN, String(ESP.getFreeHeap()));
}

// ------------------------------------------------------
// GET SYSTEM UPDATE TIME SEND TO CLIENT
// xhtml
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_sut() {
  get_systemuptime();
  mserver->send(REQUESTOK, TEXTPLAIN, systemuptime);
}

// ------------------------------------------------------
// GET NETWORK SIGNAL STRENGTH
// xhtml
// ------------------------------------------------------
void MANAGEMENT_SERVER::get_rssi(void) {
  mserver->send(REQUESTOK, TEXTPLAIN, String(WiFi.RSSI()));
}

// -------------------------------------------------------
// myFP2E32Dev WEB SERVER CLASS DEFINITIONS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// web_server.h
// -------------------------------------------------------

#if !defined(_web_server_h_)
#define _web_server_h_


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>
#include <ArduinoJson.h>
#include "FS.h"
#include <LittleFS.h>
#include "WebServer.h"


// -------------------------------------------------------
// SUPPORT FUNCTIONS
// -------------------------------------------------------


// -------------------------------------------------------
// CLASS
// -------------------------------------------------------
class WEB_SERVER {
public:
  WEB_SERVER();
  bool start(void);
  void stop(void);
  void loop(bool);
  void get_notfound(void);

  void Send_NoPage(void);
  void send_redirect(String);
  void get_presets(void);
  void post_presets(void);
  void get_index(void);
  void get_move(void);
  void post_move(void);

  // xhtml
  void get_position(void);
  void get_ismoving(void);
  void get_targetposition(void);
  void get_temperature(void);
  void get_park(void);
  void get_coilpower(void);
  void get_heap(void);
  void get_sut(void);

private:
  void send_json(String);
  void send_xhtml(String);
  void send_ACAOheader(void);
  String get_contenttype(String filename);

  WebServer *_web_server;
  bool _loaded = STATE_NOTCONNECTED;
  bool _parked = PARKED;
};



#endif  // #if !defined(_web_server_h_)

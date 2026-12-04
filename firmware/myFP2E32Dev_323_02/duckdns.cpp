// -------------------------------------------------------
// myFP2E32Dev DUCKDNS CLASS METHODS
// © Robert Brown 2014-2026. All Rights Reserved.
// Optional, Enable/Disable in config.h
// duckdns.cpp
// -------------------------------------------------------


// -------------------------------------------------------
// EXTERNALS
// -------------------------------------------------------

#include <Arduino.h>
#include "config.h"

#if defined(ENABLE_DUCKDNS)


// -------------------------------------------------------
// CAUTION: DO NOT ENABLE DEBUGGING INFORMATION
// To see debug messages
//    uncomment DUCKDNS_PRINT 1 below
//    reprogram controller
//    Enable and Start Debug Server
//    If output is to Port,
//      Use app myDebugLogger set to TCP/IP interface
//    If output is to Serial,
//      Use app myDebugLogger set to Serial interface
// -------------------------------------------------------
// Remove comment below to enable messages
//#define DUCKDNS_PRINT 1

#ifdef DUCKDNS_PRINT
#define duckdns_print(fmt)   dbgsrvr_print(fmt)
#define duckdns_println(fmt) dbgsrvr_println(fmt)
#else
#define duckdns_print(fmt)
#define duckdns_println(fmt)
#endif


// -------------------------------------------------------
// CLASSES
// -------------------------------------------------------
#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

#include "debug_server.h"
extern DEBUG_SERVER *debugsrvr;


// -------------------------------------------------------
// EXTERNS
// -------------------------------------------------------
extern char duckdnsdomain[];
extern char duckdnstoken[];


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
// https://github.com/ayushsharma82/EasyDDNS
#include <EasyDDNS.h>
#include "duckdns.h"


// -------------------------------------------------------
// DUCKDNS CLASS
// -------------------------------------------------------
DUCK_DNS::DUCK_DNS() {
  _loaded = STATE_NOTLOADED;
  cntlr_ip.reserve(24);
}


// -------------------------------------------------------
// START DUCKDNS
// -------------------------------------------------------
bool DUCK_DNS::start(void) {
  bootmsg_print("DUCK_DNS ");
  bootmsg_println(__func__);

  // prevent any attempt to start if server is already started
  if (_loaded == STATE_LOADED) {
    duckdns_println(T_RUNNING);
    return true;
  }

  // if server is not enabled then return
  if (ControllerData->get_duckdns_enable() == STATE_DISABLED) {
    duckdns_println(DISABLED);
    return false;
  }

  // Set DDNS Service Name to "duckdns"
  EasyDDNS.service("duckdns");

  String domain = ControllerData->get_duckdns_domain();
  int domainlen = domain.length() + 1;
  String token = ControllerData->get_duckdns_token();
  int tokenlen = token.length() + 1;
  char ddd[domainlen];
  char ddt[tokenlen];
  domain.toCharArray(ddd, domainlen);
  token.toCharArray(ddt, tokenlen);
  // Enter ddns Domain & Token | Example - "esp.duckdns.org", "1234567"
  EasyDDNS.client(ddd, ddt);
  duckdns_print("domain: ");
  duckdns_println(ddd);
  duckdns_print("token: ");
  duckdns_println(ddt);
  // Get Notified when your IP changes, set callback method .onUpdate()
  EasyDDNS.onUpdate([&](const char* old_duckdns_ip, const char* new_duckdns_ip) {
    // copy new ip address into working var
    cntlr_ip = String(new_duckdns_ip);
    duckdns_print("ddns:ipchange:");
    duckdns_println(new_duckdns_ip);
  });
  _loaded = STATE_LOADED;
  duckdns_status = STATUS_RUNNING;
  duckdns_println(T_RUNNING);
  updatenow();
  return true;
}


// -------------------------------------------------------
// STOP DUCKDNS
// -------------------------------------------------------
void DUCK_DNS::stop() {
  duckdns_print("DUCK_DNS ");
  duckdns_println(__func__);

  _loaded = false;
  duckdns_status = STATUS_STOPPED;
  duckdns_print(TUC_STOP);
  duckdns_println(Duckmsg);
}


// -------------------------------------------------------
// GET IP ADDRESS FROM EASYDNS SERVER
// -------------------------------------------------------
String DUCK_DNS::get_ddns_ip() {
  return cntlr_ip;
}


// -------------------------------------------------------
// UPDATE DUCKDNS
// -------------------------------------------------------
void DUCK_DNS::updatenow() {
  duckdns_print("DUCK_DNS ");
  duckdns_println(__func__);

  // apply new refresh time if duckdns is running
  if (_loaded == STATE_LOADED) {
    // refreshtime is in seconds, convert to milliseconds
    //unsigned long dtime = ControllerData->get_duckdns_refreshtime() * 1000;
    //EasyDDNS.update(dtime);

    duckdns_print(T_UPDATING);
    duckdns_println(Duckmsg);

    EasyDDNS.update(false);      // to be handled by task timer
    duckdns_print("IP: ");
    duckdns_println(new_duckdns_ip);
  }
  else {
    duckdns_print(T_NOTLOADED);
    duckdns_print(Duckmsg);
  }
}

#endif  // #ifdef ENABLE_DUCKDNS

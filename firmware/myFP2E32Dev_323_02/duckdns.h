// -------------------------------------------------------
// myFP2E32Dev DUCKSDNS CLASS DEFINITION
// © Robert Brown 2014-2026. All Rights Reserved.
// duckdns.h
// -------------------------------------------------------

#ifndef _duck_dns_h_
#define _duck_dns_h_

#include <Arduino.h>
#include "config.h"
#if defined(ENABLE_DUCKDNS)


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------


// -------------------------------------------------------
// CLASS
// -------------------------------------------------------
class DUCK_DNS {
public:
  DUCK_DNS();
  bool start(void);
  void stop(void);
  void updatenow(void);
  String get_ddns_ip(void);

private:
  bool _loaded = STATE_NOTLOADED;
  const char new_duckdns_ip[20] = "                   ";
  const char old_duckdns_ip[20] = "                   ";
  String cntlr_ip;
};


#endif  // #ifndef _duck_dns_h_
#endif  // #if defined(ENABLE_DUCKDNS)

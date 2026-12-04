// -------------------------------------------------------
// myFP2E32Dev DEBUG SERVER CLASS DEFINITIONS
// © Robert Brown 2020-2026. All Rights Reserved.
// debug_server.h
// -------------------------------------------------------

#if !defined(_debug_server_h_)
#define _debug_server_h_

#include <Arduino.h>
#include "defines.h"
#include "config.h"

#include <WiFiServer.h>

// -------------------------------------------------------
// DEFINES
// -------------------------------------------------------

// -------------------------------------------------------
// CLASS
// -------------------------------------------------------
class DEBUG_SERVER {
public:
  DEBUG_SERVER();
  void begin(void);

  bool start(void);
  void stop(void);

  void check_client(void);
  bool get_serverstate(void);

  void print(const char *);
  void print(char);
  void print(int);
  void print(unsigned int);
  void print(double);
  void print(String);
  void print(long);
  void print(unsigned long);

  void println(char *);
  void println(char);
  void println(int);
  void println(unsigned int);
  void println(double);
  void println(String);
  void println(long);
  void println(unsigned long);

private:
  void processCommand(void);
  void clearclient(void);
  bool check_status(void);

  WiFiServer *_mydebugserver = NULL;
  NetworkClient *_myclient = NULL;
  IPAddress _myclientIPAddress;  // IP Address for connection
  bool _clientstatus = false;
  bool _loaded = false;
  char _clientaddress[BUFFER16LEN] = { 0 };
};

#endif  // #if !defined(_debug_server_h_)

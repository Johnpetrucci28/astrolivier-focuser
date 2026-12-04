// -------------------------------------------------------
// myFP2E32Dev TCP/IP SERVER CLASS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// tcpip_server.h
// -------------------------------------------------------

#if !defined(_tcpip_server_h)
#define _tcpip_server_h

#include <WiFi.h>
#include <WiFiServer.h>
#include <NetworkClient.h>

#define MAXCONNECTIONS 4


// ---------------------------------------------------------
// CLASS
// ---------------------------------------------------------
class TCPIP_SERVER {
public:
  TCPIP_SERVER();
  void begin();

  bool start(void);  // start the tcp/ip server
  void stop(void);   // top the tcp/ip server
  void loop(bool);   // check for new client and manage existing clients

  int get_clients();
  void not_loaded(void);
  void send_reply(const char *, int);

  void build_reply(const char, bool, int);
  void build_reply(const char, const char *, int);
  void build_reply(const char, unsigned char, int);
  void build_reply(const char, float, int, int);
  void build_reply(const char, int, int);
  void build_reply(const char, long, int);
  void build_reply(const char, unsigned long, int);
  void build_reply(const char, String, int);
  void build_reply_board(const char, const char *, int);
  void build_reply_config(const char, const char *, int);
  void build_reply_string(const char, const char *, int);

  char *ftoa(char *, double, int);
  void cachepresets(void);

private:
  void process_command(int);

  NetworkServer *_myserver;
  NetworkClient *_myclients[MAXCONNECTIONS] = { NULL };  // 4 connections allowed
  IPAddress _myclientsIPAddressList[MAXCONNECTIONS];     // IP Address for each connection
  bool _myclientsfreeslot[MAXCONNECTIONS];               // indicator for free connection slot
  int _totalclients = 0;
  bool _clientstatus = false;
  bool _loaded = STATE_NOTLOADED;
  bool _parked = NOT_PARKED;
  unsigned long _port = TCPIPSERVERPORT;
  long _presets[10] = { 0 };  // cache presets for commands :90 and :91
  const char _EOC = '#';      // 0x23   '#'  end of command
  const char _RTOKEN = '$';   // $ is start of reply
};


#endif  // #if !defined(_tcpip_server_h)

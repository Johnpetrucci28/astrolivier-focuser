//---------------------------------------------------
// myFP2ES32Dev ALPACA SERVER CLASS DEFINITION
// © Robert Brown 2014-2025. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// Default Configuration
// alpaca_server.h
//---------------------------------------------------

#ifndef _alpaca_server_h
#define _alpaca_server_h

#include <Arduino.h>
#include "defines.h"

// ALPACA DISCOVERY
#include <WiFiUdp.h>
#include <WebServer.h>


#define Is_False 0
#define Is_True  1
#define Is_Valid 1

#define Is_Null      -1
#define Is_NonDigits -2
#define Is_Space     -3
#define Is_Negative  -4
#define Is_Invalid   -5
#define Is_NotFound  -6
#define Is_Zero      -7


//---------------------------------------------------
// CLASS
//---------------------------------------------------
class ALPACA_SERVER {
public:
  ALPACA_SERVER(void);

  bool start(void);
  void stop(void);
  void loop(void);

  void get_home(void);
  void get_focusersetup(void);
  void get_notfound(void);
  void file_sys_error(void);
  void Send_NoPage(void);

  // ASCOM Methods Common To All Devices
  void put_action(void);
  void put_commandblind(void);
  void put_commandbool(void);
  void put_commandstring(void);

  void put_connect(void);
  void get_connected(void);
  void put_connected(void);
  void get_connecting(void);

  void get_description(void);
  void get_devicestate(void);
  void put_disconnect(void);
  void get_driverinfo(void);
  void get_driverversion(void);
  void get_interfaceversion(void);
  void get_name(void);
  void get_supportedactions(void);

  // FOCUSER SPECIFIC
  void get_absolute(void);
  void get_maxstep(void);
  void get_maxincrement(void);
  void get_temperature(void);
  void get_position(void);
  void put_halt(void);
  void get_ismoving(void);
  void get_stepsize(void);
  void get_tempcomp(void);
  void put_tempcomp(void);
  void get_tempcompavailable(void);
  void put_move(void);

  // MANAGEMENT API
  void get_man_apiversions(void);
  void get_man_description(void);
  void get_man_configureddevices(void);

  // xhtml
  void get_heap(void);
  void get_sut(void);

private:
  void check_Alpaca_Discovery(void);
  void getURLParameters(void);
  void get_uri_args(void);
  void parseURLargs(void);
  int  getArg(String);
  bool parseClientID(void);
  bool parseClientTransactionID(void);

  //bool IsConnected(void);

  bool IsAllDigits(String);
  bool IsContainsSpace(String);
  bool IsContainsMinus(String);

  void sendmycontent(String);
  void sendmyheader(void);
  void send_reply(int, String, String);
  void send_error(String);

  void printMethodName(String);
  void printreply(String);
  void printIDs(int, int, int);

  bool _loaded = STATE_NOTLOADED;
  bool _trace;
  bool _discoverystatus = STATUS_STOPPED;
  bool _connecting = false;
  bool _ConnectedState = STATE_NOTCONNECTED;
  char _packetBuffer[255] = { 0 };
  const int INTERFACEVERSION = 3;
  int ServerTransactionID = 0;
  int ClientID = 0;
  int ClientTransactionID = 0; // 
  long _pos = 0L;              // position value for move cmd

  bool ClientID_found = false;
  bool ClientTransactionID_found = false;
  int _ClientIDArg;             // ClientID Argument passed by Client
  int _ClientTransactionIDArg;  // ClientTransactionID Argument passed by Client
  int _TempCompArg;             // Temperature Compensation Argument passed by Client
  int _PositionArg;             // Move Argument passed by Client
  int _ConnectArg;              // Connect Argument passed by Client
  int _ConnectedArg;            // Connected Argument passed by Client
  
  int ErrorNumber = 0;
  String ErrorMessage = "";
  String clientidtmp;
  String clienttransactionidtmp;
  
  WebServer *_alpacaserver;

  String _ALPACA_SERVER_DESCRIPTION;
  String _uri_args;
  String _uri_type;
  bool _put_connect_flag;
  bool _tempcomp_flag;

  const char *DASHLINE = "----------------------------------";

  const char *_ALPACA_GUID = "FC2983CA-6995-4BDE-A581-C2F744AF7C34";
  const char *_SERVERNAME = "myFP2ESP32";
  const char *_SERVER_VERSION = "2.0";
  const char *_DRIVERINFO = "Alpaca myFP2ESP32 Driver v1_5";
  const char *_MANUFACTURER = "R Brown";
  const char *_MANUFACTURERVERSION = "2.0";
  const char *_LOCATION = "New Zealand";
  const char *_MANAGEMENTINFO = "{ \"ServerName\": \"%SNUM%\", \"Manufacturer\": \"R. Brown\", \"ManufacturerVersion\": \"%VNUM%\", \"Location\": \"New Zealand\" }";

  const char *TSERVERTRANSACTIONID = "ServerTransactionID ";
  const char *TALPACA_NOTIMPLEMENTED = "not implemented";
  const char *TINVALIDOPERATION = "invalid request";

  const char *TALPACAFALSE = "false";
  const char *TALPACATRUE = "true";
  const char *TREPLY = "reply: ";
  const char *TClientID = "ClientID ";
  const char *TClientTransactionID = "ClientTransactionID ";

  const char *TArg = "Arg: ";
  const char *TArgContainsSpace = "arg contains a space ";
  const char *TArgContainsMinus = "arg is negative";
  const char *TArgIsNull = "arg is Null ";
  const char *TArgIsTrue = "arg is 'true' ";
  const char *TArgIsFalse = "arg is 'false' ";
  const char *TArgContainsNonDigits = "arg contains non digits ";
  const char *TArgValid = "arg ok ";
  const char *TArgInValid = "arg invalid ";

  const char *THandleClientID = "Handle ClientID";
  const char *TClientIDFound = "ClientID found";
  const char *TClientIDIsZero = "ClientID is 0";
  const char *TClientIDNonDigit = "ClientID contains non-digit";
  const char *TClientIDNull = "ClientID is null";
  const char *TClientIDSpace = "ClientID contains a space";
  const char *TClientIDNegative = "ClientID is negative";
  const char *TClientIDNotFound = "ClientID not found";
  const char *TClientIDNotValid = "ClientID not valid";

  const char *THandleClientTransactionID = "Handle ClientTransactionID";
  const char *TClientTransactionIDIsZero = "ClientTransactionID is 0";
  const char *TClientTransactionIDNonDigit = "ClientTransactionID contains non-digit";
  const char *TClientTransactionIDNull = "ClientTransactionID is null";
  const char *TClientTransactionIDSpace = "ClientTransactionID begins with space";
  const char *TClientTransactionIDNegative = "ClientTransactionID is negative";
  const char *TClientTransactionIDNotFound = "ClientTransactionID not found";
  const char *TClientTransactionIDNotValid = "ClientTransactionID not valid";

  const char *TALLDigits = "arg is All Digits";
};

#endif

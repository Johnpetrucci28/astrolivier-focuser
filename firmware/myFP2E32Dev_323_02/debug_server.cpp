// -------------------------------------------------------
// myFP2E32Dev DEBUG SERVER CLASS METHODS
// © Robert Brown 2020-2026. All Rights Reserved.
// Dependancies
//    ControllerData
// Default Configuration
// debug_server.cpp
// -------------------------------------------------------


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>
#include "config.h"

#include <NetworkClient.h>
#include <WiFiServer.h>
#include <time.h>

#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

// debug server
#include "debug_server.h"
extern DEBUG_SERVER *debugserver;


// -------------------------------------------------------
// EXTERNS
// -------------------------------------------------------


// -------------------------------------------------------
// DEFINES
// -------------------------------------------------------


// -------------------------------------------------------
// CLASS
// -------------------------------------------------------
DEBUG_SERVER::DEBUG_SERVER() {
  _loaded = STATE_NOTLOADED;
  _clientstatus = STATE_NOTCONNECTED;
}

// -------------------------------------------------------
// CLEAR DEBUG CLIENT
// -------------------------------------------------------
void DEBUG_SERVER::clearclient(void) {
  _myclientIPAddress = IPAddress(0, 0, 0, 0);
  sprintf(_clientaddress, "%s%c", _myclientIPAddress.toString().c_str(), 0x00);
  _clientstatus = STATE_NOTCONNECTED;
}


// -------------------------------------------------------
// START DEBUG SERVER
// -------------------------------------------------------
bool DEBUG_SERVER::start() {
  // if server already loaded then return
  if ((_loaded == STATE_LOADED) || (debugsrvr_status == STATUS_RUNNING)) {
    return true;
  }

  clearclient();
  // Debug Server cannot print to itself because it 
  // hasnt started yet.

  // check if server already created, if not, create one
  // _loaded is at STATE_NOTLOADED

  // create the server
  _mydebugserver = new WiFiServer(ControllerData->get_debugsrvr_port());

  _mydebugserver->begin();
  _loaded = STATE_LOADED;
  debugsrvr_status = STATUS_RUNNING;
  return true;
}

// -------------------------------------------------------
// STOP SERVER
// -------------------------------------------------------
void DEBUG_SERVER::stop(void) {
  debugsrvr_status = STATUS_STOPPED;
  _clientstatus = STATE_NOTCONNECTED;
  clearclient();
  if (_mydebugserver) {
    delete _mydebugserver;
  }
  _loaded = STATE_NOTLOADED;
}


// -------------------------------------------------------
// CHECK CLIENT
// check if a client has requested connection,
// terminated connection or has sent a request
// MAJOR WARNING: DO NOT ENABLE AND DEBUG MESSAGES IN THIS FUNCTION
// -------------------------------------------------------
void DEBUG_SERVER::check_client(void) {
  // avoid a crash
  if (_loaded == STATE_NOTLOADED) {
    return;
  }

  // check if any new connections
  NetworkClient newclient = _mydebugserver->accept();
  // there is a new tcp/ip client
  if (newclient) {
    // is a client already connected?
    if (_clientstatus != STATE_CONNECTED) {
      // no client connected, so use this newclient
      _myclient = new NetworkClient(newclient);
      // get IP of new client
      _myclientIPAddress = newclient.remoteIP();
      sprintf(_clientaddress, "%s%c", _myclientIPAddress.toString().c_str(), 0x00);
      _clientstatus = STATE_CONNECTED;
      // newClient will dispose at end of loop()
      newclient.stop();
    } else {
      // already a client, do drop this new client
      newclient.stop();
    }
  }

  // check if debug client is connected
  // check if any data received from debug client
  if (_clientstatus == STATE_CONNECTED) {
    // if client is connected
    if (_myclient->connected()) {
      // if client has send request
      while (_myclient->available()) {
        // process request and send client number
        this->processCommand();
      }
    } else {
      // not connected, stop client
      _myclient->stop();
      // release client
      delete _myclient;
      clearclient();
    }
  }
}


// -------------------------------------------------------
// CHECK STATUS
// If not running return false
// -------------------------------------------------------
bool DEBUG_SERVER::check_status(void) {
  // if not running then return
  if (debugsrvr_status == STATUS_RUNNING) {
    return true;
  }
  // if not loaded then return
  if (_loaded == STATE_LOADED) {
    return true;
  }
  // not loaded, not running
  return false;
}


// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT
// char array
// -------------------------------------------------------
void DEBUG_SERVER::print(const char *s) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    // send to serial
    Serial.print(s);
  } else {
    // send to port
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->print(s);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT
// char
// -------------------------------------------------------
void DEBUG_SERVER::print(char c) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.print(c);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->print(c);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT
// int
// -------------------------------------------------------
void DEBUG_SERVER::print(int d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    // output is to Serial
    Serial.print(d);
  } else {
    // output is to a port
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->print(d);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT
// unsigned int
// -------------------------------------------------------
void DEBUG_SERVER::print(unsigned int d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.print(d);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->print(d);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT
// double
// -------------------------------------------------------
void DEBUG_SERVER::print(double d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.print(d);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->print(d);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT
// String
// -------------------------------------------------------
void DEBUG_SERVER::print(String s) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    //Serial.println("debug server output = serial");
    Serial.print(s);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->print(s);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT
// long
// -------------------------------------------------------
void DEBUG_SERVER::print(long d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.print(d);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->print(d);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT
// unsigned long
// -------------------------------------------------------
void DEBUG_SERVER::print(unsigned long d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.print(d);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->print(d);
      }
    }
  }
}


// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT AND NEWLINE
// char array
// -------------------------------------------------------
void DEBUG_SERVER::println(char *s) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    //Serial.println("debug server output = serial");
    Serial.println(s);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->println(s);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT AND NEWLINE
// char
// -------------------------------------------------------
void DEBUG_SERVER::println(char c) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.println(c);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->println(c);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT AND NEWLINE
// int
// -------------------------------------------------------
void DEBUG_SERVER::println(int d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.println(d);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->println(d);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT AND NEWLINE
// int + newline
// -------------------------------------------------------
void DEBUG_SERVER::println(unsigned int d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.println(d);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->println(d);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT AND NEWLINE
// double
// -------------------------------------------------------
void DEBUG_SERVER::println(double d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.println(d);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->println(d);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT AND NEWLINE
// String
// -------------------------------------------------------
void DEBUG_SERVER::println(String s) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.println(s);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->println(s);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT AND NEWLINE
// long
// -------------------------------------------------------
void DEBUG_SERVER::println(long d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.println(d);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->println(d);
      }
    }
  }
}

// -------------------------------------------------------
// PRINT MESSAGE TO CLIENT AND NEWLINE
// unsigned long
// -------------------------------------------------------
void DEBUG_SERVER::println(unsigned long d) {
  if (check_status() == false) {
    return;
  }

  if (ControllerData->get_debugsrvr_out() == DEBUGSERVEROUTPUTSERIAL) {
    Serial.println(d);
  } else {
    // if client is still connected
    if (_clientstatus) {
      if (_myclient->connected()) {
        // send reply
        _myclient->println(d);
      }
    }
  }
}

// -------------------------------------------------------
// PROCESSCOMMAND
// reply to any client request with "connected"
// -------------------------------------------------------
void DEBUG_SERVER::processCommand() {
  // read
  static char msg[] = { "Connected " };

  while (_myclient->available()) {
    _myclient->read();
  }

  println(msg);
}

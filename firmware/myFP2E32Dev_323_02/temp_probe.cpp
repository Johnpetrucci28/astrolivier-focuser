// -------------------------------------------------------
// myFP2E32Dev TEMPERATURE PROBE CLASS METHODS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger Manz, 2020-2021. All Rights Reserved.
// Temperature Probe, Resolution, temperature compensation
// Default Configuration
// temp_probe.cpp
// -------------------------------------------------------


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>
#include "defines.h"

#include "controller_data.h"
extern CONTROLLER_DATA *ControllerData;

// https://github.com/PaulStoffregen/OneWire
#include <OneWire.h>  

#include <myDallasTemperature.h>
#include "temp_probe.h"


// -------------------------------------------------------
// DEBUGGING
// CAUTION: DO NOT ENABLE DEBUGGING INFORMATION
// To see debug messages
//    uncomment TEMPPROBE_PRINT 1 below
//    reprogram controller
//    Enable and Start Debug Server
//    If output is to Port,
//        Use app myDebugLogger set to TCP/IP interface
//    If output is to Serial,
//        Use app myDebugLogger set to Serial interface
// -------------------------------------------------------
// Remove comment to send debug messages to the Debug Server
//#define TEMPPROBE_PRINT 1

#ifdef TEMPPROBE_PRINT
#define tprobe_print(fmt) dbgsrvr_print(fmt)
#define tprobe_println(fmt) dbgsrvr_println(fmt)
#else
#define tprobe_print(fmt)
#define tprobe_println(fmt)
#endif


// -------------------------------------------------------
// EXTERNALS
// -------------------------------------------------------


// -------------------------------------------------------
// DEFINES
// -------------------------------------------------------
// temperature compensation DO NOT CHANGE
#define TEMP_FALLING 1
#define TEMP_RISING 0


// -------------------------------------------------------
// CLASS
// Pass ControllerData->get_brdtemppin() as the pin number
// -------------------------------------------------------
TEMP_PROBE::TEMP_PROBE(int pin)
  : _pin(pin) {
  _loaded = STATE_NOTLOADED;
  _found = NOT_FOUND;
  _lasttemp = DEFAULTTEMP;
  tempcomp_state = STATE_DISABLED;
}


// -------------------------------------------------------
// INIT THE TEMP PROBE, RETURN FALSE=ERROR, TRUE=OK
// -------------------------------------------------------
bool TEMP_PROBE::init() {
  tprobe_print("TEMP_PROBE ");
  tprobe_println(__func__);

  _loaded = STATE_NOTLOADED;
  _found = NOT_FOUND;
  _lasttemp = DEFAULTTEMP;
  tempcomp_state = STATE_DISABLED;
  tempcomp_available = false;

  // check if valid pin is defined for board
  if (ControllerData->get_brdtemppin() == -1) {
    tprobe_println(T_NOTSUPPORTED);
    tempcomp_available = false;
    return false;
  }

  _tpOneWire = new OneWire();
  _tpOneWire->begin(_pin);
  _tpsensor = new DallasTemperature(_tpOneWire);
  _tpsensor->begin();

  if (_tpsensor->getDeviceCount() != 0) {
    // get the probe address ID so we can set the probe resolution
    if (_tpsensor->getAddress(_tpAddress, 0)) {
      tprobe_println(T_FOUND);
      tempcomp_available = true;
      _found = FOUND;
      return true;
    }
  }
  tprobe_println(T_NOTFOUND);
  return false;
}


// -------------------------------------------------------
// START THE TEMP PROBE
// -------------------------------------------------------
bool TEMP_PROBE::start() {
  bootmsg_print("TEMP_PROBE ");
  bootmsg_println(__func__);

  // this board supports temperature probe?
  if (ControllerData->get_brdtemppin() == -1) {
    tprobe_println(T_NOTSUPPORTED);
    _loaded = STATE_NOTLOADED;
    _found = NOT_FOUND;
    _lasttemp = DEFAULTTEMP;
    tempcomp_available = false;
    tempcomp_state = STATE_DISABLED;
    return false;
  }

  // board supports temp probe
  // is it enabled?
  if (ControllerData->get_tempprobe_enable() == STATE_DISABLED) {
    // not enabled
    tprobe_println(DISABLED);
    _loaded = STATE_NOTLOADED;
    _lasttemp = DEFAULTTEMP;
    tempcomp_available = false;
    tempcomp_state = STATE_DISABLED;
    return false;
  } else {
    // enabled, search for a sensor
    tprobe_println(T_SEARCHING);
    if (_tpsensor->getDeviceCount() != 0) {
      // get the address so we can set the probe resolution
      if (_tpsensor->getAddress(_tpAddress, 0)) {
        tprobe_println(T_FOUND);
        _found = FOUND;
        // set probe resolution
        _tpsensor->setResolution(_tpAddress, ControllerData->get_tempresolution());
        // request the sensor to begin a temperature reading
        _tpsensor->requestTemperatures();
        _found = FOUND;
        _loaded = STATE_LOADED;
        tempcomp_available = true;
        tempcomp_state = ControllerData->get_tempcomp_onload();
        tprobe_println(T_RUNNING);
        return true;
      } else {
        // could not get sensor address info
        tprobe_println("E getAddress");
        _loaded = STATE_NOTLOADED;
        tempcomp_available = false;
        tempcomp_state = STATE_DISABLED;
      }
    } else {
      // temp probe not found
      tprobe_println(T_NOTFOUND);
      _loaded = STATE_NOTLOADED;
      tempcomp_available = false;
      tempcomp_state = STATE_DISABLED;
    }
    return false;
  }
}

// -------------------------------------------------------
// STOP PROBE
// -------------------------------------------------------
void TEMP_PROBE::stop() {
  bootmsg_print("TEMP_PROBE ");
  bootmsg_println(__func__);
  _loaded = STATE_NOTLOADED;
  tempcomp_available = false;
  tempcomp_state = STATE_DISABLED;
}

// -------------------------------------------------------
// GET LOADED
// -------------------------------------------------------
bool TEMP_PROBE::get_loaded(void) {
  return _loaded;
}

// -------------------------------------------------------
// RETURN TEMP PROBE FOUND
// -------------------------------------------------------
bool TEMP_PROBE::get_found() {
  return _found;
}

// -------------------------------------------------------
// START A TEMPERATURE READING,
// can take up to 700mS, but we will do an async read
// -------------------------------------------------------
void TEMP_PROBE::request() {
  if (_loaded == STATE_LOADED) {
    _tpsensor->requestTemperatures();
  }
}

// -------------------------------------------------------
// SET PROBE RESOLUTION
// -------------------------------------------------------
void TEMP_PROBE::set_resolution(byte tpr) {
  if (_loaded == STATE_LOADED) {
    _tpsensor->setResolution(_tpAddress, tpr);
  }
}

// -------------------------------------------------------
// READ TEMP VALUE
// -------------------------------------------------------
float TEMP_PROBE::read(void) {
  if (_loaded == STATE_LOADED) {
    // get temperature, always in celsius
    float result = _tpsensor->getTempCByIndex(0);
    // avoid erronous readings
    if (result > -40.0 && result < 80.0) {
      // valid, save in _lasttemp
      _lasttemp = result;
    } else {
      // invalid, use the last valid temp reading
      result = _lasttemp;
    }
    return result;
  } else {
    return _lasttemp;
  }
}

// -------------------------------------------------------
// UPDATE TEMP PROBE
// READ TEMPERATURE
// CHECK FOR TEMPERATURE COMPENSATION AND IF SO, APPLY TC RULES
// -------------------------------------------------------
float TEMP_PROBE::update(void) {
  tprobe_print(T_UPDATING);
  tprobe_println(Tempmsg);
  if (_loaded == STATE_NOTLOADED) {
    return _lasttemp;
  }

  // track tempcompenabled changes
  static byte tcchanged = tempcomp_state;
  // start with a temp request
  static byte requesttempflag = 0;
  static float tempval;
  // start temperature to use when temperature compensation is enabled
  static float starttemp;

  if (tcchanged != tempcomp_state) {
    tcchanged = tempcomp_state;
    if (tcchanged == 1) {
      starttemp = read();
    }
  }

  if (requesttempflag) {
    tempval = read();
  } else {
    _tpsensor->requestTemperatures();
  }

  // toggle flag
  requesttempflag ^= 1;

  // check for temperature compensation
  if (tempcomp_state) {
    // calculate if temp has moved by more than 1 degree
    if ((abs)(starttemp - tempval) >= 1) {
      long newPos;
      // temperature falling (1) or rising (0)?
      byte temperaturedirection;
      temperaturedirection = (tempval < starttemp) ? TEMP_FALLING : TEMP_RISING;

      // check if tc direction for compensation is inwards
      if (ControllerData->get_tcdirection() == TC_DIRECTION_IN) {
        // temperature compensation direction is inwards, if temperature falling then move in else move out

        if (temperaturedirection == TEMP_FALLING) {
          // then move inwards
          newPos = ftargetPosition - ControllerData->get_tempcoefficient();
        } else {
          // else move outwards
          newPos = ftargetPosition + ControllerData->get_tempcoefficient();
        }
      } else {
        // temperature compensation direction is out, if a fall then move out else move in
        if (temperaturedirection == TEMP_FALLING) {
          newPos = ftargetPosition + ControllerData->get_tempcoefficient();
        } else {
          newPos = ftargetPosition - ControllerData->get_tempcoefficient();
        }  // if ( temperaturedirection == 1 )
      }    // if (ControllerData->get_tcdirection() == 0)
      RangeCheck(&newPos, 0L, ControllerData->get_maxstep());
      ftargetPosition = newPos;
      // save this current temp point for future reference
      starttemp = tempval;
    }  // end of check for tempchange >=1
  }    // end of check for tempcomp enabled
  return tempval;
}

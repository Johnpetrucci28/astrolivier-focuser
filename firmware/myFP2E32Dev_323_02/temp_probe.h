// -------------------------------------------------------
// myFP2E32Dev support for DS18B20 Temperature Sensor
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger Manz, 2020-2021. All Rights Reserved.
// temp_probe.h
// -------------------------------------------------------


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#if !defined(_temp_probe_h_)
#define _temp_probe_h_

#include <OneWire.h>
#include <myDallasTemperature.h>


// -------------------------------------------------------
// TEMPERATURE CLASS
// -------------------------------------------------------
class TEMP_PROBE {
public:
  TEMP_PROBE(int);
  bool  init(void);
  bool  start(void);
  void  stop(void);
  float update(void);
  float read(void);

  void set_resolution(byte);
  void request(void);
  bool get_loaded();
  bool get_found();

private:
  bool _loaded = STATE_NOTLOADED;
  bool _found = NOT_FOUND;
  uint8_t _pin;
  float _lasttemp = DEFAULTTEMP;  // E Tarant May 2026

  OneWire* _tpOneWire;
  DallasTemperature* _tpsensor;
  DeviceAddress _tpAddress; 
};


#endif  // #if !defined(_temp_probe_h_)

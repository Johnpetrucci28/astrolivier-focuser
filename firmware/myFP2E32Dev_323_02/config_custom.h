// -------------------------------------------------------------------
// myFP2E32Dev CUSTOM USER CONFIG FILE
// -------------------------------------------------------------------
// If you want to use a Custom Config file, then enable the following.
// NOTE: The name of the user config file is "config_custom.h" and all 
// the overrides are put into that file. See the file and the PDF for 
// more information.
//
// Only a LIMITED number of values/settings can be over-rided. If in 
// doubt contact me.
//
// DO NOT ADD ANY "#include " STATEMENTS IN THIS FILE. 
// -------------------------------------------------------------------


// -------------------------------------------------------------------
// CUSTOMCONFIG
// If you need to override an already defined setting then it must 
// first be "undefined" here, after which you can then specify the 
// new "setting".
// 
// Please do NOT change the focuser code or files, as that will 
// lead to very frustrating problems.// 
// -------------------------------------------------------------------
#ifndef _config_custom_h_
#define _config_custom_h_

#if defined(INCLUDE_CUSTOMCONFIG)


// -------------------------------------------------------------------
// EXAMPLE
// Override I2C pins [defines.h]
// -------------------------------------------------------------------
// NOTE 
// I2CSDA_ESP32DEV and I2CSCL_ESP32DEV defined in "defines.h"
// This example overrides these
#undef I2CSDA_ESP32DEV
#undef I2CSCL_ESP32DEV
#define I2CSDA_ESP32DEV 22 // LiLYGO T-Motor TMC2209
#define I2CSCL_ESP32DEV 21 // LiLYGO T-Motor TMC2209


// -------------------------------------------------------------------
// EXAMPLE
// Override ALPACASERVER PORT [defines.h]
// It can be changed using the Management Server
// -------------------------------------------------------------------
#undef ALPACASERVERPORT 
#define ALPACASERVERPORT 4141


// -------------------------------------------------------------------
// EXAMPLE
// Override WEBSERVER PORT [defines.h]
// It can be changed using the Management Server
// -------------------------------------------------------------------
#undef WEBSERVERPORT 
#define WEBSERVERPORT 8080


// -------------------------------------------------------------------
// EXAMPLE
// Override WATCHDOG TIMEOUT [defines.h, Default=30000 milliseconds]
// -------------------------------------------------------------------
#undef WDTimeout
#define WDTimeout 60000  // Milli-Seconds, 60s


// -------------------------------------------------------------------
// EXAMPLE
// Override Management Server Admin/Password which is set in 
// /defines/management_defines.h
// It can be changed by editing the management_defines.h file
// -------------------------------------------------------------------
#undef admin_username
#undef admin_password
#define admin_username "bob"
#define admin_password "bob"


// -------------------------------------------------------------------
// EXAMPLE
// Override MDNSName [app_defines.h]
// It can be changed by editing the app_defines.h file
// It can be changed using the Management Server
// -------------------------------------------------------------------
#undef DEFAULT_MDNSNAME
#define DEFAULT_MDNSNAME "Kazamm"


// -------------------------------------------------------------------
// EXAMPLE
// Override DeviceName [app_defines.h]
// It can be changed by editing the app_defines.h file
// It can be changed using the Management Server
// -------------------------------------------------------------------
#undef DEFAULT_DEVICENAME
#define DEFAULT_DEVICENAME "ThisIsIT"


// -------------------------------------------------------
// END OF CONFIG CUSTOM
// -------------------------------------------------------

#endif  // #if defined(INCLUDE_CUSTOMCONFIG)
#endif  // #ifndef _config_custom_h_

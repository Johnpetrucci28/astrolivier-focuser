// -------------------------------------------------------
// myFP2E32Dev FOCUSER CONFIG DEFINITIONS
// SPECIFY OPTIONS AND CONTROLLER MODE HERE
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// config.h
// -------------------------------------------------------
#ifndef _controller_config_h
#define _controller_config_h

#include <Arduino.h>
#include "boarddefs.h"
#include "defines.h"

// Caution: Do not enable a feature if the associated
// hardware is not fitted on the board. Enable or disable
// the specific options below.


// -------------------------------------------------------
// LEGACY BOARD NAMES [do not change these names]
// USE THIS IF YOU HAVE A PREVIOUS BUILT FOCUSER
// OR Building one using the ESP32DEV PCBs
// FSM  Fixed StepMode
// HS   Half Stepper Board (1..2)
// PCB  Printed Circuit Board
// SM   Step Mode
// TBD  To Be Deprecated in next firmware update
// WARNING Uncomment only ONE Board Name
// -------------------------------------------------------
// All boards are defined in boarddefs.h

//#define FOCUSER PRO2ESP32DRV8825       // PCB DRV8825     SM1..32
//#define FOCUSER PRO2ESP32L293DMINI     // PCB L283DMINI   HS  SM1..2 TBD
//#define FOCUSER PRO2ESP32L298N         // PCB L298N       HS  SM1..2
//#define FOCUSER PRO2ESP32L9110S        // PCB L9110S      HS  SM1..2 TBD
//#define FOCUSER PRO2ESP32ST6128        // PCB ST618-CL42T FSM SM1..128 (Jumpers)
//#define FOCUSER PRO2ESP32CL42T         // PCB ST618-CL42T FSM SM1..128 (Jumpers) [CLOSED LOOP + ENCODER]
//#define FOCUSER PRO2ESP32TMC2209       // PCB TMC22xx TMC2209 SM1..256
//#define FOCUSER PRO2ESP32TMC2209P      // PCB TMC22xx TMC2209 SM1..256 (Paul)
#define FOCUSER PRO2ESP32TMC2225       // PCB TMC22xx TMC2225 SM1..256
//#define FOCUSER PRO2ESP32ULN2003       // PCB ULN2003     HS  SM1..2

//#define FOCUSER PRO2ESP32DIY38PDRV8825 // DIY38P DRV8825  FSM SM1..32 (Jumpers)
//#define FOCUSER PRO2ESP32DIY38PL298N   // DIY38P L298N    HS  SM1..2
//#define FOCUSER PRO2ESP32DIY38PULN2003 // DIY38P ULN2003  HS  SM1..2

//#define FOCUSER PRO2ESP32LOLINS2MINI   // DIY DRV8825 FSM (TBD) Target=LOLIN S2 Mini
//#define FOCUSER PRO2ESP32R3WEMOS	      // DIY DRV8825 FSM SM1..32 (TBD) Target=R3
//#define FOCUSER PRO2ESP32WEMOSDRV8825H // DIY DRV8825 FSM SM1..32 (TBD) Target=Wemos, Holger
//#define FOCUSER PRO2ESP32TMC2209LGTM   // DIY TMC2209 SM1..256 LilyGo T-Motor (Eric Harant) Target=ESP32 Pico-D4 
// Set Target to XIAO_ESP32C3, No OTA (2MB APP, 2MB SPIFFS)
//#define FOCUSER PRO2ESP32TMC2209XIAOC3 // DIY TMC2209 SM1..256 Seeed Studio XIAO_ESP32C3 (Eric Harant)

// NOTE 1
// PRO2ESP32DIY38PDRV replaces PRO2ESP32LOLINS2MINI, PRO2ESP32R3WEMOS. PRO2ESP32WEMOSDRV8825H

// NOTE 2
// THE FOLLOWING FOCUSERS WILL BE DEPRECATED IN FUTURE
// (WILL BE REPACED WITH OTHER BOARD OPTIONS UNDER DEVELOPMENT)
// PRO2ESP32L293DMINI
// PRO2ESP32L9110S
// PRO2ESP32LOLINS2MINI
// PRO2ESP32R3WEMOS
// PRO2ESP32WEMOSDRV8825H


// -------------------------------------------------------
// FIXEDSTEPMODE (FSM)
// If Stepmode is set by jumpers on the Driver board then
// set FSM to jumpers value.
// If Stepmode is NOT set by jumpers, set FSM value to -1
// -------------------------------------------------------
// EXAMPLE If the jumpered stepmode was 1/4 then uncomment FIXEDSTEPMODE 4

#define FIXEDSTEPMODE  -1
//#define FIXEDSTEPMODE   1
//#define FIXEDSTEPMODE   2
//#define FIXEDSTEPMODE   4
//#define FIXEDSTEPMODE   8
//#define FIXEDSTEPMODE   16
//#define FIXEDSTEPMODE   32


// -------------------------------------------------------
// MOTOR STEPS PER REVOLUTION:
// MUST BE CORRECT FOR MOTOR TO STEP PROPERLY
// NOTE: A planetary gearbox significantly increase torque
// NOTE: Applicable to ALL Boards.
// -------------------------------------------------------
// See about.h examples of STEPSPERREVOLUTION

//#define STEPSPERREVOLUTION 2048   // 28BYJ-48 motor unipolar FULL Stepped
//#define STEPSPERREVOLUTION 4096   // 28BYJ-48 motor HALF Stepped
// ----------------------------------------------------------------
//#define STEPSPERREVOLUTION 400    // NEMA14 HM11-0404S 0.9° motor FULL STEPPED
//#define STEPSPERREVOLUTION 1036   // NEMA14 HS13-0804S-PG5 FULL STEPPED
//#define STEPSPERREVOLUTION 2072   // NEMA14 HS13-0804S-PG5 1/2 STEPPED
//#define STEPSPERREVOLUTION 3840   // NEMA14HS13-0804D-PG19 [0.8A] 19.20 FULL STEPPED
//#define STEPSPERREVOLUTION 7680   // NEMA14HS13-0804D-PG19 [0.8A] 19.20 1/2 STEPPED

// ----------------------------------------------------------------
//#define STEPSPERREVOLUTION 1036   // NEMA16 HS13-0604S-PG5 FULL STEPPED
//#define STEPSPERREVOLUTION 2748   // NEMA16 HS13-0604S-PG14 FULL STEPPED
#define STEPSPERREVOLUTION 10984   // NEMA16 HS13-0604S-PG14 1/4 STEPPED
// ----------------------------------------------------------------
//#define STEPSPERREVOLUTION 200    // NEMA17 FULL STEPPED
//#define STEPSPERREVOLUTION 1028   // NEMA17 17HS13-0404S-PG5 [0.4A] FULL STEPPED
//#define STEPSPERREVOLUTION 2056   // NEMA17 17HS13-0404S-PG5 [0.4A] 1/2 STEPPED
//#define STEPSPERREVOLUTION 2748   // NEMA17 17HS19-0406S-PG14 [0.4A] FULL STEPPED
//#define STEPSPERREVOLUTION 5496   // NEMA17 17HS19-0406S-PG14 [0.4A] 1/2 STEPPED
//#define STEPSPERREVOLUTION 3829   // NEMA17 17HS15-0404S-PG19 [0.4A] FULL STEPPED
//#define STEPSPERREVOLUTION 7659   // NEMA17 17HS15-0404S-PG19 [0.4A] 1/2 STEPPED
//#define STEPSPERREVOLUTION 5373   // NEMA17 17HS13-0404S-PG27 [0.4A] FULL STEPPED
//#define STEPSPERREVOLUTION 10746  // NEMA17 17HS13-0404S-PG27 [0.4A] 1/2 STEPPED

// HINT: If STEPPER MOTOR is half stepped multiply full values by 2


// -------------------------------------------------------
// CONTROLLER MODE ACCESSPOINT
// If not using ACCESSPOINT go to STATION
// Edit defines/accesspoint_defines.h for TCP/IP settings
// Edit defines/accesspoint_defines.h for WiFi SSID/PASSWORD
// -------------------------------------------------------
// remove comment to enable as ACCESSPOINT
//#define CONTROLLERMODE  ACCESSPOINT


// -------------------------------------------------------
// CONTROLLER MODE STATION
// If not using STATION, go to MDNS
// Also, edit defines/station_defines.h TCP/IP values
// Also, edit defines/station_defines.h users WiFi login
// SSID and PASSWORD values
// -------------------------------------------------------
// remove comment to enable as STATION
#define CONTROLLERMODE STATION

// Select ONLY ONE, either DYNAMICIP (default) or STATICIP
// Dynamic IP address is generated by network device
// (AP/Router) and can change over time
//#define IPADDRESSMODE DYNAMICIP

// IP address is generated by station and is fixed
#define IPADDRESSMODE  STATICIP


// -------------------------------------------------------
// WIFICONFIG:
// If not using WIFICONFIG, go to MDNS
// Dependancy: STATION
// -------------------------------------------------------
// Select EITHER of the following WiFi Config types,
// READWIFICONFIG or MULTIAP. Otherwise, leave both
// commented out

// To read SSID and PASSWORD from file wificonfig.json 
// at boot time, uncomment the following file
#define WIFICONFIGTYPE READWIFICONFIG

// To enable multi-ap using file wifimulticonfig.json
// at boot time, uncomment the following line
//#define WIFICONFIGTYPE  MULTIAP


// --------------------------------------------------------
// MDNS
// If not using MDNS, go to HOSTNAME
// See defines/app_defines.h
// Dependancy: WiFi, WebServer
// --------------------------------------------------------
// MDNS_NAME must be lowercase and limited to 12 characters
// Alphanumeric (0..9, a..z)
// To enable MDNS uncomment next line
//#define ENABLE_MDNS


// -------------------------------------------------------
// HOSTNAME
// If not using HOSTNAME, go to DISPLAY
// Hostname can be used to identify the Controller on a
// Network. The default Hostname is "expressif". When
// using 2 or more ESP32 devices on the same network,
// Hostname can be used to identify each Controller.
// -------------------------------------------------------
// To use DeviceName as HostName, uncomment the next line
//#define USE_DEVICENAME_AS_HOSTNAME


// -------------------------------------------------------
// TEXT DISPLAY (0.96" 8-lines) DRIVER TYPE (SSD1306)
// If not using TEXT DISPLAY go to LILYGO DISPLAY
// Library myOLED
// Uncomment display type and driver type
// -------------------------------------------------------
//#define DISPLAYTYPE   TEXT_OLED12864
//#define DRIVERTYPE    _SSD1306_


// -------------------------------------------------------
// LILYGO DISPLAY (0.46" 64x32 2-lines) DRIVER TYPE (SSD1306)
// If not using LILYGO DISPLAY go to GRAPHICS DISPLAY
// Library included in file display_lilygo.cpp
// Uncomment display type and driver type
// -------------------------------------------------------
//#define DISPLAYTYPE   LILYGO_OLED6432
//#define DRIVERTYPE    _LILYGO_


// -------------------------------------------------------
// GRAPHICS DISPLAY (1.3" 128*64) DRIVER TYPE (SSH1106)
// If not using GRAPHICS DISPLAY go to DUCKDNS
// https://github.com/ThingPulse/esp8266-oled-ssd1306
// -------------------------------------------------------
//#define DISPLAYTYPE   GRAPHIC_OLED12864
//#define DRIVERTYPE    _SSH1106_


// -------------------------------------------------------
// DUCKDNS
// -------------------------------------------------------
// If not using DUCKDNS goto Infra-red remote
// Edit defines/duckdns_defines.h for more DUCKDNS settings
// Dependency: STATION
// -------------------------------------------------------
// To use DUCKDNS uncomment the next line
//#define ENABLE_DUCKDNS


// -------------------------------------------------------
// INFRA-RED REMOTE CONTROLLER
// If not using Infra-red remote, go to TMC2209
// -------------------------------------------------------
// To enable the Infrared remote, uncomment next line
//#define ENABLE_IRREMOTE


// -------------------------------------------------------
// INCLUDE CUSTOM USER CONFIG FILE
// -------------------------------------------------------
// If not using Custom Config file then goto TMC2209 Home
// Position Switch Options
//
// NOTE: The name of the user config file is
// "config_custom.h" and all user overrides are put into
// that file.
//
// See file and user_guide PDF for more information.
// -------------------------------------------------------
// To use a Custom Config file, then enable the following.
//#define INCLUDE_CUSTOMCONFIG


// -------------------------------------------------------
// TMC2209 HOME POSITION SWITCH OPTIONS
// pre-configuration is finished
// -------------------------------------------------------
// Edit defines/tmcstepper_defines.h for TMC settings
// After reboot, configure TMC2209 features using Management
// Server, and settings on HPSW and MOTOR pages.
//
// Default settings HPSW : Disabled, Stall Guard : 100


// -------------------------------------------------------
// WARNING: DO NOT CHANGE BELOW THIS LINE
// COMPILER CHECKS, CHECK CONFIGURATION IN config.h
// TO ENSURE THAT THERE ARE NO CLASHES 
// -------------------------------------------------------
// FOCUSER must be defined
#if !defined(FOCUSER)
#error "error FOCUSER NOT defined"
#endif  // #if !defined(FOCUSER)


// Half Step Mode Boards
#if ((FOCUSER == PRO2ESP32ULN2003) \
     || (FOCUSER == PRO2ESP32L298N) \
     || (FOCUSER == PRO2ESP32L293DMINI) \
     || (FOCUSER == PRO2ESP32L9110S) \
     || (FOCUSER == PRO2ESP32DIY38PL298N) \
     || (FOCUSER == PRO2ESP32DIY38PULN2003))
#if (FIXEDSTEPMODE != -1)
#error "error FIXEDSTEPMODE must be set to -1 for these boards"
#endif  // #if (FIXEDSTEPMODE != -1)
#if !defined(STEPSPERREVOLUTION)
#error "error STEPSPERREVOLUTION NOT defined"
#endif  // #if !defined(STEPSPERREVOLUTION)
#endif  // #if ((FOCUSER == PRO2ESP32ULN2003) etc


// Fixed Step Mode Boards, ensure that SPR, FSM is defined
// and FSM is not -1
#if ((FOCUSER == PRO2ESP32R3WEMOS) \
     || (FOCUSER == PRO2ESP32WEMOSDRV8825H) \
     || (FOCUSER == PRO2ESP32DIY38PDRV8825) \
     || (FOCUSER == PRO2ESP32DIY38PCL42T) \
     || (FOCUSER == PRO2ESP32DIY38PST6128) \
     || (FOCUSER == PRO2ESP32ST6128) \
     || (FOCUSER == PRO2ESP32CL42T) \
     || (FOCUSER == PRO2ESP32LOLINS2MINI))
// require StepsPerRevolution to be set
#if !defined(STEPSPERREVOLUTION)
#error "error STEPSPERREVOLUTION must be defined for all FSM boards"
#endif  // #if !defined(STEPSPERREVOLUTION)
#if !defined(FIXEDSTEPMODE)
#error "error FIXEDSTEPMODE must be defined for all FSM boards"
#endif  // #if !defined(FIXEDSTEPMODE)
#if (FIXEDSTEPMODE == -1)
#error "For FSM boards, FIXEDSTEPMODE cannot be set to -1"
#endif  // #if (FIXEDSTEPMODE == -1)
#endif  // #if ((FOCUSER == PRO2ESP32R3WEMOS) \


// Ensure that fixed step mode == -1 for these boards
#if ((FOCUSER == PRO2ESP32DRV8825) \
  || (FOCUSER == PRO2ESP32ULN2003) \
  || (FOCUSER == PRO2ESP32L298N) \
  || (FOCUSER == PRO2ESP32L293DMINI) \
  || (FOCUSER == PRO2ESP32L9110S) \
  || (FOCUSER == PRO2ESP32DIY38PL298N) \
  || (FOCUSER == PRO2ESP32DIY38PULN2003) \
  || (FOCUSER == PRO2ESP32TMC2225) \
  || (FOCUSER == PRO2ESP32TMC2209) \
  || (FOCUSER == PRO2ESP32TMC2209P) \
  || (FOCUSER == PRO2ESP32TMC2209LGTM) \
  || (FOCUSER == PRO2ESP32TMC2209XIAOC3))
#if (FIXEDSTEPMODE != -1)
#error "For these boards, FIXEDSTEPMODE must be set to -1"
#endif  // #if (FIXEDSTEPMODE == -1)
#endif  // #if ((FOCUSER == PRO2ESP32DRV8825) \

// cannot run DUCKDNS with ACCESSPOINT
#if (CONTROLLERMODE == ACCESSPOINT)
#if defined(ENABLE_DUCKDNS)
#error "error DUCKDNS only works with STATION"
#endif  // #if defined(DUCKDNS)
#endif  // #if (CONTROLLERMODE == ACCESSPOINT)

#if defined(DISPLAYTYPE)
#if !defined(DRIVERTYPE)
#error "error DRIVERTYPE NOT defined"
#endif  // #if !defined(DRIVERTYPE)
#endif  // #if defined(DISPLAYTYPE)

#endif  // #ifndef _controller_config_h

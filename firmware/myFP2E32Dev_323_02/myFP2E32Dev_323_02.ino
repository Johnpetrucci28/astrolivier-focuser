//---------------------------------------------------
// myFP2ES32Dev FIRMWARE OFFICIAL RELEASE 323_01
// myFP2E32Dev_323_01.ino
// Date: 27-May-2026
//---------------------------------------------------
// Authors
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M,    2019-2021. All Rights Reserved.
// © Paul P,      2021-2022. All Rights Reserved. (TMC22xx code)
// © M Gulino,    2022-2025. All Rights Reserved. (MultiAP code)
// © Eric H,      2023-2025. All Rights Reserved. (LilyGo T-Motor code/board/config)
// © Hassnain,    2022.      All Rights Reserved. (Drag-Drop Upload)
//---------------------------------------------------


//---------------------------------------------------
// VERY IMPORTANT
//---------------------------------------------------
// Target: ESP32 Dev Module
// Partition: NO OTA (2MB APP, 2MB SPIFFS)  
// If all options are enabled in config.h
//   Firmware   size 1381331 bytes (65%)
//   Filesystem size 53816 bytes (16%)
//---------------------------------------------------


//---------------------------------------------------
// ARDUINO IDE SETTINGS AND LIBRARY SETTINGS
//---------------------------------------------------
// See about.h
//---------------------------------------------------


//---------------------------------------------------
// ESP-WROOM-32 DEV MODULE 30p
// PRINTED CIRCUIT BOARDS AND STRIPBOARDS
//---------------------------------------------------
// https://sourceforge.net/projects/myfocuserpro2-esp32/files/Boards2025/ESP32Dev-30p%20Boards/


//---------------------------------------------------
// ESP32DevKitC-38p DEV MODULE 38p
// DIY 
// CL42T, DRV8825, L298N, ST6128, ULN2003
//---------------------------------------------------
// https://sourceforge.net/projects/myfocuserpro2-esp32/files/Boards2025/ESP32DevKitC-38p%20DIY%20Boards/


//---------------------------------------------------
// CONFIG SECTION: YOU-TO-DO
// Edit config.h and specify the controller options.
// Edit .h files in /defines folder.
//---------------------------------------------------
// ARDUINO TARGET BOARD AND TARGETCPU (ESP32-S3-DEVKITC-1)
// FOCUSER TYPE (LEGACY) or (NEW FOCUSER)
// FIXEDSTEPMODE
// STEPSPERREVOLUTION
// CONTROLLER MODE, (ACCESSPOINT) or (STATION)
// IPADDRESSMODE (DYNAMICIP or STATICIP)
// WIFICONFIGTYPE (READWIFICONFIG or MULTIAP)
// MDNS
// USE_DEVICENAME_AS_HOSTNAME
// DISPLAYTYPE AND DRIVER TYPE
// DUCKDNS
// INFRARED REMOTE
// TMC2209 HOME POSITION SWITCH OPTIONS
// CUSTOM CONFIG


//---------------------------------------------------
// INTERFACES
//---------------------------------------------------
// ALPACA SERVER port 4040
// ALPACA DISCOVERY PORT 32337
// Debug Server port 9090 or Serial
// DUCKDNS
// Management Server port 6060 - Admin interface.
// TCP/IP Server port 2020 - used by applications.
// Web Server port 80 - HTML pages to control focuser.
// Web Server port 80 - Handling queries-responses, XHTML.


//---------------------------------------------------
// SPECIAL LICENSE
// Refer to user Guide PDF for Conditions of use
//---------------------------------------------------
// This code is released under license. If you copy or
// write new code based on the code in these files,
//  1. MUST include a link to the project files
//  2. MUST include references to the above author(s).


//---------------------------------------------------
// CONTRIBUTIONS
//---------------------------------------------------
// To say thank you for this project or help received, 
// please donate to one of the following relief organisations,
//   Desks For Kids  https://www.ms.now/kindfund
//   Saint Jude Children's Hospital https://www.stjude.org/
//   Covenant House https://www.covenanthouse.org/
//   SPCA https://www.spca.nz/donate/
//   Wellington Free Ambulance Service https://www.wfa.org.nz/donate


//---------------------------------------------------
// DO NOT EDIT BELOW THIS LINE
//---------------------------------------------------


//---------------------------------------------------
// NOMENCLATURE
// See about.h
//---------------------------------------------------


//---------------------------------------------------
// INCLUDES
//---------------------------------------------------
#include <Arduino.h>
#include <WiFiServer.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include "FS.h"
#include <LittleFS.h>
#include <WiFi.h>
#include <Wire.h>
#include <esp_task_wdt.h>

// includes boarddefs.h and defines.h
#include "config.h"


//---------------------------------------------------
// ACCESSPOINT : SOFTAP WiFi SSID and PASSWORD
// edit defines/softap_defines.h
//---------------------------------------------------
extern char myAPSSID[64];
extern char myAPPASSWORD[64];
extern IPAddress ap_ip;
extern IPAddress ap_dns;
extern IPAddress ap_gateway;
extern IPAddress ap_subnet;
#include "defines/softap_defines.h"


//---------------------------------------------------
// MULTI-AP
// see wifimulticonfig.json in data folder.
//---------------------------------------------------
#if defined(WIFICONFIGTYPE)
#if (WIFICONFIGTYPE == MULTIAP)
#include <WiFiMulti.h>
WiFiMulti wifiMulti;
// 10 AP entries is 1280.
#define MULTIAPDOCSIZE 1500
#endif
#endif


//---------------------------------------------------
// STATION : WiFi SSIDS PASSWORDS
// edit defines/station_defines.h
//---------------------------------------------------
extern char mySSID[];
extern char myPASSWORD[];
extern char mySSID_1[];
extern char myPASSWORD_1[];
#include "defines/station_defines.h"


//---------------------------------------------------
// CONTROLLER DATA CLASS
// Default Configuration: Included.
//---------------------------------------------------
#include "controller_data.h"
CONTROLLER_DATA *ControllerData;


//---------------------------------------------------
// DRIVER BOARD [uses Timer0]
// Default Configuration: Included.
//---------------------------------------------------
#include "driver_board.h"
DRIVER_BOARD *driverboard;


//---------------------------------------------------
// ALPACA SERVER
// Default Configuration: Included. Disabled.
//---------------------------------------------------
#include "alpaca_server.h"
ALPACA_SERVER *alpacasrvr;


//---------------------------------------------------
// DEBUG SERVER
// Default Configuration: Included. Disabled.
//---------------------------------------------------
#include "debug_server.h"
DEBUG_SERVER *debugsrvr;


//---------------------------------------------------
// MANAGEMENT SERVER
// Settings are in defines/management_defines.h
// Default Configuration: Included. Enabled.
//---------------------------------------------------
#include "management_server.h"
MANAGEMENT_SERVER *mngsrvr;


//---------------------------------------------------
// MDNS
// Dependency: WebServer.
// Optional.
//---------------------------------------------------
#if defined(ENABLE_MDNS)
#include <ESPmDNS.h>
#endif


//---------------------------------------------------
// TCP/IP SERVER
// Default Configuration: Included. Enabled.
//---------------------------------------------------
#include "tcpip_server.h"
TCPIP_SERVER *tcpipsrvr;


//---------------------------------------------------
// WEB SERVER
// Default Configuration: Included. Disabled.
//---------------------------------------------------
#include "web_server.h"
WEB_SERVER *websrvr;


//---------------------------------------------------
// IN-OUT LEDS
// Default Configuration: Included. Disabled.
// Loaded with DriverBoard.
//---------------------------------------------------


//---------------------------------------------------
// PUSHBUTTONS
// Default Configuration: Included. Disabled.
// Loaded with DriverBoard.
//---------------------------------------------------


//---------------------------------------------------
// JOYSTICKS
// Default Configuration: Included. Disabled.
// Loaded with DriverBoard.
//---------------------------------------------------


//---------------------------------------------------
// DISPLAY
// Library  Text      Library myOLED
// Library  MiniOled  Library minioled
// Library  LilyGo    in class
// Library  Graphics  https://github.com/ThingPulse/esp8266-oled-ssd1306
// Optional. Disabled.
//---------------------------------------------------
// _display_type is TEXT_OLED12864 LILYGO_OLED6432
// or GRAPHIC_OLED12864.
#if defined(DISPLAYTYPE)
#if (DISPLAYTYPE == TEXT_OLED12864)
int _display_type = TEXT_OLED12864;
#include "display_text.h"
TEXT_DISPLAY *mydisplay;
#endif
#if (DISPLAYTYPE == LILYGO_OLED6432)
int _display_type = LILYGO_OLED6432;
#include "display_lilygo.h"
LILYGO_DISPLAY *mydisplay;
#endif
#if (DISPLAYTYPE == GRAPHIC_OLED12864)
int _display_type = GRAPHIC_OLED12864;
#include "display_graphics.h"
GRAPHIC_DISPLAY *mydisplay;
#endif
#else
int _display_type = 0;
#endif  // #if defined(DISPLAYTYPE)


//---------------------------------------------------
// IR REMOTE
// Library  myfp2eIRremote.zip
// Optional.
//---------------------------------------------------
#if defined(ENABLE_IRREMOTE)
#include <myfp2eIRremote.h>  // use modified version.
#include <myfp2eIRrecv.h>    // unable to turn off all options.
#include <myfp2eIRutils.h>
#include "ir_remotemappings.h"
const uint16_t RECV_PIN = 15;
IRrecv *irrecv;
decode_results results;
#endif


//---------------------------------------------------
// TEMPERATURE PROBE
// Library  myDallasTemperature
// Default Configuration: Included. Disabled.
//---------------------------------------------------
#include "temp_probe.h"
TEMP_PROBE *tempprobe;


//---------------------------------------------------
// DUCKDNS [STATION ONLY]
// Library https://github.com/ayushsharma82/EasyDDNS
// Set initial values for ducknsdomain and
// duckdnstoken in defines/duckdns_defines.h
// Optional. Disabled.
//---------------------------------------------------
extern char duckdnsdomain[];
extern char duckdnstoken[];
const char *dip = "192.168.2.128";
#include "defines/duckdns_defines.h"
#if defined(ENABLE_DUCKDNS)
#include "duckdns.h"
DUCK_DNS *myDuckDNS;
#endif


//---------------------------------------------------
// FOCUSER CONTROLLER DATA
//---------------------------------------------------
// these capture compile time settings and are
// required to initialize a board correctly.
int myfp2esp32mode = CONTROLLERMODE;
// Board Settings
int BoardID = FOCUSER;
int mystepsperrev = STEPSPERREVOLUTION;
int myfixedstepmode = FIXEDSTEPMODE;

int I2CDATAPIN;
int I2CCLKPIN;

// struct _FocuserInfo _Focuser;
long ftargetPosition;     // target position
bool filesystemloaded;    // filesystem loaded
bool reboot_start;        // a reboot is starting
long rssi;                // network signal strength (STATION)
char systemuptime[12];    // ddd:hh:mm
float temp;               // the last temperature read
bool tempcomp_available;  // temperature compensation available
char Controller_IP[BUFFER16LEN];
IPAddress Controller_IPAddress;

volatile bool halt_alert;      // True to stop move
volatile bool isMoving;        // motor moving (true / false)
volatile bool timerSemaphore;  // false = move completed
volatile uint32_t stepcount;   // number of steps to go
portMUX_TYPE isMovingMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE halt_alertMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE stepcountMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE timerSemaphoreMux = portMUX_INITIALIZER_UNLOCKED;


//---------------------------------------------------
// FOCUSER CONST DATA
//---------------------------------------------------
char Project_Author[BUFFER32LEN];
char Project_Name[BUFFER32LEN];
char Project_Version[BUFFER12LEN];
char DeviceName[BUFFER12LEN];
char MDNSName[BUFFER12LEN];
char Controller_HostName[BUFFER32LEN];
String Controller_ChipModel;


//---------------------------------------------------
// COLORS WEB PAGES  /defines/pagecolors_defines.h
//---------------------------------------------------
// Cached: are loaded into runtime char []
// When changed, cache values are updated
char HeaderColor[BUFFER8LEN];
char TitleColor[BUFFER8LEN];
char SubTitleColor[BUFFER8LEN];
char TextColor[BUFFER8LEN];
char BackColor[BUFFER8LEN];
char FooterColor[BUFFER8LEN];


//---------------------------------------------------
// RUNTIME STATUS FLAGS FOR DEVICES-SERVERS
//---------------------------------------------------
// There is no pushbutton state or inout-led
// state because they are in Driverboard.
// state  = enabled or disabled.
// status = stopped or running.
// Default status is STATUS_STOPPED
bool alpacasrvr_status;
bool alpaca_discovery_status;
bool debugsrvr_status;
bool display_status;
bool duckdns_status;
bool irremote_status;
bool mngsrvr_status;
bool tcpipsrvr_status;
bool tempprobe_status;
bool websrvr_status;
bool MultiAP_state;
bool tempcomp_state;  // Temperature Compensation state

// _display_screen_status is DisplayOff or DisplayOn.
DisplayStatus _display_screen_status;


//---------------------------------------------------
// SNAPSHOTS
//---------------------------------------------------
uint32_t TimeStampAlpSrvr = 0;
uint32_t TimeStampDbgSrvr = 0;
uint32_t TimeStampMngSrvr = 0;
uint32_t TimeStampOtaSrvr = 0;
uint32_t TimeStampTCPSrvr = 0;
uint32_t TimeStampWebSrvr = 0;


//---------------------------------------------------
// 1st reboot after uploading firmware and filesystem
//---------------------------------------------------
// After uploading data files the Management and
// TCP/IP Servers are enabled and started.

// For all other options, the options are not
// enabled and not started.

// If an option is then enabled via the Management
// Server, the option state will be saved as
// enabled.

//---------------------------------------------------
// On subsequent boots
//---------------------------------------------------
// Any option that is found enabled will be
// initialised and started. If the start is
// successful then the status for that option
// will be STATUS_RUNNING.


//---------------------------------------------------
// TASK TIMER FLAGS AND MUTEX's
// Handles state machine
// and updates (display, temp probe, park, saves).
// mutex's restrict access to shared settings
//---------------------------------------------------
#include "tasktimer.h"

// TASK TIMER FLAGS
extern volatile int save_board_flag;            // save board settings
extern volatile int save_focuser_flag;          // save controller data
extern volatile int save_var_flag;              // save pos/dir settings
extern volatile int update_display_flag;        // 1 = update display
extern volatile unsigned int display_maxcount;  // display page time values
extern volatile int park_flag;                  // 1 = park focuser?
extern volatile unsigned int park_maxcount;     // park time values
extern volatile int update_temp_flag;           // 1 = read temp
extern volatile int update_duckdns_flag;        // 1 = refresh DuckDNS
extern volatile unsigned int duckdns_maxcount;

// TASK TIMER MUTEX's
extern portMUX_TYPE boardMux;        // board settings
extern portMUX_TYPE cntlrMux;        // controller settings
extern portMUX_TYPE varMux;          // position and direction
extern portMUX_TYPE displayMux;      // display settings
extern portMUX_TYPE displaytimeMux;  // display_maxcount
extern portMUX_TYPE parkMux;         // park settings
extern portMUX_TYPE tempMux;         // temperature values
extern portMUX_TYPE duckdnsMux;      // duckdns
extern portMUX_TYPE duckdnsTimeMux;  // duckdns update time


// ------------------------------------------------
// WATCH DOG TIMER
// ------------------------------------------------
#include <esp_task_wdt.h>
// WDTimeout defined in defines.h and value is 30000 mS
esp_task_wdt_config_t sqmp_wdt_config = {
  .timeout_ms = WDTimeout,
  .idle_core_mask = (1 << CONFIG_FREERTOS_NUMBER_OF_CORES) - 1,
  .trigger_panic = true,
};


// ------------------------------------------------
// CUSTOM USER CONFIGURATION FILE
// edit config_custom.h
// ------------------------------------------------
// And finally, add custom config file if defined
#if defined(INCLUDE_CUSTOMCONFIG)
#include "config_custom.h"
#endif


//---------------------------------------------------
// PARK, DISPLAY, INTERACTION
//---------------------------------------------------
// Park = false, display is on.
// Park = true,  display is off.
//
// When the motor moves, park = false and display
// turned on. When the motor stops, parktime flag
// is set to 0, task timer starts counting to 30s.
//
// When count is reached parktime flag is set to 1.
// In loop(), when parktime flag gets set to 1, then
// park state is set to -1, and display turned off
// and park set true.
//
// The "park" feature is enabled/disabled in
// the Management Server.


//---------------------------------------------------
// HELPER FUNCTIONS
// USED THROUGHOUT THIS CODE AND REFERENCED BY CLASSES
// required because the destination class might not
// exist depending on the controllerconfig.h settings.
//
// Using a help function, the class can be hidden from
// the calling request, and appropriate true/false
// returned according to if the class has been defined
// or not.
//
// (You cannot access a class that does not exist).
//---------------------------------------------------


//---------------------------------------------------
// I2C - SDA SCL pins are SET here
//---------------------------------------------------
void start_i2c(void) {
  bootmsg_print(TUC_START);
  bootmsg_println(I2Cmsg);
#if defined(INCLUDE_CUSTOMCONFIG)
  I2CDATAPIN = I2CSDA_ESP32DEV;  // defined in config_custom.h
  I2CCLKPIN = I2CSCL_ESP32DEV;   // defined in config_custom.h
#else
  // board.json file contains sda/scl pins
  // These are loaded by ControllerData when it loads the board config.
  // Its sets the values of I2CDATAPIN and I2CCLKPIN from the board data.
  // So nothing needs to be done here
  int *sdaptr = &I2CDATAPIN;
  int *sclptr = &I2CCLKPIN;
  ControllerData->get_i2cpins(sdaptr, sclptr);
#endif
  bootmsg_print(DrvBrdmsg);
  bootmsg_print(ControllerData->get_brdname());
  bootmsg_print(I2Cmsg);
  bootmsg_print(SDAmsg);
  bootmsg_print(I2CDATAPIN);
  bootmsg_print(SCLmsg);
  bootmsg_println(I2CCLKPIN);
  Wire.begin(I2CDATAPIN, I2CCLKPIN);
  delay(250);
}


//---------------------------------------------------
// DEBUG SERVER HELPERS
// method prototypes are in defines.h (as extern).
//---------------------------------------------------

//---------------------------------------------------
// print message char array
//---------------------------------------------------
void dbgsrvr_print(const char *s) {
  if (debugsrvr_status) {
    debugsrvr->print(s);
  }
}

//---------------------------------------------------
// print char
//---------------------------------------------------
void dbgsrvr_print(char c) {
  if (debugsrvr_status) {
    debugsrvr->print(c);
  }
}

//---------------------------------------------------
// print int
//---------------------------------------------------
void dbgsrvr_print(int d) {
  if (debugsrvr_status) {
    debugsrvr->print(d);
  }
}

//---------------------------------------------------
// print unsigned int
//---------------------------------------------------
void dbgsrvr_print(unsigned int d) {
  if (debugsrvr_status) {
    debugsrvr->print(d);
  }
}

//---------------------------------------------------
// print long
//---------------------------------------------------
void dbgsrvr_print(long d) {
  if (debugsrvr_status) {
    debugsrvr->print(d);
  }
}

//---------------------------------------------------
// print unsigned long
//---------------------------------------------------
void dbgsrvr_print(long unsigned d) {
  if (debugsrvr_status) {
    debugsrvr->print(d);
  }
}

//---------------------------------------------------
// print double
//---------------------------------------------------
void dbgsrvr_print(double d) {
  if (debugsrvr_status) {
    debugsrvr->print(d);
  }
}

//---------------------------------------------------
// print String
//---------------------------------------------------
void dbgsrvr_print(String s) {
  if (debugsrvr_status) {
    debugsrvr->print(s);
  }
}

//---------------------------------------------------
// print message followed by newline, char array
//---------------------------------------------------
void dbgsrvr_println(const char *s) {
  if (debugsrvr_status) {
    debugsrvr->println(s);
  }
}

//---------------------------------------------------
// print char followed by newline
//---------------------------------------------------
void dbgsrvr_println(char c) {
  if (debugsrvr_status) {
    debugsrvr->println(c);
  }
}

//---------------------------------------------------
// print int followed by newline
//---------------------------------------------------
void dbgsrvr_println(const int d) {
  if (debugsrvr_status) {
    debugsrvr->println(d);
  }
}

//---------------------------------------------------
// print long followed by newline
//---------------------------------------------------
void dbgsrvr_println(long d) {
  if (debugsrvr_status) {
    debugsrvr->println(d);
  }
}

//---------------------------------------------------
// print unsigned long followed by newline
//---------------------------------------------------
void dbgsrvr_println(long unsigned d) {
  if (debugsrvr_status) {
    debugsrvr->println(d);
  }
}

//---------------------------------------------------
// print unsigned int followed by newline
//---------------------------------------------------
void dbgsrvr_println(const unsigned int d) {
  if (debugsrvr_status) {
    debugsrvr->println(d);
  }
}

//---------------------------------------------------
// print double followed by newline
//---------------------------------------------------
void dbgsrvr_println(double d) {
  if (debugsrvr_status) {
    debugsrvr->println(d);
  }
}

//---------------------------------------------------
// print String followed by newline
//---------------------------------------------------
void dbgsrvr_println(String s) {
  if (debugsrvr_status) {
    debugsrvr->println(s);
  }
}


//---------------------------------------------------
// DISPLAY START
//---------------------------------------------------
bool display_start(void) {
  if (display_status == STATUS_RUNNING) {
    bootmsg_println(T_RUNNING);
    return true;
  }
#if defined(DISPLAYTYPE)
  // if enabled start display
  if (ControllerData->get_display_enable() == STATE_ENABLED) {
    display_status = mydisplay->start();
    // if started
    if (display_status == STATUS_RUNNING) {
      _display_screen_status = DisplayOn;
      portENTER_CRITICAL(&displayMux);
      update_display_flag = 0;
      portEXIT_CRITICAL(&displayMux);
      return true;
    } else {
      // not started
      _display_screen_status = DisplayOff;
      portENTER_CRITICAL(&displayMux);
      update_display_flag = -1;
      portEXIT_CRITICAL(&displayMux);
      return false;
    }
  }
#endif  // #if defined(DISPLAYTYPE)
  return false;
}

//---------------------------------------------------
// DISPLAY STOP
//---------------------------------------------------
void display_stop(void) {
#if defined(DISPLAYTYPE)
  if (display_status == STATUS_RUNNING) {
    mydisplay->stop();
  }
#endif  // #if defined(DISPLAYTYPE)
  portENTER_CRITICAL(&displayMux);
  update_display_flag = -1;
  portEXIT_CRITICAL(&displayMux);
  display_status = STATUS_STOPPED;
  _display_screen_status = DisplayOff;
}

//---------------------------------------------------
// DISPLAY SCROLLING: TEXT DISPLAY ONLY
//---------------------------------------------------
void display_scroll(bool scrollstate) {
  if ((display_status == STATUS_STOPPED) || (_display_screen_status == DisplayOff)) {
    return;
  }
#if defined(DISPLAYTYPE)
#if (DISPLAYTYPE == TEXT_OLED12864)
  mydisplay->scroll(scrollstate);
#endif
#endif
}

//---------------------------------------------------
// DISPLAY UPDATE PAGE
// Update page with new Position value.
// !isMoving = Position, TargetPosition.
// isMoving  = Position and Temperature.
//---------------------------------------------------
void display_update_page(long fposition) {
  if ((display_status == STATUS_STOPPED) || (_display_screen_status == DisplayOff)) {
    return;
  }
#if defined(DISPLAYTYPE)
  // display_status is running and DisplayOn
  mydisplay->update(fposition);
#endif  // #if defined(DISPLAYTYPE)
}

//---------------------------------------------------
// DISPLAY UPDATE POSITION
// update Position value when isMoving true.
//---------------------------------------------------
void display_update_position(long fposition) {
  if ((display_status == STATUS_STOPPED) || (_display_screen_status == DisplayOff)) {
    return;
  }
#if defined(DISPLAYTYPE)
  // display_status is running and DisplayOn
  // update position
  if (ControllerData->get_display_updateonmove() == STATE_ENABLED) {
    mydisplay->update_position(fposition);
  }
#endif  // #if defined(DISPLAYTYPE)
}

//---------------------------------------------------
// ECHO BOOT MESSAGES TO DISPLAY
//---------------------------------------------------
void echo_msg_to_display(const char *msg) {
  if ((display_status == STATUS_STOPPED) || (_display_screen_status == DisplayOff)) {
    return;
  }
#if defined(DISPLAYTYPE)
  // display_status is running and DisplayOn
  mydisplay->showmsg(msg);
#endif  // #if defined(DISPLAYTYPE)
}

//---------------------------------------------------
// DISPLAY OFF
// screen is cleared, no data displayed
//---------------------------------------------------
void display_off() {
#if defined(DISPLAYTYPE)
  if (display_status == STATUS_RUNNING) {
    mydisplay->clear();
    mydisplay->off();
    _display_screen_status = DisplayOff;
  }
#endif  // #if defined(DISPLAYTYPE)
  _display_screen_status = DisplayOff;
}

//---------------------------------------------------
// DISPLAY ON
// Screen can be written to.
//---------------------------------------------------
void display_on() {
#if defined(DISPLAYTYPE)
  if (ControllerData->get_display_enable() == STATE_ENABLED) {
    if (display_status == STATUS_RUNNING) {
      mydisplay->on();
      _display_screen_status = DisplayOn;
    }
  }
#endif  // #if defined(DISPLAYTYPE)
}

//---------------------------------------------------
// DISPLAY CLEAR
// helper, optional.
//---------------------------------------------------
void display_clear() {
#if defined(DISPLAYTYPE)
  if (display_status == STATUS_RUNNING) {
    mydisplay->clear();
  }
#endif  // #if defined(DISPLAYTYPE)
}

//---------------------------------------------------
// DISPLAY BRIGHTNESS
// helper, optional.
//---------------------------------------------------
void display_brightness(byte lvl) {
#if defined(DISPLAYTYPE)
#if (DISPLAYTPE == TEXT_OLED12864)
  if (display_status) {
    mydisplay->display_setbrightness(lvl);
  }
#endif  // #if (DISPLAYTPE == TEXT_OLED12864)
#endif  // #if defined(DISPLAYTYPE)
}


//---------------------------------------------------
// UPDATE INFRA RED REMOTE
// helper, optional,
// For key mappings, see ir_remotemappings.h
//---------------------------------------------------
void irremote_update(void) {
#if defined(ENABLE_IRREMOTE)
  static bool imstate;
  if (irremote_status != STATUS_RUNNING) {
    dbgsrvr_print(IRRmsg);
    dbgsrvr_println(T_STOPPED);
  } else {
    // IR is running, check IR for key's pressed
    if (irrecv->decode(&results)) {
      static long lastcode;
      if (results.value == KEY_REPEAT) {
        dbgsrvr_print("IR repeat code: ");
        dbgsrvr_println(lastcode);
      } else {
        dbgsrvr_print("IR Code: ");
        dbgsrvr_println((long)results.value);
        lastcode = results.value;
      }
      portENTER_CRITICAL(&isMovingMux);
      imstate = isMoving;
      portEXIT_CRITICAL(&isMovingMux);
      if ((imstate) && (lastcode == IR_HALT)) {
        portENTER_CRITICAL(&halt_alertMux);
        halt_alert = true;
        portEXIT_CRITICAL(&halt_alertMux);
        dbgsrvr_println(T_HALT);
      } else {
        static unsigned long position;
        position = driverboard->getposition();
        dbgsrvr_print("Position (current) = ");
        dbgsrvr_println(position);
        switch (lastcode) {
          case IR_SLOW:
            dbgsrvr_println(motor_speed[0][0]);
            ControllerData->set_motorspeed((byte)0);
            break;
          case IR_MEDIUM:
            dbgsrvr_println(motor_speed[1][0]);
            ControllerData->set_motorspeed((byte)1);
            break;
          case IR_FAST:
            dbgsrvr_println(motor_speed[2][0]);
            ControllerData->set_motorspeed((byte)2);
            break;
          case IR_IN1:
            position--;
            if (position < 0) {
              position = 0;
            }
            dbgsrvr_print("MOVE -1: ");
            dbgsrvr_println(position);
            break;
          case IR_OUT1:
            position++;
            if (position > DEFAULTMAXSTEPS) {
              position = DEFAULTMAXSTEPS;
            }
            dbgsrvr_print("MOVE +1: ");
            dbgsrvr_println(position);
            break;
          case IR_IN10:
            position -= 10;
            if (position < 0) {
              position = 0;
            }
            dbgsrvr_print("MOVE -10: " );
            dbgsrvr_println(position);
            break;
          case IR_OUT10:
            position += 10;
            if (position > DEFAULTMAXSTEPS) {
              position = DEFAULTMAXSTEPS;
            }
            dbgsrvr_print("MOVE +10: ");
            dbgsrvr_println(position);
            break;
          case IR_IN50:
            position -= 50;
            if (position < 0) {
              position = 0;
            }
            dbgsrvr_print("MOVE -50: ");
            dbgsrvr_println(position);
            break;
          case IR_OUT50:
            position += 50;
            if (position > DEFAULTMAXSTEPS) {
              position = DEFAULTMAXSTEPS;
            }
            dbgsrvr_print("MOVE +50: ");
            dbgsrvr_println(position);
            break;
          case IR_IN100:
            position -= 100;
            if (position < 0) {
              position = 0;
            }
            dbgsrvr_print("MOVE -100: ");
            dbgsrvr_println(position);
            break;
          case IR_OUT100:
            position += 100;
            if (position > DEFAULTMAXSTEPS) {
              position = DEFAULTMAXSTEPS;
            }
            dbgsrvr_print("MOVE +100: ");
            dbgsrvr_println(position);
            break;
          case IR_SETPOSZERO:
            // HOME
            position = 0;
            dbgsrvr_print("MOVE 0 (HOME): ");
            dbgsrvr_println(position);
            break;
          case IR_PRESET0:
            position = ControllerData->get_focuserpreset(0);
            dbgsrvr_print("MOVE PRESET0: ");
            dbgsrvr_println(position);
            break;
          case IR_PRESET1:
            position = ControllerData->get_focuserpreset(1);
            dbgsrvr_print("MOVE PRESET1: ");
            dbgsrvr_println(position);
            break;
          case IR_PRESET2:
            position = ControllerData->get_focuserpreset(2);
            dbgsrvr_print("MOVE PRESET2: ");
            dbgsrvr_println(position);
            break;
          case IR_PRESET3:
            position = ControllerData->get_focuserpreset(3);
            dbgsrvr_print("MOVE PRESET3: ");
            dbgsrvr_println(position);
            break;
          case IR_PRESET4:
            position = ControllerData->get_focuserpreset(4);
            dbgsrvr_print("MOVE PRESET4: ");
            dbgsrvr_println(position);
            break;
        }  // switch(lastcode)
        // check if focuser position has changed.
        if (position != driverboard->getposition()) {
          // set target position now
          ftargetPosition = position;
        }
      }
      irrecv->resume();  // Receive the next value.
    }
  }
#endif  // #if defined(ENABLE_IRREMOTE)
}


//---------------------------------------------------
// DUCKDNS START
// There is no stop()
// helper, optional.
//---------------------------------------------------
bool duckdns_start() {
#if defined(ENABLE_DUCKDNS)
  bootmsg_print(TUC_START);
  bootmsg_println(Duckmsg);

  if (duckdns_status == STATUS_RUNNING) {
    bootmsg_println(T_RUNNING);
  } else {
    // not running, check if enabled
    if (ControllerData->get_duckdns_enable() != STATE_ENABLED) {
      // not enabled
      bootmsg_println(T_DISABLED);
    } else {
      // enabled, start DUCKDNS
      duckdns_status = myDuckDNS->start();
      if (duckdns_status != STATUS_RUNNING) {
        bootmsg_println(T_ERROR);
      } else {
        bootmsg_println(T_RUNNING);
      }
    }
  }
  if (!duckdns_status) {
    portENTER_CRITICAL(&duckdnsMux);
    update_duckdns_flag = -1;
    portEXIT_CRITICAL(&duckdnsMux);
  } else {
    portENTER_CRITICAL(&duckdnsMux);
    update_duckdns_flag = 0;
    portEXIT_CRITICAL(&duckdnsMux);
  }
#endif  // #if defined(ENABLE_DUCKDNS)
  return duckdns_status;
}

//---------------------------------------------------
// DUCKDNS STOP
//---------------------------------------------------
void duckdns_stop() {
  bootmsg_print(TUC_STOP);
  bootmsg_println(Duckmsg);
#if defined(ENABLE_DUCKDNS)
  if (duckdns_status == STATUS_RUNNING) {
    myDuckDNS->stop();
  }
#endif  // #if defined(ENABLE_DUCKDNS)
  portENTER_CRITICAL(&duckdnsMux);
  update_duckdns_flag = -1;
  portEXIT_CRITICAL(&duckdnsMux);
  duckdns_status = STATUS_STOPPED;
  bootmsg_println(T_STOPPED);
}

//---------------------------------------------------
// DUCKDNS GET IP
//---------------------------------------------------
String duckdns_getip() {
#if defined(ENABLE_DUCKDNS)
  if (duckdns_status) {
    bootmsg_println("DDNS:get_ip");
    return myDuckDNS->get_ddns_ip();
  }
#endif  // #if defined(ENABLE_DUCKDNS)
  return String(dip);
}


//---------------------------------------------------
// GET WIFI SIGNAL STRENGTH, ONLY VALID IN STATION
//---------------------------------------------------
long getrssi(void) {
  return (long)WiFi.RSSI();
}


//---------------------------------------------------
// GET HEAP MEMORY SIZE
//---------------------------------------------------
unsigned long heapmsg(void) {
  return (unsigned long)ESP.getFreeHeap();
}


//---------------------------------------------------
// CALCULATE SYSTEM UPTIME
// Output,  String systemuptime dd:hh:mm (days:hours:minutes)
//---------------------------------------------------
void get_systemuptime() {
  unsigned long elapsedtime = millis();
  int systemuptime_m = int((elapsedtime / (1000 * 60)) % 60);
  int systemuptime_h = int((elapsedtime / (1000 * 60 * 60)) % 24);
  int systemuptime_d = int((elapsedtime / (1000 * 60 * 60 * 24)) % 365);
  snprintf(systemuptime, 10, "%03d:%02d:%02d", systemuptime_d, systemuptime_h, systemuptime_m);
}


//---------------------------------------------------
// TimeCheck
// Handle Delay after move only.
// All other states and times handled by task timer.
//---------------------------------------------------
byte TimeCheck(unsigned long x, unsigned long Delay) {
  unsigned long y = x + Delay;
  unsigned long z = millis();  // pick current time

  if ((x > y) && (x < z)) {
    return 0;  // overflow y
  }
  if ((x < y) && (x > z)) {
    return 1;  // overflow z
  }
  return (y < z);  // no or (z and y) overflow
}


//---------------------------------------------------
// RANGE CHECK INTEGER
//---------------------------------------------------
void RangeCheck(int *val, int low, int high) {
  if (*val < low) {
    *val = low;
  }
  if (*val > high) {
    *val = high;
  }
}

//---------------------------------------------------
// RANGE CHECK LONG
//---------------------------------------------------
void RangeCheck(long *val, long low, long high) {
  if (*val < low) {
    *val = low;
  }
  if (*val > high) {
    *val = high;
  }
}

//---------------------------------------------------
// RANGE CHECK UNSIGNED LONG
//---------------------------------------------------
void RangeCheck(unsigned long *val, unsigned long low, unsigned long high) {
  if (*val < low) {
    *val = low;
  }
  if (*val > high) {
    *val = high;
  }
}

//---------------------------------------------------
// RANGE CHECK FLOAT
//---------------------------------------------------
void RangeCheck(float *val, float low, float high) {
  if (*val < low) {
    *val = low;
  }
  if (*val > high) {
    *val = high;
  }
}

//---------------------------------------------------
// REBOOT CONTROLLER
// Time in milli-seconds
//---------------------------------------------------
void reboot_esp32(int reboot_delay, bool savenow) {
  bootmsg_println(Rebootmsg);
#if defined(DISPLAYTYPE)
  if ((display_status) && (_display_screen_status == DisplayOn)) {
    mydisplay->showmsg(Rebootmsg);
  }
#endif
  bool imstate;
  portENTER_CRITICAL(&isMovingMux);
  imstate = isMoving;
  portEXIT_CRITICAL(&isMovingMux);
  if (imstate) {
    driverboard->end_move();
  }
  // immediately save the focuser settings.
  if (savenow) {
    ControllerData->SaveNow(driverboard->getposition(), driverboard->getdirection());
  }
  // wait specified time
  delay(reboot_delay);
  ESP.restart();
}


//---------------------------------------------------
// MOVE MOTOR WITHOUT UPDATING POSITION
// only used by sethomeposition and backlash
// direction moving_in, moving_out ^ reverse direction
// ignores ledmode.
//---------------------------------------------------
void steppermotormove(byte ddir) {
  if (driverboard->get_leds_loaded()) {
    (ddir == moving_in) ? digitalWrite(ControllerData->get_brdinledpin(), 1) : digitalWrite(ControllerData->get_brdoutledpin(), 1);
  }
  driverboard->movemotor(ddir, false);
  if (driverboard->get_leds_loaded()) {
    (ddir == moving_in) ? digitalWrite(ControllerData->get_brdinledpin(), 0) : digitalWrite(ControllerData->get_brdoutledpin(), 0);
  }
}


//---------------------------------------------------
// READ WIFICONFIG SSID/PASSWORD FROM FILE
// Input:  /data/wificonfig.json
// Output: mstatus
//---------------------------------------------------
bool readwificonfig(char *xSSID, char *xPASSWORD, char *ySSID, char *yPASSWORD) {
#if defined(WIFICONFIGTYPE)
#if (WIFICONFIGTYPE == READWIFICONFIG)
  bootmsg_println(T_READWIFICONFIG);
  const String filename = "/wificonfig.json";
  String SSID_1, SSID_2;
  String PASSWORD_1, PASSWORD_2;

  // Filesystem may have failed to start
  if (!filesystemloaded) {
    bootmsg_println(T_NOTLOADED);
    return false;
  }

  if (LittleFS.exists("/wificonfig.json") == FILE_NOTFOUND) {
    bootmsg_println(T_NOTFOUND);
    return false;
  }
  // read wifi config file found
  File fn = LittleFS.open("/wificonfig.json", "r");
  if (fn) {
    String fdata = fn.readString();
    fn.close();
    //bootmsg_println("/wificonfig.json = ");
    //bootmsg_println(fdata);
    JsonDocument doc;
    DeserializationError jerror = deserializeJson(doc, fdata);
    if (!jerror) {
      // Decode JSON/Extract values
      SSID_1 = doc["mySSID"].as<const char *>();
      PASSWORD_1 = doc["myPASSWORD"].as<const char *>();
      SSID_2 = doc["mySSID_1"].as<const char *>();
      PASSWORD_2 = doc["myPASSWORD_1"].as<const char *>();
      // get first pair
      SSID_1.toCharArray(xSSID, SSID_1.length() + 1);
      PASSWORD_1.toCharArray(xPASSWORD, PASSWORD_1.length() + 1);
      // get second pair
      SSID_2.toCharArray(ySSID, SSID_2.length() + 1);
      PASSWORD_2.toCharArray(yPASSWORD, PASSWORD_2.length() + 1);
      bootmsg_println(T_OK);
      return true;
    } else {
      bootmsg_println(T_DESERIALISEERROR);
    }
  }
#endif  // #if (WIFICONFIGTYPE == READWIFICONFIG)
#endif  // #if defined(WIFICONFIGTYPE)
  return false;
}


//---------------------------------------------------
// READ MULTI-AP FROM FILE AND CONNECT
// Input:  /data/wifimulticonfig.json
// Output: connect status
//---------------------------------------------------
bool wifiMultiConnect() {
#if defined(WIFICONFIGTYPE)
#if (WIFICONFIGTYPE == MULTIAP)
  bootmsg_print(TUC_START);
  bootmsg_println(T_MULTIAP);
  const String filename = "/wifimulticonfig.json";
  if (filesystemloaded == STATE_NOTLOADED) {
    return false;
  }

  File f = LittleFS.open(filename, "r");
  if (!f) {
    bootmsg_println(T_FILENOTFOUND);
    return false;
  } else {
    bootmsg_println(T_FOUND);
    JsonDocument doc;
    DeserializationError jerror = deserializeJson(doc, f);
    f.close();
    if (jerror) {
      bootmsg_println(T_DESERIALISEERROR);
      return false;
    }

    bool ap_sta = doc["ap_sta"] | true;
    if (ap_sta) {
      bootmsg_println(softAPmsg);
      WiFi.mode(WIFI_MODE_APSTA);
      WiFi.softAP(ControllerData->get_devicename().c_str(), doc["ap_sta_psk"] | "");
    } else {
      WiFi.mode(WIFI_MODE_STA);
    }
    auto accessPoints = doc["APs"].as<JsonArray>();
    for (JsonVariant accessPoint : accessPoints) {
      bootmsg_print(FPSTR("SSID "));
      bootmsg_print(accessPoint["ssid"].as<String>());
      bootmsg_print(FPSTR("PWD  "));
      bootmsg_println(accessPoint["psk"].as<String>());
      wifiMulti.addAP(accessPoint["ssid"], accessPoint["psk"]);
    }
    auto result = wifiMulti.run();
    bootmsg_print(T_OK);
    if (result == WL_CONNECTED) {
      bootmsg_print(T_CONNECTED);
      bootmsg_println(WiFi.SSID());
    }
    return result == WL_CONNECTED || ap_sta;
  }
#endif  // #if (WIFICONFIGTYPE == MULTIAP)
#endif  // #if defined(WIFICONFIGTYPE)
  return false;
}


// ------------------------------------------------
// WIFI EVENT HANDLERS
// ------------------------------------------------

// ------------------------------------------------
// Connection Lost WIFI Event
// ------------------------------------------------
/*
void WiFiStationDisconnected(WiFiEvent_t event, WiFiEventInfo_t info) {
  bootmsg_print("E Disconnected from ");
  bootmsg_print(mySSID);
  bootmsg_print(", ");
  bootmsg_println(info.wifi_sta_disconnected.reason);
  bootmsg_println("Attempting reconnect");
  WiFi.begin(mySSID, myPASSWORD);
}
*/

//-------------------------------------------------
// INITIALISE FOCUSER SETTINGS
//-------------------------------------------------
void load_vars() {
  portENTER_CRITICAL(&isMovingMux);
  isMoving = false;
  portEXIT_CRITICAL(&isMovingMux);

  portENTER_CRITICAL(&halt_alertMux);
  halt_alert = false;
  portEXIT_CRITICAL(&halt_alertMux);

  portENTER_CRITICAL(&timerSemaphoreMux);
  timerSemaphore = false;
  portEXIT_CRITICAL(&timerSemaphoreMux);

  reboot_start = true;
  MultiAP_state = STATUS_STOPPED;

  // ALPACA SERVER
  alpacasrvr_status = STATUS_STOPPED;
  alpaca_discovery_status = STATUS_STOPPED;

  // CONTROLLER DATA
  save_focuser_flag = -1;
  save_var_flag = -1;
  save_board_flag = -1;

  // DEBUG SERVER
  debugsrvr_status = STATUS_STOPPED;

  // DISPLAY
  display_status = STATUS_STOPPED;
  _display_screen_status = DisplayOff;
  portENTER_CRITICAL(&displayMux);
  update_display_flag = -1;
  portEXIT_CRITICAL(&displayMux);

  // DUCKDNS
  duckdns_status = STATUS_STOPPED;
  update_duckdns_flag = -1;

  // IRREMOTE
  irremote_status = STATUS_STOPPED;

  // MANAGEMENT SERVER
  mngsrvr_status = STATUS_STOPPED;

  // PARK
  park_flag = -1;

  stepcount = 0;

  // TCP/IP SERVER
  tcpipsrvr_status = STATUS_STOPPED;

  // TEMPERATURE PROBE
  temp = DEFAULTTEMP;
  tempcomp_available = NOT_AVAILABLE;
  tempcomp_state = STATE_DISABLED;
  update_temp_flag = -1;
  tempprobe_status = STATUS_STOPPED;

  // WEBSERVER
  websrvr_status = STATUS_STOPPED;

  // CACHE NAMES AND COLORS
  String tmp;
  // DeviceName and MDNSName handled by ControllerData
  tmp = ControllerData->get_devicename();
  tmp.toCharArray(DeviceName, tmp.length() + 1);
  tmp = ControllerData->get_mdnsname();
  tmp.toCharArray(MDNSName, tmp.length() + 1);

  // CACHED COLORS
  tmp = ControllerData->get_titlecolor();
  tmp.toCharArray(TitleColor, tmp.length() + 1);
  tmp = ControllerData->get_subtitlecolor();
  tmp.toCharArray(SubTitleColor, tmp.length() + 1);
  tmp = ControllerData->get_headercolor();
  tmp.toCharArray(HeaderColor, tmp.length() + 1);
  tmp = ControllerData->get_textcolor();
  tmp.toCharArray(TextColor, tmp.length() + 1);
  tmp = ControllerData->get_backcolor();
  tmp.toCharArray(BackColor, tmp.length() + 1);
  tmp = ControllerData->get_footercolor();
  tmp.toCharArray(FooterColor, tmp.length() + 1);
}

//---------------------------------------------------
// void setup(void) {}
//---------------------------------------------------
void setup() {
  Serial.begin(SERIALPORTSPEED);
  delay(1000);  // do NOT change

  filesystemloaded = STATE_NOTLOADED;
  bootmsg_print(TUC_START);
  bootmsg_println("FOCUSER");

  //-------------------------------------------------
  // START CONTROLLER DATA
  //-------------------------------------------------
  bootmsg_print(TUC_START);
  bootmsg_println(CDmsg);
  ControllerData = new CONTROLLER_DATA();
  ControllerData->Start();

  //-------------------------------------------------
  // INITIALISE VARS
  // Dependancy: ControllerData
  //-------------------------------------------------
  load_vars();

  //-------------------------------------------------
  // START DRIVER BOARD
  // Dependancy: ControllerData
  //-------------------------------------------------
  // Ensure targetposition is set to focuser position
  // else after loading driverboard focuser will
  // start moving immediately.
  bootmsg_print(TUC_START);
  bootmsg_println(DrvBrdmsg);
  ftargetPosition = ControllerData->get_fposition();
  driverboard = new DRIVER_BOARD();
  driverboard->start(ftargetPosition);
  bootmsg_print("Board Name ");
  bootmsg_print(ControllerData->get_brdname());
  bootmsg_print(DrvChipmsg);
  bootmsg_println(ControllerData->get_brddrv());

  // Restore state of coilpower
  if (ControllerData->get_coilpower_enable()) {
    driverboard->enablemotor();
  } else {
    driverboard->releasemotor();
  }
  // ensure driverboard position is same as setupData.
  // set focuser position in DriverBoard.
  driverboard->setposition(ControllerData->get_fposition());

  //-------------------------------------------------
  // I2C INTERFACE START
  // Dependancy: ControllerData, DriverBoard
  //-------------------------------------------------
  // NOTE different ESP32 chips use different pins.
  // I2C pins for different esp32 chips are defined
  // in defines.h and assigned in the method
  // start_i2c();
  //-------------------------------------------------
  start_i2c();

  //-------------------------------------------------
  // DISPLAY
  // Dependancy: I2C
  //-------------------------------------------------
  // Manage via Management Server.
  // Default state: NotEnabled: Stopped.
  // Optional
  //-------------------------------------------------
#if defined(DISPLAYTYPE)
  bootmsg_print(TUC_START);
  bootmsg_print(Displaymsg);
#if (DISPLAYTYPE == TEXT_OLED12864)
  bootmsg_println(TextDisplaymsg);
  mydisplay = new TEXT_DISPLAY(OLED_ADDR, I2CDATAPIN, I2CCLKPIN);
#elif (DISPLAYTYPE == LILYGO_OLED6432)
  bootmsg_println(LilyGoDisplaymsg);
  mydisplay = new LILYGO_DISPLAY(OLED_ADDR, I2CDATAPIN, I2CCLKPIN);
#elif (DISPLAYTYPE == GRAPHIC_OLED12864)
  bootmsg_println(GraphicDisplaymsg);
  mydisplay = new GRAPHIC_DISPLAY(OLED_ADDR, I2CDATAPIN, I2CCLKPIN);
#else
  display_status = STATUS_STOPPED;
  bootmsg_println(T_ERROR);
#endif
  // Start Display
  if (mydisplay) {
    display_status = display_start();
    if (display_status == STATUS_RUNNING) {
      bootmsg_println(T_OK);
      display_clear();
      if (DISPLAYTYPE == TEXT_OLED12864) {
        // only for text display.
        display_scroll(true);
      }
      echo_msg_to_display(Bootmsg);
    } else {
      bootmsg_println(T_ERROR);
    }
  }
#else
  bootmsg_println(T_NOTDEFINED);
#endif


  //-------------------------------------------------
  // WIFI SETTINGS
  //-------------------------------------------------
  /* set max WiFi power
    WIFI_POWER_19_5dBm = 78 // 19.5dBm
    WIFI_POWER_19dBm   = 76 // 19dBm
    WIFI_POWER_18_5dBm = 74 // 18.5dBm
    WIFI_POWER_17dBm = 68   // 17dBm
    WIFI_POWER_15dBm = 60   // 15dBm
    WIFI_POWER_13dBm = 52   // 13dBm
    WIFI_POWER_11dBm = 44   // 11dBm
    WIFI_POWER_8_5dBm = 34  // 8.5dBm
    WIFI_POWER_7dBm = 28    // 7dBm
    WIFI_POWER_5dBm = 20    // 5dBm
    WIFI_POWER_2dBm = 8     // 2dBm
    WIFI_POWER_MINUS_1dBm = -4 // -1dBm
  */

  // static WiFi buffers should be faster.
  WiFi.useStaticBuffers(true);

  // supports AP and STA.
  WiFi.setTxPower(WIFI_POWER_11dBm);
  //WiFi.setTxPower(WIFI_POWER_19dBm);

  // Add EVENT HANDLER when WiFi connection is lost
  //WiFi.onEvent(WiFiStationDisconnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_DISCONNECTED);


  //-------------------------------------------------
  // ESP32 CHIP MODEL
  //-------------------------------------------------
  Controller_ChipModel = ESP.getChipModel();
  bootmsg_print(ChipModelmsg);
  bootmsg_println(Controller_ChipModel);


  //-------------------------------------------------
  // HOST NAME
  //-------------------------------------------------
  // get WiFi Hostname
  String Host_Name = String(WiFi.getHostname());
  // check if hostname needs to be set to DeviceName
#if defined(USE_DEVICENAME_AS_HOSTNAME)
  // use DeviceName as HostName
  Host_Name = ControllerData->get_devicename();
  Host_Name.toCharArray(Controller_HostName, Host_Name.length() + 1);
  WiFi.setHostname(Controller_HostName);  // Marco
#else
  // Keep original WiFi HostName
  Host_Name.toCharArray(Controller_HostName, Host_Name.length() + 1);
#endif
  bootmsg_print(ChipHostNamemsg);
  bootmsg_println(WiFi.getHostname());
  echo_msg_to_display(Controller_HostName);


  //-------------------------------------------------
  // ACCESSPOINT START
  //-------------------------------------------------
  // limit of 4 simultaneous client connections
  //-------------------------------------------------
#if defined(CONTROLLERMODE)
#if (CONTROLLERMODE == ACCESSPOINT)
  char buff[BUFFER16LEN];

  bootmsg_print(TUC_START);
  bootmsg_println(T_ACCESSPOINT);
  echo_msg_to_display(APmsg);

  WiFi.mode(WIFI_AP);
  delay(500);
  WiFi.config(ap_ip, ap_dns, ap_gateway, ap_subnet);
  delay(500);
  WiFi.softAP(myAPSSID, myAPPASSWORD);
  Controller_IPAddress = ap_ip;
  // convert Controller_IPAddress (of type IPAddress) to char[]
  sprintf(Controller_IP, "%s", Controller_IPAddress.toString().c_str());
  bootmsg_print(T_IPADDRESS);
  bootmsg_println(Controller_IP);
  echo_msg_to_display(Controller_IP);
  bootmsg_print("SubnetMask: ");
  sprintf(buff, "%s", WiFi.subnetMask().toString().c_str());
  bootmsg_println(buff);
  bootmsg_print("Gateway: ");
  sprintf(buff, "%s", WiFi.gatewayIP().toString().c_str());
  bootmsg_println(buff);
  bootmsg_print("DNS1: ");
  sprintf(buff, "%s", WiFi.dnsIP(0).toString().c_str());
  bootmsg_println(buff);
  bootmsg_print("DNS2: ");
  sprintf(buff, "%s", WiFi.dnsIP(1).toString().c_str());
  bootmsg_println(buff);
#endif  // #if (CONTROLLERMODE == ACCESSPOINT)

  //-------------------------------------------------
  // STATION START
  // as a station of an existing WiFi network.
  //-------------------------------------------------
#if (CONTROLLERMODE == STATION)
  bootmsg_print(TUC_START);
  bootmsg_println(Stationmsg);
  echo_msg_to_display(Stationmsg);

  // re-establish connection if lost.
  WiFi.setAutoReconnect(true);

  // If MultiAP has been defined (in config.h) then
  // attempt connections in wifimulticonfig.json
#if defined(WIFICONFIGTYPE)
#if (WIFICONFIGTYPE == MULTIAP)
  // MultiAP
  bootmsg_print(TUC_START);
  bootmsg_print(T_MULTIAP);
  echo_msg_to_display(T_MULTIAP);
  if (wifiMultiConnect() == false) {
    bootmsg_println(T_ERROR);
    MultiAP_state = STATUS_STOPPED;
  } else {
    MultiAP_state = STATUS_RUNNING;
    bootmsg_println(T_RUNNING);
  }
#endif  // #if (WIFICONFIGTYPE == MULTIAP)
#if (WIFICONFIGTYPE == READWIFICONFIG)
  // ReadWiFiConfig
  // THIS IS A MAJOR CHANGE FROM PREVIOUS VERSIONS
  // Only Start Station IF MultiAP_state failed
  if (MultiAP_state == STATUS_STOPPED) {
    bootmsg_print(TUC_START);
    bootmsg_print(T_READWIFICONFIG);
    echo_msg_to_display(T_READWIFICONFIG);
    readwificonfig(mySSID, myPASSWORD, mySSID_1, myPASSWORD_1);
  }
#endif  // #if (WIFICONFIGTYPE == READWIFICONFIG)
#endif  // #if defined(WIFICONFIGTYPE)

  // START STATION if MultiAP was not successful
  if (MultiAP_state == STATUS_STOPPED) {
    // If READWIFICONFIG is NOT defined
    // then the credentials are in /defines/station_defines.h
    // If READWIFICONFIG is defined
    // then the credentials are in /data/wificonfig.json
    WiFi.mode(WIFI_STA);
    // if STATIC IP then set this up before starting
    if (IPADDRESSMODE == STATICIP) {
      bootmsg_print(T_STATICIP);
      echo_msg_to_display(T_STATICIP);
      if (!WiFi.config(station_ip, station_gateway, station_subnet, station_dns1, station_dns2)) {
        bootmsg_println(T_ERROR);
      }
      delay(50);
    } else {
      bootmsg_println(T_DYNAMICIP);
      echo_msg_to_display(T_DYNAMICIP);
    }

    // attempt to connect to user's wifi
    bootmsg_print(T_ATTEMPTCONNECT);
    bootmsg_print("SSID: ");
    bootmsg_print(mySSID);
    bootmsg_print(", Password: ");
    bootmsg_println(myPASSWORD);
    echo_msg_to_display(mySSID);

    WiFi.setSleep(false);
    WiFi.begin(mySSID, myPASSWORD);
    bootmsg_print("SSID: ");
    bootmsg_print(mySSID);
    bootmsg_print(", Password: ");
    bootmsg_println(myPASSWORD);
    for (int attempts = 0; WiFi.status() != WL_CONNECTED; attempts++) {
      delay(500);
      if (attempts > 9) {
        delay(500);
        break;
      }
    }

    // Check if connected after using first set of credentials
    // If not connected try second pair of credentials
    if (WiFi.status() != WL_CONNECTED) {
      bootmsg_print("Connect to ");
      bootmsg_print(mySSID);
      bootmsg_print(" failed. Trying ");

      // Try again with 2nd set of credentials then
      // reboot after 10 failed attempts to log on.

      // Copy 2nd credentials into mySSID and myPASSWORD.
      // (see defines/station_defines.h)
      memset(mySSID, 0, 64);
      memset(myPASSWORD, 0, 64);
      memcpy(mySSID, mySSID_1, (sizeof(mySSID_1) / sizeof(mySSID_1[0])));
      memcpy(myPASSWORD, myPASSWORD_1, (sizeof(myPASSWORD_1) / sizeof(myPASSWORD_1[0])));
      bootmsg_println(T_ALTCREDENTIALS);

      // attempt to start the WiFi with 2nd set of alternative credentials
      bootmsg_print(T_ATTEMPTCONNECT);
      bootmsg_println(mySSID);
      echo_msg_to_display(mySSID);
      WiFi.begin(mySSID, myPASSWORD);
      WiFi.setSleep(false);
      delay(1000);
      for (int attempts = 0; WiFi.status() != WL_CONNECTED; attempts++) {
        delay(500);
        if (attempts > 9) {
          bootmsg_print("Connection attempt to ");
          bootmsg_print(mySSID);
          bootmsg_println(" failed, rebooting Controller");
          reboot_esp32(2000, false);
        }  // if (attempts > 9)
      }    // for (int attempts = 0; WiFi.status() != WL_CONNECTED; attempts++) {
    }      // if (WiFi.status() != WL_CONNECTED) {
  }

  Controller_IPAddress = WiFi.localIP();
  // convert Controller_IPAddress of type IPAddress to char[]
  sprintf(Controller_IP, "%s", Controller_IPAddress.toString().c_str());
  bootmsg_print(T_IPADDRESS);
  bootmsg_println(Controller_IP);
  echo_msg_to_display(WiFimsg);
#endif  // #if (CONTROLLERMODE == STATION)
#endif  // #if defined(CONTROLLERMODE)


  //-------------------------------------------------
  // SYSTEM UP TIME START
  // days:hours:minutes
  //-------------------------------------------------
  bootmsg_print(TUC_START);
  bootmsg_println(SUTmsg);
  echo_msg_to_display(SUTmsg);

  // start system time
  get_systemuptime();


  //-------------------------------------------------
  // START DEBUG SERVER
  // Included by default.
  // Default state:  NotEnabled: Stopped.
  //-------------------------------------------------
  // if Enabled Start Debug Server
  debugsrvr = new DEBUG_SERVER();
  if (ControllerData->get_debugsrvr_enable() != STATE_ENABLED) {
    bootmsg_println(T_DISABLED);
    bootmsg_println(DebgSrvrmsg);
  } else {
    bootmsg_print(TUC_START);
    bootmsg_println(DebgSrvrmsg);
    echo_msg_to_display(DebgSrvrmsg);
    debugsrvr_status = debugsrvr->start();
    if (debugsrvr_status == STATUS_STOPPED) {
      bootmsg_println(T_ERROR);
    } else {
      bootmsg_println(T_RUNNING);
    }
  }

  //-------------------------------------------------
  // SETUP IN-OUT LEDS
  // SETUP PUSHBUTTONS (active high when pressed)
  // SETUP JOYSTICKS
  // Included by default.
  // Default state:  NotEnabled: Stopped.
  //-------------------------------------------------
  // Now part of DriverBoard, and
  // initialised/enabled/stopped there.


  //-------------------------------------------------
  // SETUP INFRA-RED REMOTE
  // Optional
  //-------------------------------------------------
  irremote_status = STATUS_STOPPED;
#if defined(ENABLE_IRREMOTE)
  bootmsg_print(TUC_START);
  bootmsg_println(IRRmsg);
  echo_msg_to_display(IRRmsg);

  const uint16_t irpin = (const uint16_t)ControllerData->get_brdirpin();
  bootmsg_print(TUC_START);
  bootmsg_println(IRRmsg);
  // check if board config allows irremoter
  if (irpin != -1) {
    irrecv = new IRrecv(irpin);
    // Start IR,
    irrecv->enableIRIn();
    irremote_status = STATUS_RUNNING;
    bootmsg_println(T_RUNNING);
  } else {
    bootmsg_println(T_NOTSUPPORTED);
    irremote_status = STATUS_STOPPED;
  }
#else
  bootmsg_print(T_DISABLED);
  bootmsg_println(IRRmsg);
#endif  // #if defined(ENABLE_IRREMOTE)

//-------------------------------------------------
// SETUP DUCKDNS
// Dependancy: WiFi has to be up and running
// before starting service.
// Optional, use helper function.
// Default state:  NotEnabled: Stopped.
//-------------------------------------------------
#if defined(ENABLE_DUCKDNS)
  echo_msg_to_display(Duckmsg);
  myDuckDNS = new DUCK_DNS();
  // check if duckdns is started at boot time.
  if (ControllerData->get_duckdns_enable() == STATE_DISABLED) {
    bootmsg_println(T_DISABLED);
    duckdns_status = STATUS_STOPPED;
    portENTER_CRITICAL(&duckdnsMux);
    update_duckdns_flag = -1;
    portEXIT_CRITICAL(&duckdnsMux);
  } else {
    // STATE_ENABLED
    bootmsg_println(T_ENABLED);
    duckdns_status = duckdns_start();
    portENTER_CRITICAL(&duckdnsMux);
    update_duckdns_flag = 0;
    portEXIT_CRITICAL(&duckdnsMux);
  }
  if (duckdns_status == STATUS_STOPPED) {
    bootmsg_println(T_STOPPED);
  } else {
    bootmsg_println(T_RUNNING);
  }
#endif  // #if defined(ENABLE_DUCKDNS)


  //-------------------------------------------------
  // SETUP TEMPERATURE PROBE
  // Included by default.
  // Manage via Management Server.
  // Default state:  NotEnabled: Stopped.
  //-------------------------------------------------
  bootmsg_print(TUC_START);
  bootmsg_println(Tempmsg);
  echo_msg_to_display(Tempmsg);

  tempprobe = new TEMP_PROBE(ControllerData->get_brdtemppin());
  if (tempprobe->init() == false) {
    bootmsg_println(T_NOTINIT);
  } else {
    // is probe enabled
    if (ControllerData->get_tempprobe_enable() != STATE_ENABLED) {
      bootmsg_println(T_DISABLED);
    } else {
      // temp probe is enabled
      bootmsg_println(T_ENABLED);
      tempprobe_status = tempprobe->start();
      if (!tempprobe_status) {
        bootmsg_println("TEMP COMP AVAILABLE: FALSE");
        tempcomp_available = false;
        bootmsg_println(T_ERROR);
      } else {
        bootmsg_println(T_RUNNING);
        update_temp_flag = 0;
        temp = tempprobe->read();
        if (ControllerData->get_tempcomp_onload()) {
          tempcomp_state = STATUS_RUNNING;
          tempcomp_available = true;
        }
      }
    }
  }


  //-------------------------------------------------
  // ALPACA SERVER START
  // Dependancy: WiFi must be running before
  // starting server.
  // Manage via Management Server.
  // Default state:  NotEnabled: Stopped.
  //-------------------------------------------------
  alpacasrvr = new ALPACA_SERVER();
  // check if alpava server is to be started
  // at boot time
  if (ControllerData->get_alpacasrvr_enable() == STATE_ENABLED) {
    bootmsg_print(TUC_START);
    bootmsg_println(AlpacaSrvrmsg);
    echo_msg_to_display(AlpacaSrvrmsg);
    alpacasrvr_status = alpacasrvr->start();
    if (alpacasrvr_status == STATUS_STOPPED) {
      bootmsg_println(T_ERROR);
    } else {
      bootmsg_println(T_RUNNING);
    }
  }


  //-------------------------------------------------
  // MANAGEMENT SERVER START
  // Dependancy: WiFi has to be up and running
  // before starting.
  // Default state:  Enabled: Started.
  //-------------------------------------------------
  mngsrvr = new MANAGEMENT_SERVER();
  // check if management server is to be started at boot time
  if (ControllerData->get_mngsrvr_enable() == STATE_ENABLED) {
    bootmsg_print(TUC_START);
    bootmsg_println(MngSrvrmsg);
    echo_msg_to_display(MngSrvrmsg);
    mngsrvr_status = mngsrvr->start();
    if (mngsrvr_status == STATUS_STOPPED) {
      bootmsg_println(T_ERROR);
    } else {
      bootmsg_println(T_RUNNING);
    }
  }


  //-------------------------------------------------
  // TCP/IP SERVER START
  // Dependancy: WiFi has to be up and running
  // before starting TCP/IP server.
  // Default state:  Enabled: Started.
  //-------------------------------------------------
  tcpipsrvr = new TCPIP_SERVER();
  // check if tcpip server is to be started
  // at boot time.
  if (ControllerData->get_tcpipsrvr_enable() == STATE_ENABLED) {
    bootmsg_print(TUC_START);
    bootmsg_println(TCPSrvrmsg);
    echo_msg_to_display(TCPSrvrmsg);
    tcpipsrvr_status = tcpipsrvr->start();
    if (tcpipsrvr_status == STATUS_STOPPED) {
      bootmsg_println(T_ERROR);
    } else {
      bootmsg_println(T_RUNNING);
    }
  }

  //-------------------------------------------------
  // WEB SERVER START
  // Dependancy: WiFi has to be up and running
  // before starting Web Server.
  // Default state:  NotEnabled: Stopped.
  //-------------------------------------------------
  websrvr = new WEB_SERVER();
  // check if web server is to be started
  // at boot time.
  if (ControllerData->get_websrvr_enable() == STATE_ENABLED) {
    bootmsg_print(TUC_START);
    bootmsg_println(WebSrvrmsg);
    echo_msg_to_display(WebSrvrmsg);
    websrvr_status = websrvr->start();
    if (!websrvr_status) {
      bootmsg_println(T_ERROR);
    } else {
#if defined(ENABLE_MDNS)
      // name.local
      bootmsg_print(TUC_START);
      bootmsg_print(T_MDNS);
      bootmsg_println(ControllerData->get_mdnsname());
      echo_msg_to_display(MDNSmsg);
      if (!MDNS.begin(ControllerData->get_mdnsname())) {
        bootmsg_println(T_ERROR);
        while (1) {
          delay(1000);
        }
      }
      MDNS.addService("http", "tcp", 80);
#endif  // #if defined(ENABLE_MDNS)
    }
  }

  //-------------------------------------------------
  // TASK TIMER START
  // Should be the last to start.
  //-------------------------------------------------
  bootmsg_print(TUC_START);
  bootmsg_println(TskTmrmsg);
  echo_msg_to_display(TskTmrmsg);

  if (!init_task_timer()) {
    bootmsg_println(T_NOTINIT);
  } else {
    bootmsg_println(T_OK);
  }

  // Try to prevent WiFi power save mode.
  WiFi.setSleep(false);

  reboot_start = false;

  // change v321. Display is set running at
  // start of setup() to show startup progress.
  if (display_status == STATUS_RUNNING) {
    portENTER_CRITICAL(&displayMux);
    update_display_flag = 0;
    portEXIT_CRITICAL(&displayMux);
  }
  bootmsg_println(Readymsg);
  echo_msg_to_display(Readymsg);
  if (display_status == STATUS_RUNNING) {
    //display_clear();
    display_scroll(false);  // text display only.
  }
}


//---------------------------------------------------
// HANDLE ALL DEVICE CHECKS AND UPDATES
// void check_options();
//---------------------------------------------------
void check_options() {
  static Option_States OptionState = Option_pushbtn_joystick;
  static int o_mux;  // mutex for option states.
  static uint8_t updatecount = 0;
  static bool imstate;

  // Option state engine
  switch (OptionState) {
    case Option_pushbtn_joystick:
      //bootmsg_println("Trigger Joystick");
      // these are mutually exclusive, so use if else.
      if (driverboard->get_pushbuttons_loaded()) {
        driverboard->update_pushbuttons();
      } else if (driverboard->get_joystick1_loaded()) {
        driverboard->update_joystick1();
      } else if (driverboard->get_joystick2_loaded()) {
        driverboard->update_joystick2();
      }
      OptionState = Option_IRRemote;
      break;

    case Option_IRRemote:
#if defined(ENABLE_IRREMOTE)
      if (irremote_status) {
        irremote_update();
      }
#endif
      OptionState = Option_Display;
      break;

    case Option_Display:
      // refresh/update display page.
#if defined(DISPLAYTYPE)
      if ((display_status) && (_display_screen_status == DisplayOn)) {
        portENTER_CRITICAL(&displayMux);
        o_mux = update_display_flag;
        portEXIT_CRITICAL(&displayMux);
        if (o_mux == 1) {
          //bootmsg_println("Trigger Display");
          portENTER_CRITICAL(&displayMux);
          update_display_flag = 0;
          portEXIT_CRITICAL(&displayMux);

          portENTER_CRITICAL(&isMovingMux);
          imstate = isMoving;
          portEXIT_CRITICAL(&isMovingMux);
          if (imstate) {
            // update position.
            display_update_position(driverboard->getposition());
          } else {
            // update entire display page.
            display_update_page(driverboard->getposition());
          }
        }
      }
#endif
      OptionState = Option_Temperature;
      break;

    case Option_Temperature:
      if (tempprobe_status == STATUS_RUNNING) {
        portENTER_CRITICAL(&tempMux);
        o_mux = update_temp_flag;
        portEXIT_CRITICAL(&tempMux);
        if (o_mux == 1) {
          //bootmsg_println("Trigger Temp probe");
          portENTER_CRITICAL(&tempMux);
          update_temp_flag = 0;
          portEXIT_CRITICAL(&tempMux);
          // read temp AND check Temperature Compensation.
          temp = tempprobe->update();
        }
      }
      OptionState = Option_Duckdns;
      break;

    case Option_Duckdns:
#if defined(ENABLE_DUCKDNS)
      if (duckdns_status == STATUS_RUNNING) {
        portENTER_CRITICAL(&duckdnsMux);
        o_mux = update_duckdns_flag;
        portEXIT_CRITICAL(&duckdnsMux);
        if (o_mux == 1) {
          //bootmsg_println("Trigger DuckDNS");
          portENTER_CRITICAL(&duckdnsMux);
          update_duckdns_flag = 0;
          portEXIT_CRITICAL(&duckdnsMux);
          myDuckDNS->updatenow();
        }
      }
#endif
      OptionState = Option_pushbtn_joystick;
      break;

    default:
      OptionState = Option_pushbtn_joystick;
      break;
  }
}

void loop() {
  static Focuser_States FocuserState = State_Idle;
  static uint32_t backlash_count = 0;
  static bool DirOfTravel = (bool)ControllerData->get_focuserdirection();
  static bool Parked = true;
  static uint32_t TimeStampdelayaftermove = 0;
  static bool tms = false;
  static uint32_t steps = 0;
  static uint32_t damcounter = 0;
  static int t_mux;
  static int stepstaken = 0;
  static bool hpswstate = false;
  static int pgtime = 2;

  static uint32_t Snapshot1;
  static uint32_t Snapshot2;

  // handle all the server loop checks for new clients
  // or existing client requests

  // Check if connected
#if defined(CONTROLLERMODE)
#if (CONTROLLERMODE == STATION)
  if (WiFi.status() != WL_CONNECTED) {
    dbgsrvr_println("E WiFi is not connected");
    WiFi.begin(mySSID, myPASSWORD);
  } else {
    //dbgsrvr_println("WiFi is connected");
  }
#endif
#endif

  // check ALPACA server
  if (alpacasrvr_status == STATUS_RUNNING) {
    Snapshot1 = millis();
    alpacasrvr->loop();
    Snapshot2 = millis();
    if ((Snapshot2 - Snapshot1) > TimeStampAlpSrvr) {
      // keep track of largest.
      TimeStampAlpSrvr = Snapshot2 - Snapshot1;
      dbgsrvr_print("alpsrvr: timestamp: ");
      dbgsrvr_println(TimeStampAlpSrvr);
    }
  }

  // Check Debug Server
  if (debugsrvr_status == STATUS_RUNNING) {
    Snapshot1 = millis();
    debugsrvr->check_client();
    Snapshot2 = millis();
    if ((Snapshot2 - Snapshot1) > TimeStampDbgSrvr) {
      // keep track of largest.
      TimeStampDbgSrvr = Snapshot2 - Snapshot1;
      dbgsrvr_print("dbgsrvr: timestamp: ");
      dbgsrvr_println(TimeStampDbgSrvr);
    }
  }  

  // Check Management Server
  if (mngsrvr_status == STATUS_RUNNING) {
    Snapshot1 = millis();
    mngsrvr->loop(Parked);
    Snapshot2 = millis();
    if ((Snapshot2 - Snapshot1) > TimeStampMngSrvr) {
      // keep track of largest.
      TimeStampMngSrvr = Snapshot2 - Snapshot1;
      dbgsrvr_print("mngsrvr: timestamp: ");
      dbgsrvr_println(TimeStampMngSrvr);
    }
  }

  // Check TCP/IP Server
  if (tcpipsrvr_status == STATUS_RUNNING) {
    Snapshot1 = millis();
    tcpipsrvr->loop(Parked);
    Snapshot2 = millis();
    if ((Snapshot2 - Snapshot1) > TimeStampTCPSrvr) {
      // keep track of largest.
      TimeStampTCPSrvr = Snapshot2 - Snapshot1;
      dbgsrvr_print("tcpsrvr: timestamp: ");
      dbgsrvr_println(TimeStampTCPSrvr);
    }
  }

  // Check Web Server
  if (websrvr_status == STATUS_RUNNING) {
    Snapshot1 = millis();
    websrvr->loop(Parked);
    Snapshot2 = millis();
    if ((Snapshot2 - Snapshot1) > TimeStampWebSrvr) {
      // keep track of largest.
      TimeStampWebSrvr = Snapshot2 - Snapshot1;
      dbgsrvr_print("websrvr: timestamp: ");
      dbgsrvr_println(TimeStampWebSrvr);
    }
  }

#if defined(ENABLE_MDNS)
  // MDNS.update();
  // esp32 core does not have an update method
#endif

  // lower priority tasks run less frequently (round-robin).
  check_options();

  // Focuser state engine.
  switch (FocuserState) {
    case State_Idle:
      if (driverboard->getposition() != ftargetPosition) {
        // prepare to move focuser.
        if (ControllerData->get_park_enable()) {
          dbgsrvr_println("State_Idle: Move request: Parked=false");
          Parked = false;
        }
        _display_screen_status = DisplayOn;
        portENTER_CRITICAL(&isMovingMux);
        isMoving = true;
        portEXIT_CRITICAL(&isMovingMux);
        driverboard->enablemotor();
        FocuserState = State_InitMove;
        dbgsrvr_println("State_Idle >> State_InitMove");
      } else {
        portENTER_CRITICAL(&isMovingMux);
        isMoving = false;
        portEXIT_CRITICAL(&isMovingMux);
        // save_board_flag, save_focuser_flag, save_var_flag
        if (ControllerData->SaveConfiguration(driverboard->getposition(), DirOfTravel)) {
          dbgsrvr_println("config saved");
        }

        // park_flag - display and park
        portENTER_CRITICAL(&parkMux);
        t_mux = park_flag;
        portEXIT_CRITICAL(&parkMux);
        if (t_mux == 1) {
          //dbgsrvr_println("Trigger Park");
          portENTER_CRITICAL(&parkMux);
          park_flag = -1;
          portEXIT_CRITICAL(&parkMux);

          // Park state
          if (ControllerData->get_park_enable()) {
            Parked = true;
            //dbgsrvr_println("Trigger DisplayOff");
            dbgsrvr_println(T_PARKED);
            dbgsrvr_println("display off");
            display_clear();
            _display_screen_status = DisplayOff;
          }
        }
      }
      break;

    case State_InitMove:
      dbgsrvr_println("State_InitMove");
      portENTER_CRITICAL(&isMovingMux);
      isMoving = true;
      portEXIT_CRITICAL(&isMovingMux);
      backlash_count = 0;

      // Override display update time when focuser is moving
      // Change display_maxcount
      portENTER_CRITICAL(&displaytimeMux);
      display_maxcount = pgtime * 10;
      portEXIT_CRITICAL(&displaytimeMux);

      DirOfTravel = (ftargetPosition > driverboard->getposition()) ? moving_out : moving_in;
      driverboard->enablemotor();
      if (ControllerData->get_focuserdirection() != DirOfTravel) {
        ControllerData->set_focuserdirection(DirOfTravel);
        // move is in opposite direction?
        if (DirOfTravel == moving_in) {
          // Check for backlash-in enabled.
          if (ControllerData->get_backlash_in_enable()) {
            // Get backlash in steps.
            backlash_count = ControllerData->get_backlashsteps_in();
          }
        } else {
          // Check for backlash-out enabled.
          if (ControllerData->get_backlash_out_enable()) {
            // Get backlash out steps.
            backlash_count = ControllerData->get_backlashsteps_out();
          }
        }  // if ( DirOfTravel == moving_in)

        // Check for graphics display, screen output is different
        if (_display_type == GRAPHIC_OLED12864) {
          // Holgers code: This is for a graphics display
          if (DirOfTravel != moving_main && backlash_count) {
            uint32_t sm = ControllerData->get_brdstepmode();
            uint32_t bl = backlash_count * sm;
            dbgsrvr_print("backlash steps ");
            dbgsrvr_println(bl);

            if (DirOfTravel == moving_out) {
              // Trip to tuning point should be a
              // fullstep position
              backlash_count = bl + sm - ((ftargetPosition + bl) % sm);
            } else {
              // Trip to tuning point should be a
              // fullstep position
              backlash_count = bl + sm + ((ftargetPosition - bl) % sm);
            }
            dbgsrvr_println("bl count ");
            dbgsrvr_println(backlash_count);
          }  // if (DirOfTravel != moving_main && backlash_count)
        }    // if ( _display_type == Type_Graphic )
      }      // if (ControllerData->get_focuserdirection() != DirOfTravel)

      // calculate number of steps to move.
      // if targetpos > currentpos then
      //    steps = targetpos - currentpos
      // if targetpos < currentpos then
      //    steps = currentpos - targetpos

      portENTER_CRITICAL(&stepcountMux);
      steps = (ftargetPosition > driverboard->getposition()) ? ftargetPosition - driverboard->getposition() : driverboard->getposition() - ftargetPosition;
      portEXIT_CRITICAL(&stepcountMux);

      // Error - cannot combine backlash steps to
      // steps because that alters position.
      // Backlash move SHOULD NOT alter focuser
      // position as focuser is not actually moving.
      // backlash is taking up the slack in the s
      // tepper motor/focuser mechanism, so
      // position is not actually changing.
      if (backlash_count != 0) {
        FocuserState = State_Backlash;
        dbgsrvr_println("State_InitMove >> State_Backlash");
      } else {
        // if target pos > current pos then
        //     steps = target pos - current pos
        // if target pos < current pos then
        //     steps = current pos - target pos
        dbgsrvr_print("steps to move ");
        dbgsrvr_println(steps);
        dbgsrvr_print("bl steps to move ");
        dbgsrvr_println(steps);

        driverboard->initmove(DirOfTravel, steps);
        FocuserState = State_Moving;
        dbgsrvr_println("State_InitMove >> State_Moving");
      }
      break;

    case State_Backlash:
      // does NOT use a move timer
      while (backlash_count != 0) {
        // take 1 step and do not adjust position
        steppermotormove(DirOfTravel);
        // ensure delay between steps
        delayMicroseconds(ControllerData->get_brdmsdelay());
        backlash_count--;

        // is it HPSW? hpsw_alert() returns true
        if (driverboard->hpsw_alert()) {
          // check of hp switch returned CLOSED state
          dbgsrvr_println("State_Backlash: hpsw_alert=true");
          backlash_count = 0;
          // set position 0
          ftargetPosition = 0;
          driverboard->setposition(0);
          ControllerData->set_fposition(0);
          // handle hpsw, physical or Stall Guard?
#if defined(USE_STALL_GUARD)
          // focuser is at home position, no need to handle set position
          TimeStampdelayaftermove = millis();
          dbgsrvr_println("State_Backlash >> State_DelayAfterMove");
          FocuserState = State_DelayAfterMove;
#else
          // not stall guard, must be a physical switch
          // so jump to set home position
          dbgsrvr_println("State_Backlash >> State_SetHomePosition");
          FocuserState = State_SetHomePosition;
#endif
          break;
        }  // if (driverboard->hpsw_alert()) {

        // is it a HALT? #27, sets halt_alert True
        // if yes, abort rest of BL move
        portENTER_CRITICAL(&halt_alertMux);
        tms = halt_alert;
        portEXIT_CRITICAL(&halt_alertMux);
        if (tms) {
          // this is a HALT
          dbgsrvr_println("State_Backlash: halt_alert=true");
          portENTER_CRITICAL(&halt_alertMux);
          halt_alert = false;
          portEXIT_CRITICAL(&halt_alertMux);
          backlash_count = 0;
          ftargetPosition = driverboard->getposition();
          TimeStampdelayaftermove = millis();
          dbgsrvr_println("State_Backlash >> State_DelayAfterMove");
          FocuserState = State_DelayAfterMove;
          break;
        }  // if (tms) { halt_alert, case 27:
      }    // while (backlash_count != 0) {
      // backlash count is 0, now do the requested move
      dbgsrvr_println("BL done");
      dbgsrvr_println("State_Backlash >> State_Moving");
      driverboard->initmove(DirOfTravel, steps);
      FocuserState = State_Moving;
      break;

    case State_Moving:
      portENTER_CRITICAL(&timerSemaphoreMux);
      tms = timerSemaphore;
      portEXIT_CRITICAL(&timerSemaphoreMux);
      if (tms) {
        dbgsrvr_println("State_Moving: timerSemaphore True");
        // Move completed
        dbgsrvr_println("State_Moving: DONE");
        // Disable interrupt timer that moves motor
        driverboard->end_move();

        // Cannot use task timer for delayaftermove,
        // as delayaftermove can be less than 100ms
        // (1 timeslice)

        // Use timestamp instead
        TimeStampdelayaftermove = millis();
        FocuserState = State_DelayAfterMove;
        dbgsrvr_println("State_Moving >> State_DelayAfterMove");
      } else {
        // Still moving - timer semaphore is false
        // Check for halt_alert which is set by
        // tcpip_server or web_server
        portENTER_CRITICAL(&halt_alertMux);
        tms = halt_alert;
        portEXIT_CRITICAL(&halt_alertMux);
        if (tms) {
          dbgsrvr_println("State_Moving: halt_alert true");
          // Disable move timer that moves motor
          driverboard->end_move();
          // Check for position < 0
          if (driverboard->getposition() < 0) {
            driverboard->setposition(0);
          }
          ftargetPosition = driverboard->getposition();
          ControllerData->set_fposition(driverboard->getposition());
          portENTER_CRITICAL(&halt_alertMux);
          halt_alert = false;
          portEXIT_CRITICAL(&halt_alertMux);

          // driverboard updates position on every move
          // handle delayaftermove using TimeCheck
          TimeStampdelayaftermove = millis();
          FocuserState = State_DelayAfterMove;
          dbgsrvr_println("State_Moving >> State_DelayAfterMove");
        }  // if ( halt_alert )

        // check for home position switch
        if (driverboard->hpsw_alert()) {
          // hpsw is activated
          dbgsrvr_println("State_Moving: hpsw alert");
          // disable interrupt timer that moves motor
          driverboard->end_move();
          ftargetPosition = 0;
          driverboard->setposition(0);
          ControllerData->set_fposition(0);
          // TMC2209 boards
          if ((BoardID == PRO2ESP32TMC2209)
              || (BoardID == PRO2ESP32TMC2209P)
              || (BoardID == PRO2ESP32TMC2209)
              || (BoardID == PRO2ESP32TMC2209LGTM)
              || (BoardID == PRO2ESP32TMC2209XIAOC3)) {
#if defined(USE_STALL_GUARD)
            // focuser is at home position
            TimeStampdelayaftermove = millis();
            FocuserState = State_DelayAfterMove;
            dbgsrvr_println("State_Moving >> State_DelayAfterMove");
#else
            // not stall guard, must be a physical switch
            // so jump to set home position
            FocuserState = State_SetHomePosition;
            dbgsrvr_println("State_Moving >> State_SetHomePosition");
#endif  // #if defined(USE_STALL_GUARD)
          } else {
            // not a tmc2209 board
            FocuserState = State_SetHomePosition;
            dbgsrvr_println("State_Moving >> State_SetHomePosition");
          }
        }  // if (driverboard->hpsw_alert() )

        // check for < 0
        if (driverboard->getposition() < 0) {
          portENTER_CRITICAL(&halt_alertMux);
          halt_alert = true;
          portEXIT_CRITICAL(&halt_alertMux);
        }
      }
      break;

    case State_SetHomePosition:
      // move out till home position switch opens
      if (ControllerData->get_hpswitch_enable() == STATE_ENABLED) {
        // HOME POSITION SWITCH IS CLOSED
        // Step out till switch opens then set position = 0

        // Count number of steps to prevent going too far
        stepstaken = 0;
        // We were going in, now we need to reverse and go out
        DirOfTravel = !DirOfTravel;
        // We got here because switch was closed
        hpswstate = HPSWCLOSED;
        // while hpsw = closed = true = 1
        while (hpswstate == HPSWCLOSED) {
          // take 1 step
          if (ControllerData->get_reverse_enable() == STATE_DISABLED) {
            steppermotormove(DirOfTravel);
          } else {
            steppermotormove(!DirOfTravel);
          }
          delayMicroseconds(ControllerData->get_brdmsdelay());
          stepstaken++;
          // prevent an endless loop if the hpsw is not connected or is faulty
          if (stepstaken > HOMESTEPS) {
            hpswstate = HPSWOPEN;
          } else {
            // hpsw_alert returns true if closed, false = open
            hpswstate = driverboard->hpsw_alert();
          }
        }
        ftargetPosition = 0;
        driverboard->setposition(0);
        ControllerData->set_fposition(0);
        // set direction of last move
        ControllerData->set_focuserdirection(DirOfTravel);

      }  // if( ControllerData->get_homepositionswitch() == STATE_ENABLED)
      TimeStampdelayaftermove = millis();
      FocuserState = State_DelayAfterMove;
      dbgsrvr_println("State_SetHomePosition >> State_DelayAfterMove");
      break;

    case State_DelayAfterMove:
      if (ControllerData->get_delayaftermove_enable() == STATE_ENABLED) {
        if (TimeCheck(TimeStampdelayaftermove, ControllerData->get_delayaftermove_time())) {
          damcounter = 0;
          dbgsrvr_println("State_DelayAfterMove >> State_EndMove");
          FocuserState = State_EndMove;
        }
        // keep looping around till timecheck for
        // delayaftermove succeeds
        // BUT
        // ensure there is a way to exit state
        // if delayaftermove fails to timeout a
        // loop cycle is 1-4ms
        damcounter++;
        if (damcounter > 255) {
          damcounter = 0;
          FocuserState = State_EndMove;
          dbgsrvr_println("State_DelayAfterMove >> State_EndMove");
        }
      } else {
        // delay after move is disabled, so
        // go to next focuser state
        dbgsrvr_println("State_DelayAfterMove >> State_EndMove");
        FocuserState = State_EndMove;
      }
      break;

    case State_EndMove:
      portENTER_CRITICAL(&isMovingMux);
      isMoving = false;
      portEXIT_CRITICAL(&isMovingMux);
      portENTER_CRITICAL(&halt_alertMux);
      halt_alert = false;
      portEXIT_CRITICAL(&halt_alertMux);
      bootmsg_println("State_EndMove");
      // restore display update time
      pgtime = ControllerData->get_display_pagetime();
      // update display_maxcount
      portENTER_CRITICAL(&displaytimeMux);
      display_maxcount = pgtime * 10;
      portEXIT_CRITICAL(&displaytimeMux);
      // start timer for park, display off
      if (ControllerData->get_park_enable() == STATE_ENABLED) {
        dbgsrvr_println("Set park_flag 0");
        portENTER_CRITICAL(&parkMux);
        park_flag = 0;
        portEXIT_CRITICAL(&parkMux);
      }

      // end of move, check and disable coil power if required
      if (ControllerData->get_coilpower_enable() == STATE_DISABLED) {
        dbgsrvr_println("Disable Coil Power");
        driverboard->releasemotor();
      }
      dbgsrvr_println("State_EndMove >> State_Idle");
      FocuserState = State_Idle;
      break;

    default:
      FocuserState = State_Idle;
      dbgsrvr_println("Error: Default: >> State_Idle");
      break;
  }
}  // end Loop()

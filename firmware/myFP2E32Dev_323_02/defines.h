
//---------------------------------------------------
// myFP2E32Dev GENERAL DEFINITIONS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// defines.h
//---------------------------------------------------

#ifndef _defines_h
#define _defines_h

#include <Arduino.h>


//----------------------------------------------------
// DO NOT CHANGE
// DO NOT CHANGE
//----------------------------------------------------


//----------------------------------------------------
// DEBUGGING
// CAUTION: DO NOT ENABLE DEBUGGING INFORMATION
//----------------------------------------------------
// Remove comment to enable boot-up messages to be 
// written to Serial port
#define BOOT_PRINT 1

#ifdef BOOT_PRINT
#define bootmsg_print(...) Serial.print(__VA_ARGS__)
#define bootmsg_println(...) Serial.println(__VA_ARGS__)
#else
#define bootmsg_print(...)
#define bootmsg_println(...)
#endif


//----------------------------------------------------
// DEBUG SERVER IS PART OF DEFAULT CONFIG
//----------------------------------------------------
extern void dbgsrvr_print(const char *);
extern void dbgsrvr_print(char);
extern void dbgsrvr_print(int);
extern void dbgsrvr_print(unsigned int);
extern void dbgsrvr_print(long);
extern void dbgsrvr_print(unsigned long);
extern void dbgsrvr_print(double);
extern void dbgsrvr_print(String);
extern void dbgsrvr_println(const char *);
extern void dbgsrvr_println(char);
extern void dbgsrvr_println(const int);
extern void dbgsrvr_println(unsigned int);
extern void dbgsrvr_println(long);
extern void dbgsrvr_println(unsigned long);
extern void dbgsrvr_println(double);
extern void dbgsrvr_println(String);


//----------------------------------------------------
// METHOD FOR CHECKING RANGE OF VARAIABLES/SETTINGS
//----------------------------------------------------
extern void RangeCheck(int *, int, int);
extern void RangeCheck(long *, long, long);
extern void RangeCheck(unsigned long *, unsigned long, unsigned long);
extern void RangeCheck(float *, float, float);


//----------------------------------------------------
// DEFINITIONS: DO NOT CHANGE
//----------------------------------------------------
// Focuser State Machine
// High Priority tasks
enum Focuser_States { State_Idle,
                      State_InitMove,
                      State_Backlash,
                      State_Moving,
                      State_FinishedMove,
                      State_SetHomePosition,
                      State_DelayAfterMove,
                      State_EndMove
};

// Option State Machine
// Low Priority tasks
enum Option_States { Option_pushbtn_joystick,
                     Option_IRRemote,
                     Option_Display,
                     Option_Temperature,
                     Option_Duckdns
};

enum DisplayStatus { DisplayOff,
                     DisplayOn
};

// these are available as file.xbm files, such as
// boot.xbm, duck.xbm, halt.xbm etc
// and work with Graphics and LilyGo displays.
enum DisplayIcon { iboot = 0,
                   iduck,
                   ihalt,
                   imotor0,
                   imotor1,
                   ireboot,
                   istop,
                   itemp,
                   iwifi
};

// Options for TMC2209 boards
enum tmc2209stallguard { Use_Stallguard,
                         Use_Physical_Switch,
                         Use_None
};

// LOOKUP TABLE DRIVERS (ID, NAME)
struct Drivers {
  const int id;
  const char *name;
};

// LOOKUP TABLE BOARD (ID, NAME)
struct Boards {
  const int id;
  const char *name;
};

// controller modes
#define ACCESSPOINT 1
#define STATION 2
//#define LOCALSERIAL 3

// STATIC/DYNAMIC CONTROLLER TCP/IP ADDRESS
// Only valid for STATIONMODE
#define DYNAMICIP 1
#define STATICIP 2

// WIFI CONFIG TYPES
#define READWIFICONFIG 1
#define MULTIAP 2

// BUFFERS
#define BUFFER8LEN 8
#define BUFFER12LEN 12
#define BUFFER16LEN 16  // 000.000.000.000
#define BUFFER32LEN 32
#define BUFFER40LEN 40
#define BUFFER48LEN 48
#define BUFFER64LEN 64

#define MDNSNAME_MAXLENGTH 10  // 0..9

#define MAXDRIVERS 10
#define MAXBOARDS 25

// DRIVER CHIPS
#define CL42T 1      // FSM
#define DRV8825 2    // SM1..32
#define L298N 3      // SM1..2
#define ST6128 4     // FSM
#define TMC2209 5    // SM0..256
#define TMC2225 6    // SM0..256
#define ULN2003 7    // SM1..2
#define L293DMINI 8  // SM1..2  // deprecate
#define L9110S 9     // SM1..2  // deprecate
#define NODRV 10

// DEFAULT STORAGE SPACE FOR READING CONFIGURATION FILES
#define FOCUSERDATASIZE 3072  // persistent data
#define BOARDDATASIZE 1024    // board data
#define BOARDVARDATASIZE 64   // position+direction


//---------------------------------------------------
// COMMON SETTINGS
// This makes settings known without need to declare them in each class
//---------------------------------------------------
extern void start_i2c(void);
extern void get_systemuptime(void);
extern void reboot_esp32(int, bool);

// BOARD DATA
extern int BoardID;          // ControllerData->get_brdnumber()
extern int mystepsperrev;    // ControllerData->get_brdstepsperrev
extern int myfixedstepmode;  // ControllerData->get_brdfixedstepmode()
extern int I2CDATAPIN;       // ControllerData->get_i2cpins(&,&);
extern int I2CCLKPIN;        // ControllerData->get_i2cpins(&,&);

// CONTROLLER
extern int myfp2esp32mode;   // CONTROLLERMODE
extern String Controller_ChipModel;
extern bool filesystemloaded;

// APP NAMES AND SETTINGS CACHED
extern char Project_Author[BUFFER32LEN];
extern char Project_Name[BUFFER32LEN];
extern char Project_Version[BUFFER12LEN];
extern char DeviceName[BUFFER12LEN];
extern char MDNSName[BUFFER12LEN];
extern char Controller_HostName[BUFFER32LEN];
extern char systemuptime[BUFFER12LEN];

// APP NETWORK SETTINGS CACHED
extern char mySSID[BUFFER64LEN];
extern char myAPSSID[BUFFER64LEN];
extern char Controller_IP[BUFFER16LEN];
extern IPAddress Controller_IPAddress;

// WEB PAGE COLORS - CACHED
extern char HeaderColor[BUFFER8LEN];
extern char TitleColor[BUFFER8LEN];
extern char SubTitleColor[BUFFER8LEN];
extern char TextColor[BUFFER8LEN];
extern char BackColor[BUFFER8LEN];
extern char FooterColor[BUFFER8LEN];

// ASCOM CONNECTING
// Returns true while device is connecting or disconnecting. 
// This is a Completion variable for the ALPACA asynchronous 
// Connect() and Disconnect() methods.
extern bool connecting;

// FOCUSER LIMITS MAXSTEP, POSITION, MAXFOCUSERPOSITION
const long DEFAULTMAXSTEPS = 20000;     // default value for maxSteps
const long DEFAULTPOSITION = 5000;      // default value focuser position
const long FOCUSERUPPERLIMIT = 250000;  // focuser limit 250,000 steps
// FOCUSER LIMITS STEPSIZE (microns)
const float DEFAULTSTEPSIZE = 50.0;
const float MINIMUMSTEPSIZE = 0.0;
const float MAXIMUMSTEPSIZE = 100.0;
// FOCUSER SETTINGS
extern bool focuserDirection;   // IN or OUT
extern long ftargetPosition;    // Target position
// position                     // driverboard->getposition()
// maxincrement                 // ControllerData->get_maxstep()
// maxstep                      // ControllerData->get_maxstep()
extern float temp;              // temperature
extern bool tempcomp_state;     // temperature compensation state: True False
extern bool tempcomp_available; // True if focuser supports temperature compensation

// HALT
extern volatile bool isMoving;
extern volatile bool halt_alert;
extern portMUX_TYPE isMovingMux;
extern portMUX_TYPE halt_alertMux;

// SERVER'S-SERVICE'S STATUS
extern bool alpacasrvr_status;
extern bool alpaca_discovery_status;
extern bool debugsrvr_status;
extern bool display_status;
extern bool duckdns_status;
extern bool irremote_status;
extern bool mngsrvr_status;
extern bool tcpipsrvr_status;
extern bool tempcomp_state;
extern bool tempcomp_available;
extern bool tempprobe_status;
extern bool websrvr_status;
extern bool MultiAP_state;
extern DisplayStatus _display_screen_status;

// type struct declared in defines.h
const Drivers _AllDrivers[MAXDRIVERS] = {
	{ 1, "CL42T"},
	{ 2, "DRV8825"},
	{ 3, "L298N"},
	{ 4, "ST6128"},
	{ 5, "TMC2209"},
	{ 6, "TMC2225"},
	{ 7, "ULN2003"},
	{ 8, "L293DMINI"},
	{ 9, "L9110S"},
	{ 10, "NODRV"}
};

// type struct declared in defines.h
const Boards _AllBoards[MAXBOARDS] = {
  { 44, "PRO2ESP32DRV8825" },
  { 45, "PRO2ESP32ULN2003" }, 
  { 46, "PRO2ESP32L298N" },
  { 47, "PRO2ESP32L293DMINI" },
  { 48, "PRO2ESP32L9110S" },
  { 49, "PRO2ESP32R3WEMOS" },
  { 50, "PRO2ESP32WEMOSDRV8825H" },
  { 51, "PRO2ESP32DIY38PDRV" },
  { 52, "PRO2ESP32DIY38PL298N" },
  { 53, "PRO2ESP32DIY38PULN2003" },
  { 54, "PRO2ESP32DIY38PCL42T" },
  { 55, "PRO2ESP32DIY38PST6128" },
  { 56, "PRO2ESP32TMC2225" },
  { 57, "PRO2ESP32TMC2209" },
  { 58, "PRO2ESP32TMC2209P" },
  { 59, "PRO2ESP32ST6128" },
  { 60, "PRO2ESP32LOLINS2MINI" },
  { 61, "PRO2ESP32TMC2209LGTM" },
  { 62, "PRO2ESP32TMC2209XIAOC3" },
  { 0, "NONE"},
  { 0, "NONE"},
  { 0, "NONE"},
	{ 0, "NONE"},
	{ 0, "NONE"},
	{ 0, "NONE"},
};


// -------------------------------------------------------
// EXTERNS END
// -------------------------------------------------------

// undef's
#undef FOCUSER
#undef FIXEDSTEPMODE
#undef STEPSPERREVOLUTION
#undef CONTROLLERMODE
#undef IPADDRESSMODE
#undef WIFICONFIGTYPE
#undef ENABLE_MDNS
#undef USE_DEVICENAME_AS_HOSTNAME
#undef DISPLAYTYPE
#undef DRIVERTYPE
#undef ENABLE_DUCKDNS
#undef ENABLE_IRREMOTE
#undef INCLUDE_CUSTOMCONFIG


//---------------------------------------------------
// COMMON BOARD DATA
// EACH BOARD HAS ITS OWN PIN CONFIGURATION FILE
// ref boarddefs.h for file number
//---------------------------------------------------
// I2C
// SDA and SCL pins are no longer defined here
// Each board json file has the I2C pins defined
// and stored in cntlr_board.json
// You can change the pins using the Management 
// Server Motor Page
#define I2CSDA_ESP32DEV 21  // ESP32-DEV-MODULE
#define I2CSCL_ESP32DEV 22  // ESP32-DEV-MODULE

// Deprecated I2C pins are part of board config file
//#define PRO2ESP32LOLINS2MINI_I2CDATA 33    // DIY SOLDERLESS
//#define PRO2ESP32LOLINS2MINI_I2CLOCK 35    // DIY SOLDERLESS
//#define PRO2ESP32TMC2209LGTM_I2CDATA 22    // LiLYGO T-Motor TMC2209
//#define PRO2ESP32TMC2209LGTM_I2CLOCK 21    // LiLYGO T-Motor TMC2209
//#define PRO2ESP32TMC2209XIAOC3_I2CDATA 22  // LiLYGO T-Motor TMC2209
//#define PRO2ESP32TMC2209XIAOC3_I2CLOCK 21  // LiLYGO T-Motor TMC2209


//---------------------------------------------------
// COMMON DEFINES FOR ALL CLASSES
//---------------------------------------------------
// AVAILABLE
#define NOT_AVAILABLE false
#define AVAILABLE true
// CONNECTION
#define STATE_NOTCONNECTED false
#define STATE_CONNECTED true
// DEBUG SERVER OUTPUT
#define DEBUGSERVEROUTPUTSERIAL false
#define DEBUGSERVEROUTPUTPORT true
// FILES
#define FILE_NOTFOUND false
#define FILE_FOUND true
// FILENAME FORMAT
#define LISTSHORT false
#define LISTLONG true
// FOCUSER MOVE DIRECTION
#define moving_in false
#define moving_out !moving_in
#define moving_main moving_in
// FOUND
#define NOT_FOUND false
#define FOUND true
// HTTP REQUESTS
#define GeT true
#define PosT false
// LED MODE
#define LEDPULSE false
#define LEDMOVE true
// LOADED
#define STATE_NOTLOADED false
#define STATE_LOADED true
// PARKED
#define NOT_PARKED false
#define PARKED true
// STATE ENABLED DISABLED
#define STATE_DISABLED false
#define STATE_ENABLED true
// STATE ON OFF
#define STATE_OFF false
#define STATE_ON true
// STATUS
#define STATUS_STOPPED false
#define STATUS_RUNNING true
// TEMPERATURE COMPENSATION DIRECTION
#define TC_DIRECTION_IN false
#define TC_DIRECTION_OUT true
// TEMPERATURE MODE
#define FAHRENHEIT false
#define CELSIUS true

#define REBOOTDELAY 2000              // When rebooting controller wait (2s) before reboot
#define DEFAULTDELAYAFTERMOVETIME 25  // milliseconds 0-254

// LOCK
#define LOCKED 1
#define NOT_LOCKED 0

// DISPLAYS SETTINGS
#define OLED_ADDR 0x3C         // I2C address
#define DISPLAYBRIGHTESS 255   // Brightness level, 0-255
#define DISPLAYPAGETIMEMIN 2   // 2s minimum page display time
#define DISPLAYPAGETIMEMAX 10  // 10s maximum page display time
// DISPLAY TYPES
#define NO_DISPLAY        0  // None
#define TEXT_OLED12864    1  // Text Only
#define LILYGO_OLED6432   2  // Text Only, Small screen
#define GRAPHIC_OLED12864 3  // Text + Graphics
// DISPLAY DRIVER TYPES
#define _NONE_ 0     // None
#define _SSD1306_ 1  // Text, SDD1306 Driver
#define _LILYGO_ 2   // Text, SDD1306 Driver
#define _SSH1106_ 3  // Text+Graphics, SSH1106 Driver

// DUCKDNS SERVICE
#define DUCKDNS_REFRESHRATE 120  // check ip address every 2 minutes for an update

// HOME POSITION SWITCH SETTINGS
#define HOMESTEPS 200  // prevent move home from moving past the HPSW
#define HPSWOPEN 0     // open   logic status of home position switch
#define HPSWCLOSED 1   // closed logic state of home position switch

// PARK TIME (Can be changed in Management Server)
#define DEFAULTPARKTIME 120  // 30-300s

// PORTS
#define ALPACASERVERPORT 4040      // ALPACA Remote port
#define ALPACADISCOVERYPORT 32227  // ALPACA Discovery UDP
#define DEBUGSERVERPORT 9090       // Debug Server Port
#define MNGSERVERPORT 6060         // Management Server Port - do not change
#define TCPIPSERVERPORT 2020       // TCP/IP Server port-Windows+ASCOM+LINUX+INDI
#define WEBSERVERPORT 80           // Web Server port

// PUSHBUTTON
#define PUSHBUTTON_STEPS 1  // steps to move for each press of pushbutton ( < stepsize / 2 )

// SERIAL PORT
#define SERIALPORTSPEED 115200  // 9600, 14400, 19200, 28800, 38400, 57600, 115200

// TEMPERATURE PROBE
#define DEFAULTTEMP 20  // Temp value if no probe connected or not enabled
// TEMP PROBE RESOLUTION
#define DEFAULTTEMPRESOLUTION 10  // 9=0.5, 10=0.25, 11=0.125, 12=0.0625

// DELAY TIME BEFORE CHANGES ARE WRITTEN TO SPIFFS FILE
#define DEFAULTSAVETIME 600  // 600 timeslices, 10 timeslices per second = 600 / 10 = 60 seconds

// MOTOR SPEEDS
#ifndef SLOW
#define SLOW 0
#endif
#ifndef MED
#define MED 1
#endif
#ifndef FAST
#define FAST 2
#endif

// STEPMODES
#ifndef STEP1
#define STEP1 1
#endif
#ifndef STEP2
#define STEP2 2
#endif
#ifndef STEP4
#define STEP4 4
#endif
#ifndef STEP8
#define STEP8 8
#endif
#ifndef STEP16
#define STEP16 16
#endif
#ifndef STEP32
#define STEP32 32
#endif
// STEP MODES FOR TMC STEPPER
#ifndef STEP64
#define STEP64 64
#endif
#ifndef STEP128
#define STEP128 128
#endif
#ifndef STEP256
#define STEP256 256
#endif

// STEPMODES, used by ASCOM SERVER, MANAGEMENT SERVER
#define SM01 "<input type=\"hidden\" name=\"seths\" value=\"1\">"
#define SM02 "<input type=\"hidden\" name=\"seths\" value=\"2\">"
#define SM0B "<input type=\"submit\" style=\"height:1.6em; width:5.5em\" value=\"%SMT%\"></form>"
// Stepmodes 1 - 256
#define SMBT "</select><input type=\"submit\" style=\"height:1.6em; width:5.5em\" value=\"%SMBTN%\"></form>"
#define SM1_256 "<select name=\"stepm\">"
// STEPMODE List box
#define STEPMODE1Y "<option value=\"1\" selected>1</option>"
#define STEPMODE1N "<option value=\"1\">1</option>"
#define STEPMODE2Y "<option value=\"2\" selected>2</option>"
#define STEPMODE2N "<option value=\"2\">2</option>"
#define STEPMODE4Y "<option value=\"4\" selected>4</option>"
#define STEPMODE4N "<option value=\"4\">4</option>"
#define STEPMODE8Y "<option value=\"8\" selected>8</option>"
#define STEPMODE8N "<option value=\"8\">8</option>"
#define STEPMODE16Y "<option value=\"16\" selected>16</option>"
#define STEPMODE16N "<option value=\"16\">16</option>"
#define STEPMODE32Y "<option value=\"32\" selected>32</option>"
#define STEPMODE32N "<option value=\"32\">32</option>"
#define STEPMODE64Y "<option value=\"64\" selected>64</option>"
#define STEPMODE64N "<option value=\"64\">64</option>"
#define STEPMODE128Y "<option value=\"128\" selected>128</option>"
#define STEPMODE128N "<option value=\"128\">128</option>"
#define STEPMODE256Y "<option value=\"256\" selected>256</option>"
#define STEPMODE256N "<option value=\"256\">256</option>"


//---------------------------------------------------
// WATCHDOG TIMEOUT
//---------------------------------------------------
#define WDTimeout 30000  // Milli-Seconds 30s


//---------------------------------------------------
// WEB SERVER DEFINES
//---------------------------------------------------
#define REQUESTOK 200
#define REQUESTNOK 400      // a bad request was received
#define INTERNAL_ERROR 500  // Server issue
#define PAGENOT_FOUND 404  // page not found
#define REDIRECT 302       // redirect to another page
// deprecate
// #define NORMAL_WEBPAGE 200  // get page success



// TEXT DEFINES
// see defines.cpp
extern const char *H_FILENOTFOUNDSTR;
extern const char *H_FSNOTLOADEDSTR;

extern const char *APPJSON;
extern const char *TEXTPLAIN;
extern const char *TEXTHTML;
extern const char *HTTPmsg;
extern const char *T_POST;
extern const char *T_CHECKED;
extern const char *T_SELECTED;
extern const char *T_STOPPED;
extern const char *T_RUNNING;
extern const char *TLC_START;
extern const char *TLC_STOP;
extern const char *TUC_SET;
extern const char *TUC_START;
extern const char *TUC_STOP;

extern const char *T_ACCESSPOINT;
extern const char *T_STATION;
extern const char *T_ALTCREDENTIALS;
extern const char *T_READWIFICONFIG;
extern const char *T_MULTIAP;
extern const char *T_CONNECTED;
extern const char *T_DYNAMICIP;
extern const char *T_STATICIP;
extern const char *T_IPADDRESS;
extern const char *T_SSID;
extern const char *T_MDNS;
extern const char *T_PULSE;
extern const char *T_MOVE;

extern const char *T_CELSIUS;
extern const char *T_FAHRENHEIT;

extern const char *T_OFF;
extern const char *T_ON;
extern const char *TLC_OFF;
extern const char *TLC_ON;
extern const char *T_NO;
extern const char *T_YES;
extern const char *T_SPACE;
extern const char *T_IN;
extern const char *T_OUT;
extern const char *T_OK;

extern const char *T_FOUND;
extern const char *T_NOTFOUND;
extern const char *T_FILE;
extern const char *T_FILENULL;
extern const char *T_READFILE;
extern const char *T_WRITEFILE;
extern const char *T_SENDFILE;
extern const char *T_CLIENTNOW;
extern const char *T_DISABLED;
extern const char *T_ENABLED;
extern const char *T_DEFINED;
extern const char *T_NOTDEFINED;
extern const char *TUC_ENABLE;
extern const char *TUC_DISABLE;
extern const char *TLC_ENABLE;
extern const char *TLC_DISABLE;
extern const char *T_TRUE;
extern const char *T_FALSE;

extern const char *T_PARKED;
extern const char *T_NOTPARKED;
extern const char *NotMovingHalt;

extern const char *T_SAVED;
extern const char *T_Use_None;
extern const char *T_Use_Physical_Switch;
extern const char *T_Use_Stallguard;
extern const char *T_STEPMODE;  // Eric Harant Nov 2025
extern const char *T_DESERIALISEOK;
extern const char *T_SERIALIZEERROR;
extern const char *T_SEARCHING;
extern const char *T_UPDATING;
extern const char *T_FIXEDSTEPMODE;
extern const char *T_HALFSTEPBRD;
extern const char *T_HALT;
extern const char *T_ATTEMPTCONNECT;
extern const char *T_SETLINKS;
extern const char *T_POSITION;

// Errors
extern const char *T_NOFILESYSTEM;
extern const char *T_DESERIALISEERROR;
extern const char *T_ERROR;
extern const char *T_ERRORPB;
extern const char *T_ERRORJ1;
extern const char *T_ERRORJ2;
extern const char *T_NOTLOADED;
extern const char *T_FILENOTFOUND;
extern const char *T_NOTSUPPORTED;
extern const char *T_NOTINIT;
extern const char *T_DASHES;

// Bootup Messages
extern const char *AlpacaSrvrmsg;
extern const char *APmsg;
extern const char *Bootmsg;
extern const char *CDmsg;
extern const char *ChipHostNamemsg;
extern const char *ChipModelmsg;
extern const char *DebgSrvrmsg;
extern const char *Displaymsg;
extern const char *DrvBrdmsg;
extern const char *DrvChipmsg;
extern const char *Duckmsg;
extern const char *FormatFSmsg;
extern const char *GraphicDisplaymsg;
extern const char *I2Cmsg;
extern const char *Interpolationmsg;
extern const char *IRRmsg;
extern const char *Joystickmsg;
extern const char *LilyGoDisplaymsg;
extern const char *Nullmsg;
extern const char *MDNSmsg;
extern const char *MngSrvrmsg;
extern const char *Portmsg;
extern const char *PushButtonsmsg;
extern const char *Readymsg;
extern const char *Replymsg;
extern const char *Rebootmsg;
extern const char *SCLmsg;
extern const char *SDAmsg;
extern const char *softAPmsg;
extern const char *Stationmsg;
extern const char *StallGuardmsg;
extern const char *SUTmsg;
extern const char *TCPSrvrmsg;
extern const char *Tempmsg;
extern const char *TextDisplaymsg;
extern const char *TskTmrmsg;
extern const char *WatchDogmsg;
extern const char *WebSrvrmsg;
extern const char *WiFimsg;
extern const char motor_speed[][5];
extern const char *CreateBrdJson;

extern const char *BrdNamemsg;
extern const char *DeviceNamemsg;
extern const char *MDNSNamemsg;
extern const char *NotMovingHalt;
extern const char *ClearPresetsmsg;
extern const char *Closedmsg;
extern const char *Openmsg;

extern const char *CreateClassmsg;
extern const char *Createmsg;
extern const char *Deletemsg;
extern const char *Errormsg;
extern const char *Loadmsg;
extern const char *Readmsg;
extern const char *Sizemsg;
extern const char *Savemsg;
extern const char *Writemsg;

// HTML + PAGES + ARGS + PARAMETERS + JSON + XHTML
extern const char *ACCESS_CONTROL_ALLOW_ORIGIN;
extern const char *CacheControl;
extern const char *CacheParam;
extern const char *ContentType;
extern const char *ContentTypeOptions;
extern const char *Location;
extern const char *NoSniff;
extern const char *T_Arg;
extern const char *T_POST;
extern const char *T_Value;
extern const char *Urimsg;

extern const char *T_HDR;   // devicename
extern const char *T_TXC;   // text color
extern const char *T_BKC;   // backgnd color
extern const char *T_TIC;   // title color
extern const char *T_HEC;   // header color
extern const char *T_STC;   // sub_title color

extern const char *T_FTR;   // footer color
extern const char *T_NAM;   // "%NAM%" footer nav-Brd Name
extern const char *T_VER;   // "%VER%" footer nav-Firmware
extern const char *T_HEA;   // "%HEA%" footer nav-Heap
extern const char *T_SUT;   // "%SUT%" footer nav-SystemUpTime
extern const char *T_WiFi;  // "%WiFi%" footer nav-Wifi strength
extern const char *ContentType;
extern const char *CacheControl;
extern const char *CacheParam;
extern const char *FileUploadOK;
extern const char *PageLenmsg;
extern const char *DashLinemsg;
extern const char *T_Closedmsg;
extern const char *T_Openmsg;
extern const char *TUC_MOVE;
extern const char *TUC_PULSE;
extern const char *T_c;
extern const char *T_C;
extern const char *T_f;
extern const char *T_F;
extern const char *TLC_IN;
extern const char *TLC_OUT;
extern const char *TUC_IN;
extern const char *TUC_OUT;
extern  const char *_NotmovingHaltmsg;
extern  const char *_MoveDirectionmsg;
extern  const char *_StepsToMovemsg;
extern  const char *_Targetmsg;
extern  const char *_Presetmsg;
extern  const char *_SetPresetmsg;
extern  const char *_GotoPresetmsg;
extern  const char *_PresetValuemsg;
extern  const char *_PresetTargetmsg;

#endif  // _defines_h

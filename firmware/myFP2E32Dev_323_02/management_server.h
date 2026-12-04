// -------------------------------------------------------
// myFP2E32Dev MANAGEMENT SERVER ROUTINES
// © Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// management_server.h
// -------------------------------------------------------


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>
#include <ArduinoJson.h>  // Benoit Blanchon https://github.com/bblanchon/ArduinoJson
#include "FS.h"
#include <LittleFS.h>
#include <WebServer.h>


// -------------------------------------------------------
// MANAGEMENT SERVER CLASS
// -------------------------------------------------------
class MANAGEMENT_SERVER {
public:
  MANAGEMENT_SERVER();
  bool start(void);
  void stop(void);
  void loop(bool);
  void get_notfound(void);
  void send_redirect(String);
  void load_navbar(void);
  void get_navbar(void);
  bool is_hexdigit(char);

  // admin
  void get_servers(void);
  void get_duckdns(void);
  void get_motor(void);
  void get_backlash(void);
  void get_hpsw(void);
  void get_inputs(void);
  void get_presets(void);
  void get_display(void);
  void get_temp(void);
  void get_misc(void);

  void get_move(void);
  void get_links(void);

  void get_reboot(void);
  void get_reboots(void);
  void get_rebootws(void);
  void get_reboottcp(void);

  void load_color_scheme(int);
  void save_color_scheme(int);  
  void saveconfig(void);

  // xhtml
  void get_position(void);
  void get_ismoving(void);
  void get_targetposition(void);
  void get_heap(void);
  void get_sut(void);
  void get_rssi(void);

  // file management
  void get_filelist(void);
  void listDir(const char *, uint8_t);

  void get_deletefile(void);
  bool copytobak(String);
  void renamefile(void);

  void upload(void);
  void post_uploadstart(void);
  void post_uploadfile(void);

  String get_uri(void);

  // Get Set command interface
  void handle_cmds(void);
  void handle_get(void);
  void handle_set(void);

  // Troubleshooting and Configuration
  void get_system(void);

  void get_lock(void);

private:
  bool check_access(void);
  void Send_NoPage(void);
  void send_json(String);
  String get_contenttype(String);
  void focuser_moving(void);

  bool checkbrdnumber_inuse(int);
  
  bool _loaded = STATE_NOTLOADED;
  bool _parkstate = PARKED;

  char _admin_username[BUFFER12LEN];
  char _admin_password[BUFFER12LEN];

  WebServer *mserver;
  String _navbar;
  String _errormsg;
  
  String FileList;
  File _fsUploadFile;
  String _uploadfilename;
  bool _file_uploaded;

  // brdedit - Board fields
/*
  String _brdname;
  String _brddrv;
  int _brdnum;         // Numeric number of PCB board, must be unique
  int _sda;            // I2C SDA pin
  int _scl;            // I2C SCL pin
  int _stepsperrev;    // number of steps-per-revolution (all halfstepper boards)
  int _fixedstepmode;  // if stepmode is set by jumpers
  int _maxstepmode;    // maximum step mode supported by the driver board
  int _stepmode;       // step mode setting
  int _enablepin;      // enable
  int _steppin;        // pulse to move stepper 1 pulse
  int _dirpin;         // direction
  int _temppin;        // temperature probe
  int _hpswpin;        // home position switch
  int _inledpin;       // led IN pin
  int _outledpin;      // led OUT pin
  int _pb1pin;         // push button 1
  int _pb2pin;         // push button 2
  int _irpin;          // infra-red remote
  int _boardpins[4];   // driver board pins
  unsigned long _msdelay;  // delay in millseconds between steps 

*/
  const char *_ColorSchemeEnabledmsg = "color scheme enabled: ";
  const char *_LoadColorSchememsg = "load_color_scheme: ";
  const char *_SaveColorSchememsg = "save_color_scheme: ";
  const char *_SetColorSchememsg = "set_color_scheme: "; 
  const char *_ColorSchememsg = "color_scheme: "; 
  const char *_ErrorHeaderColormsg = "E header color";
  const char *_ErrorTitleColormsg = "E title color";
  const char *_ErrorSubTitleColormsg = "E subtitle color";
  const char *_ErrorTextColormsg = "E text color";
  const char *_ErrorBackgndColormsg = "E backgnd color";
  const char *_ErrorFooterColormsg = "E footer color";
  const char *_LoadColorSchemeDonemsg = "Load color scheme done";
  const char *_ErrorOpenDirectorymsg = "E open directory ";
  const char *_EIsNotDirectorymsg = "E is not a directory";
  const char *_EHaltNotMovingmsg = "E halt_alert: Focuser !moving";
  const char *_ErrorDeleteWhenUnlockedmsg = "E cannot delete when UNLOCKED";
  const char *_TLC_Lockedmsg = "Locked";
  const char *_TLC_Unlockedmsg = "Unlocked";
  const char *_TUC_LOCK = "LOCK";
  const char *_TUC_UNLOCK = "UNLOCK";
  const char *_ClearPresetsmsg = "Clear presets";
  const char *T_PageLen = "Page Size: ";
  const char *T_Urimsg = "uri: ";

};

// -------------------------------------------------------
// myFP2E32Dev GENERAL DEFINITIONS CLASS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// defines.h
// -------------------------------------------------------

#include <Arduino.h>
#include "defines.h"

// errors html
const char *H_FILENOTFOUNDSTR = "<html><head><meta charset=\"utf-8\"><meta http-equiv=\"Cache-Control\" content=\"no-cache\"><title>myFP2E32Dev</title></head><body><p>myFP2E32Dev</p><p>Error file not found. </p><p><form action=\"/\" method=\"GET\"><input type=\"submit\" value=\"HOMEPAGE\"></form></p></body></html>";
const char *H_FSNOTLOADEDSTR = "<html><head><meta charset=\"utf-8\"><meta http-equiv=\"Cache-Control\" content=\"no-cache\"><title>myFP2E32Dev</title></head><body><p>myFP2E32Dev</p><p>err: File-system not started.</p><p><form action=\"/\" method=\"GET\"><input type=\"submit\" value=\"HOMEPAGE\"></form></p></body></html>";

const char *APPJSON = "application/json";
const char *TEXTPLAIN = "text/plain";  //
const char *TEXTHTML = "text/html";    //
const char *T_POST = "POST";           //
const char *HTTPmsg = "HTTP ";         //

const char *T_CHECKED = "Checked";    //
const char *T_SELECTED = "Selected";  //
const char *T_STOPPED = "Stopped";    //
const char *T_RUNNING = "Running";    //
const char *TLC_START = "start";      //
const char *TLC_STOP = "stop";        //
const char *TUC_SET = "SET";          //
const char *TUC_START = "START ";     //
const char *TUC_STOP = "STOP ";       //

const char *T_ACCESSPOINT = " ACCESSPOINT ";           //
const char *T_STATION = " STATION ";                   //
const char *T_ALTCREDENTIALS = "Alt credentials";      //
const char *T_READWIFICONFIG = " ReadWifiConfig ";     //
const char *T_MULTIAP = "... MultiAP ";                //
const char *T_ATTEMPTCONNECT = "Attempt connect to ";  //
const char *T_CONNECTED = "Connected ";                //

const char *T_DYNAMICIP = "DynamicIP ";   //
const char *T_STATICIP = "StaticIP ";     //
const char *T_IPADDRESS = "IP  :";        //
const char *T_SSID = "SSID ";             //
const char *T_MDNS = "MDNS ";             //
const char *T_PULSE = "Pulse";            //
const char *T_MOVE = "Move";              //
const char *T_CELSIUS = "Celsius";        //
const char *T_FAHRENHEIT = "Fahrenheit";  //
const char *T_STEPMODE = "StepMode ";     // Eric Harant Nov 2025
const char *T_Use_None = "Use_None";      //
const char *T_Use_Physical_Switch = "Use_Physical_Switch";
const char *T_Use_Stallguard = "Use_Stallguard";
extern const char *T_POSITION;

const char *T_OFF = "OFF";    //
const char *T_ON = "ON";      //
const char *TLC_ON = "on";    //
const char *TLC_OFF = "off";  //
const char *T_SPACE = " ";    //
const char *T_IN = "In";      //
const char *T_OUT = "Out";    //
const char *T_OK = "OK";      //
const char *T_NO = "No";      //
const char *T_YES = "Yes";    //

const char *T_FOUND = "Found ";
const char *T_NOTFOUND = "Not Found ";
const char *T_FILE = "File ";
const char *T_FILENULL = "Content is NULL";
const char *T_READFILE = "r";
const char *T_WRITEFILE = "w";
const char *T_SENDFILE = "-send file ";
const char *T_CLIENTNOW = " to client now";
const char *T_DISABLED = "Disabled";
const char *T_ENABLED = "Enabled";
const char *T_DEFINED = "Defined";
const char *T_NOTDEFINED = "Not Defined";
const char *TUC_ENABLE = "ENABLE";
const char *TUC_DISABLE = "DISABLE";
const char *TLC_ENABLE = "enable";
const char *TLC_DISABLE = "disable";
const char *T_TRUE = "True";
const char *T_FALSE = "False";

const char *T_DESERIALISEOK = "DESERIALISE OK";
const char *T_SERIALIZEERROR = " Serialize error ";
const char *T_NOTPARKED = "Not Parked";
const char *T_PARKED = "Parked";
const char *NotMovingHalt = "E !moving, ignore HALT";
const char *T_SAVED = "Saved ";
const char *T_SEARCHING = "Searching...";
const char *T_SETLINKS = "Set Links ";
const char *T_POSITION = "Position ";
const char *T_UPDATING = "Updating...";
const char *T_HALT = " HALT ";
const char *T_FIXEDSTEPMODE = " Fixed Step Mode ";
const char *T_HALFSTEPBRD = " Half Step Board ";

// Errors
const char *T_NOFILESYSTEM = " E NO FS";
const char *T_DESERIALISEERROR = " E DESERIALISE";
const char *T_ERROR = " ERROR ";
const char *T_ERRORPB = " E PB";
const char *T_ERRORJ1 = " E J1";
const char *T_ERRORJ2 = " E J2";
const char *T_NOTLOADED = " E !LOADED";
const char *T_FILENOTFOUND = "E FILE !FOUND";
const char *T_NOTSUPPORTED = " E !SUPPORTED";
const char *T_NOTINIT = "E !init";
const char *T_DASHES = "---";

// Bootup Messages
const char *AlpacaSrvrmsg = "... AlpacaSrvr ";
const char *APmsg = "... AP";
const char *Bootmsg = "... Boot";
const char *CDmsg = "... ControllerData ";
const char *ChipHostNamemsg = "Chip HostName ";
const char *ChipModelmsg = "ChipModel ";
const char *DebgSrvrmsg = "... DebugSrvr";
const char *Displaymsg = "... Display ";
const char *DrvBrdmsg = "... DrvBrd ";
const char *DrvChipmsg = ", DrvChip ";
const char *Duckmsg = "... DuckDNS";
const char *FormatFSmsg = "... Format FS";
const char *GraphicDisplaymsg = "... GRAPHIC";
const char *I2Cmsg = "... I2C ";
const char *Interpolationmsg = "... Interpolation ";
const char *IRRmsg = "... IRRemote ";
const char *Joystickmsg = "... Joystick";
const char *LilyGoDisplaymsg = "... LILYGO";
const char *Nullmsg = " Null";
const char *MDNSmsg = "... MDNS";
const char *MngSrvrmsg = "... MngSrvr";
const char *Portmsg = "Port ";
const char *PushButtonsmsg = "... Push Buttons ";
const char *Readymsg = "... Ready";
const char *Rebootmsg = "... Reboot";
const char *Replymsg = "reply ";
const char *SCLmsg = ", SCLpin ";
const char *SDAmsg = "SDApin ";
const char *softAPmsg = "... softAP ";
const char *Stationmsg = "... Station";
const char *StallGuardmsg = "... Stall Guard ";
const char *SUTmsg = "... SUT";
const char *TCPSrvrmsg = "... TCPSrvr";
const char *Tempmsg = "... Tprobe";
const char *TextDisplaymsg = "... TEXT";
const char *TskTmrmsg = "... TskTmr";
const char *WatchDogmsg = "... WatchDog";
const char *WebSrvrmsg = "... WEBSrvr";
const char *WiFimsg = "... WiFi";
const char motor_speed[][5] = { "Slow", "Med ", "Fast" };
const char *CreateBrdJson = " CreateBoardConfigfromjson ";

const char *BrdNamemsg = "... Board Name ";
const char *DeviceNamemsg = "... Device Name ";
const char *MDNSNamemsg = "... MDNSName ";
const char *ClearPresetsmsg = "Clear presets";

const char *Closedmsg = "Closed";
const char *Openmsg = "Open";

const char *CreateClassmsg = "Create class instance ";
const char *Createmsg = "... Create ";
const char *Deletemsg = "... Delete ";
const char *Errormsg = "... Error";
const char *Loadmsg = "... Load ";
const char *Readmsg = "... Read ";
const char *Sizemsg = "Size ";
const char *Savemsg = "... Save ";
const char *Writemsg = "... Write ";

// HTML + ARGS + PARAMETERS + JSON + XHTML
const char *ACCESS_CONTROL_ALLOW_ORIGIN = "Access-Control-Allow-Origin";
const char *CacheControl = "Cache-Control";                 //
const char *CacheParam = "no-cache;";                       //
const char *ContentType = "Content-Type";                   //
const char *ContentTypeOptions = "X-Content-Type-Options";  //
const char *Location = "Location";                          //
const char *NoSniff = "nosniff";                            //
const char *T_Arg = "arg ";                                 //
const char *T_Value = "value ";                             //
const char *Urimsg = "uri: ";                               // requested URL

// WEB PAGE COLORS, FOOTERS
const char *T_HDR = "%HDR%";
const char *T_TXC = "%TXC%";
const char *T_BKC = "%BKC%";
const char *T_TIC = "%TIC%";
const char *T_HEC = "%HEC%";
const char *T_STC = "%STC%";
const char *T_FTR = "%FTR%";

const char *T_NAM = "%NAM%";
const char *T_VER = "%VER%";
const char *T_HEA = "%HEA%";
const char *T_SUT = "%SUT%";
const char *T_WiFi = "%WiFi%";
const char *PageLenmsg = "Page len: ";
const char *FileUploadOK = " upload OK";
const char *T_Closedmsg = "Closed";
const char *T_Openmsg = "Open";
const char *TUC_MOVE = "MOVE";
const char *TUC_PULSE = "PULSE";
const char *T_c = "c";
const char *T_C = "C";
const char *T_f = "f";
const char *T_F = "F";
const char *TLC_IN = "in";
const char *TLC_OUT = "out";
const char *TUC_IN = "IN";
const char *TUC_OUT = "OUT";
const char *_NotmovingHaltmsg = "Focuser is NOT moving: ignore halt_alert";
const char *_MoveDirectionmsg = "move direction: ";
const char *_StepsToMovemsg = "steps to move: ";
const char *_Targetmsg = "Target: ";
const char *_Presetmsg = "Preset: ";
const char *_SetPresetmsg = "Set preset: ";
const char *_GotoPresetmsg = "Goto preset: ";
const char *_PresetValuemsg = ", value: ";
const char *_PresetTargetmsg = ", target: ";

const char *DashLinemsg = "--------------------------------";

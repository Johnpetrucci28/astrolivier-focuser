/*  
-------------------------------------------------------
myFP2ES32Dev FOCUS CONTROLLER
© Robert Brown 2014-2026. All Rights Reserved.
about.h
-------------------------------------------------------
There are a large number of extra features that are not 
listed in file config.h

Most of those features are disabled. They are enabled
using the Management Server interface.


//---------------------------------------------------
// CONTRIBUTIONS
//---------------------------------------------------
// To say thank you for this project or help received, 
// please donate to one of the following relief organisations,
//   Desks For Kids                 https://www.ms.now/kindfund
//   Saint Jude Children's Hospital https://www.stjude.org/
//   Covenant House                 https://www.covenanthouse.org/
//   SPCA                           https://www.spca.nz/donate/
//   Wellington Free Ambulance Service https://www.wfa.org.nz/donate


---------------------------------------------------
NOMENCLATURE
---------------------------------------------------
FSM      Fixed Step Mode
HPSW     Home Position Switch
I2C      Inter-Integrated Circuit, a protocol for
         exchanging data between small computer chips
IR       InfraRed Remote
LEDs     Light Emitting Diodes, (In=Out move status) 
MS       Motor Speed
OLED     OLED display
OTA      Over The Air
PB       Pushbutton
Protocol A set of rules 
SG       Stall Guard TMC2209
SM       Step Mode
SS       Step Size
TC       Temperature Compensation
TMP      Temperature Probe


-------------------------------------------------------
MAJOR LINKS
-------------------------------------------------------
PROJECT SITE
https://sourceforge.net/projects/myfocuserpro2-esp32

ESP32 Dev User Guide PDF
https://sourceforge.net/projects/myfocuserpro2-esp32/files/Documentation/myFP2E32Dev_322_01.pdf/download

ESP-WROOM-32 DEV MODULE 30p PRINTED CIRCUIT BOARDS 
AND STRIPBOARDS
https://sourceforge.net/projects/myfocuserpro2-esp32/files/Boards2024/


-------------------------------------------------------
COMPILE ENVIROMENT
-------------------------------------------------------
Firmware 320+
Arduino IDE          2.3.7
Expressif ESP32 Core 3.3.6  https://github.com/espressif/arduino-esp32


-------------------------------------------------------
ARDUINO IDE 2.3.7 SETTNGS
-------------------------------------------------------
File-Preferences
Show verbose output during compile (checked) upload(checked)
Compiler warnings Default
Auto save (checked) 

Tools Menu
Board ESP32:      "Dev Module"
CPU Frequency:    "240MHz"
Core Debug Level: "None"
Erase All Flash Before Sketch Upload: "Disabled"
Events run on:    "Core "1"
Flash Frequency:  "80MHz"
Flash Mode:       "QIO"
Flash Size:       "4MB (32Mb)"
JTAG Adapter:     "Disabled"
Arduino Runs On:  "Core 1"
Partition Scheme: "NO OTA (2MB APP / 2MB SPIFFS)"
PSRAM:            "Disabled"


-------------------------------------------------------
FILESYSTEM UPLOADER
General LittleFS uploader (earlephilhower-littlefs) for 
most ESP32 boards
-------------------------------------------------------
1: Download the plugin from : 
   https://github.com/earlephilhower/arduino-littlefs-upload/releases
   Plugin name : arduino-littlefs-upload-1.5.4.vsix
2: After download is complete, extract and copy the plugin file 
3: Open explorer and navigate to the folder 
      C:\Users\rob\.arduinoIDE (replace rob with your username)
4: If a plugins folder does not exist, create the folder
5: Navigate into the "plugins" folder
6: Paste the arduino-littlefs-upload-1.5.4.vsix file into the 
   "plugins" folder

Using the filesystem Uploader
1: After uploading the firmware to the Controller,
2: Press [Ctrl] + [Shift] + [P] to open the Arduino Command Palette
3: Type Upload LittleFS to Pico/ESP8266/ESP32 and select it. 
   As you type, the command will appear, and after selecting 
   it, this will upload al the files from your data/folder 
   to the ESP32’s file system.


-------------------------------------------------------
LIBRARIES INCLUDED
-------------------------------------------------------
IRRemote              myfp2eIRremote
Stepper Motor         myHalfStepperESP32
Temperature Probe     myDallasTemperature
Text Oled Display     myOLED
TMCxxxx Driver Chips	TMCStepper


-------------------------------------------------------
OTHER LIBRARIES: DOWNLOAD AND ADD TO ARDUINO
-------------------------------------------------------
Expressif ESP32 Core 3.3.6
  https://github.com/espressif/arduino-esp32
Arduino JSON 7.4.2
  https://github.com/bblanchon/ArduinoJson
EasyDDNS 1.8.0
  https://github.com/ayushsharma82/EasyDDNS.git, required for DuckDNS
esp8266-oled-ssd1306 4.6.1  
  https://github.com/ThingPulse/esp8266-oled-ssd1306
OneWire 2.3.8
  https://github.com/PaulStoffregen/OneWire
TMCStepper Library 0.7.3
  https://github.com/teemuatlut/TMCStepper

Libraries are added using the Arduino IDE Library Manager
ESP32 Core is added using the Arduino IDE Boards Manager


-------------------------------------------------------
IMPORTANT
-------------------------------------------------------
Set Arduino IDE preference Compiler Warnings to Default


-------------------------------------------------------
FIRMWARE 323+
-------------------------------------------------------
THIS FIRMWARE IS COMPATIBLE WITH THE FOLLOWING 

PRO2ESP32DRV8825   44  // DRV8825
PRO2ESP32ULN2003   45  // ULN2003
PRO2ESP32L298N     46  // L298N
PRO2ESP32L293DMINI 47  // L293DMini uses PCB layout for ULN2003
PRO2ESP32L9110S    48  // L9110S uses PCB layout for ULN2003
// https://www.ebay.com/itm/R3-Wemos-UNO-D1-R32-ESP32-
PRO2ESP32R3WEMOS   49  
PRO2ESP32WEMOSDRV8825H 50  // Wemos + DRV8825 this is for Holger

PRO2ESP32TMC2225   56   // TMC2225 Board for BigTree TMC2225
PRO2ESP32TMC2209   57   // TMC2209 Board for BigTree TMC2209
PRO2ESP32TMC2209P  58   // Paul using TMC2209 for testing
PRO2ESP32ST6128    59   // ST6128

 // LOLIN ESP32S2 MINI target=LOLIN-S2-Mini
PRO2ESP32LOLINS2MINI 60   
// LilyGo T-Motor (Eric Harant) target=LOLIN-S2-Mini
PRO2ESP32TMC2209LGTM 61 
// LilyGo T-Motor (Eric Harant)
PRO2ESP32TMC2209XIAOC3 62


-------------------------------------------------------
DEFAULT CONFIGURATION
-------------------------------------------------------
The following are NOT defined in firmware. When the 
Controller firmware is generated (by the Arduino IDE) 
and uploaded to the focus Controller, most of these 
default devices/services/servers are in a disabled/not
started state.

To use them you need to login to the Management Server 
and enable/start
-------------------------------------------------------
ASCOM Remote Server	[Port 4040] [Off] [Stopped]
Debug Server 		    [Port 9090] [Off] [Stopped]
Management Server	  [Port 6060] [On ] [Running]
TCPIP Server			  [Port 2020] [On ] [Running]
Web Server			    [Port 80]   [Off] [Stopped]

Joysticks			      [Off] [Disabled]
In-Out LED's			  [Off] [Disabled]
Push Buttons			  [Off] [Disabled]
Temperature probe	  [Off] [Disabled]


-------------------------------------------------------
EXTRA FEATURES NOT LISTED IN config.h
Accessible from Management Server
-------------------------------------------------------
Backlash
  In and Out Enable | Disable
  In steps, Out steps
Board Configuration, 
  Specify pins, change pins etc [Severity Warning: MASSIVE]
Coil Power
  State=disabled
  Timeout=120s
DelayAfterMove
  State=disabled
  Time interval=25ms
Display
 State=disabled
 Text Display Page Time=2
 Page Options=all
 Show pos when moving=enabled
DuckDNS, refresh time=120s
Focuser Presets, values=0
Home Position Switch
  State=disabled 
  Show HPSW messages=disabled
In-Out LEDs
  State=disabled
  Mode=Pulse
Maxsteps
Motor Speed=fast, Delay value
Position
Reverse Direction State=disabled
Step mode [Full]
Stepsize
  State=disabled
  Step size in microns=50.0
Temperature Compensation
  State=disabled
  Direction
  Coefficient=0
Temperature probe
  State=disabled
  Resolution-0.25c
  Mode (C or F)
TMC2209 Current [600] and TMC2205 Current [300]
TMC2209 Stall guard [100]
TMC2209 and TMC2225 Speed [57600]
TMC2209 Interpolation [disabled]
Web Page Colors, Header, Title, Text, Background, Footer

Presets
System
BrdEdit
BrdGen


-------------------------------------------------------
I2C PIN DEFINITIONS
-------------------------------------------------------
The I2C pins are now in the board.json file for the 
Controller, and saved in the cntlr_board.json working 
configuration file. 

To change or add I2C Pins, you need to edit the values 
in the board.json file and then saved into cntlr_board.json

At first Controller reboot after an upload, when 
ControllerData starts, the I2C pins are taken for the 
Controller /boards/xxx,json file, then copied into the new 
cntlr_board.json file, then saved, but also cached into 
I2CDATAPIN and I2CCLKPIN variables. 

The definition that main code uses throughout all code 
is always two cached values
  int I2CDATAPIN;
  int I2CCLKPIN;

Any time the I2C values are required (like when starting
the I2C bus) see the method start_i2c() in the main .ino 
file. The code snippet looks like
  int *sdaptr = &I2CDATAPIN;
  int *sclptr = &I2CCLKPIN;
  ControllerData->get_i2cpins(sdaptr, sclptr);

In this method start_i2c() is the only place where pin 
numbers are assigned to I2CDATAPIN and I2CCLKPIN. 

DO NOT use a global search/replace to change the code 
references to something else.


// -------------------------------------------------------
// MOTOR STEPS PER REVOLUTION: EXAMPLES
// -------------------------------------------------------
// NEMA11             Current   Gearing   Step Angle  StepsPerRev
// 11HS18-0674S-PG5   0.67A     5.18:1    0.35deg     1028
// 11HS20-0674S-PG19  0.67A     19.19:1   0.094deg    3829
// 11HS20-0674S-PG27  0.67A     26.85:1   0.067deg    5373

// NEMA14             Current   Gearing   Step Angle  StepsPerRev
// 14HS10-0404S       0.4A      1:1       0.9deg      400
// 14HS17-0504S       0.5A      1:1       1.8deg      200
// 14HS13-0804S-PG5   1.0A      5.18:1    0.35deg     1028

// NEMA16             Current   Gearing   Step Angle  StepsPerRev
// 16HS13-0604S-PG5   0.6A      5.18:1    0.35deg     1028
// 16HS13-0604S-PG14  0.6A      13.73:1   0.131deg    2748

// NEMA17             Current   Gearing   Step Angle  StepsPerRev
// 17HS15-0404S       0.4A      1:1       1.8deg      200
// 17HS13-0404S-PG5   0.4A      5.18:1    0.35deg     1028
// 17HS15-0404S-PG19  0.4A      19.19:1   0.094deg    3829
// 17HS13-0404S-PG27  0.4A      26.85:1   0.067deg    5373


-------------------------------------------------------
BOOT MESSAGES
-------------------------------------------------------
Enabling and Disabling of boot messages is in file
defines.h line 25
BOOT_PRINT 1

If uncommented (as per above) the boot messages are 
enabled and will be output to the Serial Port (115200) 
as the Controller boots up. 


-------------------------------------------------------
MAXSTEPS
-------------------------------------------------------
The Controller supports MAXSTEP, and its value can be 
changed in the Manangement Server motor page.

Maxteps has a number of restrictions imposed,
  - cannot be set below the current focuser position
  - has a default value of DEFAULTMAXSTEPS (20000)

The maximum value that can be assigned to MaxStep is 
FOCUSERUPPERLIMIT (250000). 

It is possible to change FOCUSERUPPERLIMIT to a higher 
value. FOCUSERUPPERLIMIT is defined as type long which 
has an upper limit of 2,147,483,647 and changing this 
requires new firmware to be generated and uploaded to
the Controller.


-------------------------------------------------------
TASK TIMER
-------------------------------------------------------
The task timer runs the state engines for the focuser, 
with a resolution of 100ms (1 time-slice). Delays are 
expressed as a number of time-slices and each device/option 
has its own time-slice value. Some time-slices are
dynamic and can be changed when the controller is running.

The task timer is responsible for scheduling the 
reading/servicing of display, temp probe, duckdns, 
saving of config files, monitoring of WiFi connection 
state, and Park (which also handles oled state and 
coilpower off).

Flags are used for sychronisation
-1	ignore flag
0   starts task timer counter, adds 1 on each timeslice
1   task counter reached maximum value

HOW IT ALL WORKS
The Task Timer updates every 100mS.

The device flag is initialised to -1 (stops the task 
timer from counting for that flag).

The device sets the flag to 0 when the device is 
successfully started.

Each 100mS, the task timer updates the counter 
value for the device, adding 1 for each time 
slice.

The device code monitors (polls periodically) the 
flag for a change to 1.

The task timer sets the flag to 1 when the device 
counter reaches the max count value.

The device, when flag = 1
		Resets the flag to 0 to begin the next cycle
		Services/Updates the device

Flags are protected by mutex's.

When a device is stopped or disabled, the flag is 
set to -1 which prevents the task timer from 
counting time slices for that device.


-------------------------------------------------------
TIMERS
-------------------------------------------------------
ESP32 core 3.0.0 or greater no longer support 3 timers.
Instead, specific GP timers can be created for 
implementing timer type functions.


-------------------------------------------------------
BOARD DEFINITION FILES
// see /data/boards/*.json
-------------------------------------------------------
The majority of board files are specific to a PCB.
For example, 44.json refers to the PCB PRO2ESP32DRV8825
which is described in the PDF.

Note: To disable a pin then set the pin value to -1


This is the definition file for the 44.json
{ 
  "brdname":"PRO2ESP32DRV8825",  
  The board name specified in boarddefs.h

  "brddrv":"DRV8825", 
  The driver chip used by this board, see DRIVERCHIPS in defines.h 

  "brdnum":44, 
  The board number specified for the brdname in boarddefs.h

  "sdapin":21,        .. I2C SDA pin for this PCB
  "sclpin":22,        .. I2C SCL pin for this PCB

  "stepsrev":-1,      .. Motor Steps per revolution for this PCB

  "fixedsmode":-1, 
  If the stepmode can be changed using software, then set fixedsmode to -1. For DIY using a Driver chip which sets the stepmode using jumpers, set this to the StepMode that the jumpers are set to

  "maxstepmode":32, 
  The maximum step mode for this PCB

  "stepmode":1, 
  The default or starting step mode for this PCB

  "enpin":14, 
  "steppin":33, 
  "dirpin":32, 
  If this driver chip has pins for Enable, Direction and Step, then specify the pin numbers for them on the PCB

  "temppin":13, 
  If this PCB supports a temperature probe, specify the pin number 

  "hpswpin":4, 
  If this PCB supports a home position switch, specify the pin number 

  "inledpin":18, 
  If this PCB supports a direction move IN LED, specify the pin number 

  "outledpin":19, 
  If this PCB supports a direction move OUT LED, specify the pin number 

  "pb1pin":34, 
  If this PCB supports a IN Push Button, specify the pin number 

  "pb2pin":35, 
  If this PCB supports a OUT Push Button, specify the pin number 

  "irpin":15, 
  If this PCB supports an InfraRed Remote, specify the pin number 

  "brdpins":[27,26,25,33], 
  For driver chips that have IN1..IN4 pins, specify the pins here, 
  where IN1=27, IN2=26, IN3=25, IN4=33

  OR

  "brdpins":[27,26,25,-1], 
  For driver chips that have THREE MSx pins to set Step Mode, specify the pins here, where MS1=27, MS2=26, MS3=25, -1 

  OR

  "brdpins":[-1,-1,-1,-1], 
  For driver chips that do not have IN1..IN4 pins, AND have a FIXEDSTEPMODE which is not -1, (eg "fixedsmode":4,) then set brdpins to -1

  "msdelay":4000 
  The delay value between stepper motor steps when moving 

}

If you want to customise a board file, then BEFORE uploading the firmware to the Controller
  - Find a board file based on the driver chip you intend to use
  - Edit the board file using a text editor and set the pin numbers to those that you will use
  - save the file
  - do not change brdname
  - Start Arduino IDE and in config.h enable the "brdname" in the BOARD NAME section of config.h
  - after uploading the firmware, UPLOAD THE filesystem. If you do not do this then the old board files are not updated
  - To check the board name, look at the footer on Management Server and Web Server pages


-------------------------------------------------------
CUSTOM CONFIG
// see config_custom.h
-------------------------------------------------------
Here is some examples of the UNDEFS you can override

  // undef's are in file defines.h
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

  #undef WDTimeout;
  #undef I2CSDA_ESP32DEV;
  #undef I2CSCL_ESP32DEV;


-------------------------------------------------------
I programmed the Controller with MDNS NAME enabled, but
it does not work in either ACCESSPOINT or STATION. 
-------------------------------------------------------
MDNS has Web Server as a dependancy. The Default settings 
for the Web Server is DISABLED and STOPPED.

Use Management Server SERVERS page to Enable then Start 
the Web Server,

Next click SAVE on the Navbar, then click Reboot to
reboot the Controller.


-------------------------------------------------------
I programmed the Controller but the ALPACA SERVER 
is not running
-------------------------------------------------------
As stated above the default state is OFF

To start the ALPACA Server, open a web browser 
and access the Management Server on port 6060

On the Servers page, it will show the ALPACA 
Server as Disabled.

Click the Enable button. The web page will refresh.

Click the Start button to start the server. The 
state is saved in the Controllers settings, so 
next time the controller reboots, the ALPACA 
Server will be still enabled, thus the controller 
will start the server at boot time.

Same applies for
  Web Server
  In-Out LEDs
  Push Buttons
  Joysticks
  Temperature Probe
  DuckDNS


-------------------------------------------------------
I reprogrammed the Controller, then Enabled and 
Started the Web Server. Next, I rebooted the Controller
but using the SERVERS page, the Web Server is still
Disabled and Stopped.
-------------------------------------------------------
After making a change to a Controller Setting, the 
changes are saved to File after a delay.

There is a 60s delay before the setting is saved to 
the Focuser configuration. 

If after making a change, followed by a quick reboot, 
means the settings are not saved. 

There are TWO options
1. Do not reboot after making a change, wait at least 
90s before rebooting. 

2. If you must reboot immediately, click SAVE then 
REBOOT on the Nav bar.

The best option is 1.


-------------------------------------------------------
I programmed the Controller with the debugging enabled  
but nothing appears on the Serial Port
-------------------------------------------------------
Use Management Server to show the SERVERS page, then 
set the Output Type to Serial.

Is the Debug Server running?


-------------------------------------------------------
I programmed the Controller with the DISPLAYTYPE set 
to TEXT, but the Display does not show any text
-------------------------------------------------------
The Display is part of Optional Configuration, which 
means the default state is Disabled and Stopped 
after a firmware upload.

1: If you have bootmsgs enabled, the Controller log
to the Serial port should show 
  15:45:03.221 -> START ... Display ... TEXT
  15:45:03.465 -> OK

2: Use Management Server Display page to Enable then
  Start the display. Next, Click SAVE on the Navbar
  followed by REBOOT on the NavBar


-------------------------------------------------------
I tried to program the Controller but the Arduino 
IDE informs me that the Program Space exceeds 100%
-------------------------------------------------------
The Tools-Partition setting is not valid
See section ARDUINO IDE 2.3.6 SETTNGS above


-------------------------------------------------------
I programmed the Controller with a new driverboard 
but it is showing the older driverboard at the 
footer text on web pages,
-------------------------------------------------------
You forgot to upload the filesystem after uploading 
the new firmware.

If you do not upload the new filesystem, the 
board_config.json file is not re-created with the 
new driver board settings


-------------------------------------------------------
ISSUES UPLOADING FILESYSTEM
-------------------------------------------------------
Did you install the correct plugin into the plugins folder?
  The recommended plugin supports LittleFS filesystem 
  on ESP32-DEV Module chips.
  There is no support for other ESP32 chips.

The uploader runs when pressing Ctrl Shift P but the 
uploader says that LittleFS is full.
  Have you set the correct Partition under 
  Tools-Partition Scheme

The uploader runs but cannot upload. The message is
about the Serial Port is not free

  If the Serial Monitor in Arduino IDE is Open 
  (next to Output Window) then close the Serial 
  Monitor tab

  Unplug the USB cable (and turn off 12V to the 
  Controller) Wait 10s then reconnect the 
  Controller and try again.

  If all else fails, click Tools Erase All Flash 
  Before Sketch Upload Enabled. Next, upload the 
  firmware. Then after the firmware is uploaded, 
  Ctrl Shift P and upload the filesystem. Once 
  uploaded (and if not successful) reset the Erase 
  all Flash setting to Disabled.

  If that fails, and the Serial monitor shows a 
  repeated reboot with no other messages, the 
  reboots are preventing the uploader from 
  accessing the Serial port. 

  Reprogram the Controller with an example such as 
    File-Examples-Examples for ESP32 Dev Module-ESP32-AnalogRead
  and upload to the ESP32. 

  Next, load the Arduino IDE with the firmware 
  BUT do not upload it yet.

  Click the Verify button only.

  Next Upload the Filesystem with the plugin.
  After the upload, program the Controller with 
  the Firmware.


-------------------------------------------------------
ARDUINO IDE COMPILER WARINGS
-------------------------------------------------------
These can be ignored
d:\Documents\Arduino\libraries\OneWire\OneWire.cpp:599:22: warning: extra tokens at end of #undef directive
  599 | #  undef noInterrupts() {portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;portENTER_CRITICAL(&mux)
      |                      ^
d:\Documents\Arduino\libraries\OneWire\OneWire.cpp:600:20: warning: extra tokens at end of #undef directive
  600 | #  undef interrupts() portEXIT_CRITICAL(&mux);}


WARNING: library myOLED claims to run on Arduino Nano/Uno, ESP32, ESP8266 architecture(s) and may be incompatible with your current board which runs on esp32 architecture(s).


In file included from D:\Projects\myFP2ESP32\Firmware\myfp2esp32\myfp2esp32_319\display_text.cpp:25:
d:\Documents\Arduino\libraries\myOLED\src/mySSD1306AsciiWire.h:61:2: warning: #warning set400kHz() disabled for this CPU. [-Wcpp]
   61 | #warning set400kHz() disabled for this CPU.
      |  ^~~~~~~
In file included from D:\Projects\myFP2ESP32\Firmware\myfp2esp32\myfp2esp32_319\display_text.h:23,
                 from D:\Projects\myFP2ESP32\Firmware\myfp2esp32\myfp2esp32_319\myfp2esp32_319.ino:238:
d:\Documents\Arduino\libraries\myOLED\src/mySSD1306AsciiWire.h:61:2: warning: #warning set400kHz() disabled for this CPU. [-Wcpp]
   61 | #warning set400kHz() disabled for this CPU.
      |  ^~~~~~~


Sketch uses 1377318 bytes (65%) of program storage space. Maximum is 2097152 bytes.
Global variables use 53360 bytes (16%) of dynamic memory


-------------------------------------------------------
HELPER FUNCTIONS/METHODS
-------------------------------------------------------
These are found in the main .ino file and provide a means 
to start/stop a class and access its members

Issue:
As some classes are related to defines in config.h they
would only exist if the class was enabled.

An example is the Display, which is only included IF 
defined. Another class trying to access the Display 
need not know if the display was enabled, loaded and 
available.

The helper function hides the details from the calling 
class, and only lets the call proceed if the display 
class is available. So we can hide all the details and 
use of #if defined() statements inside the helper 
function, removing the need for that from elsewhere 
in the code or other classes.
-------------------------------------------------------


*/

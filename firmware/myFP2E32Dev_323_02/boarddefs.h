//---------------------------------------------------
// myFP2E32Dev BOARDS
// DEFINES FOR BOARD TYPES
// (c) R Brown, 2014-2026, All rights reserved.
//---------------------------------------------------
#ifndef myBoardDefs_h
#define myBoardDefs_h


//---------------------------------------------------
// NOMENCLATURE
//---------------------------------------------------
// DIY      No PCB
// FSM      Fixed Step Mode
// HPSW     Home Position Switch
// HSB      Half Stepper Board
// I2C      Inter-Integrated Circuit, a protocol for
//          exchanging data between small computer chips
// IR       InfraRed Remote
// JY       Joystick
// LEDs     Light Emitting Diodes, (In=Out move status) 
// MS       Motor Speed
// OLED     OLED display
// OTA      Over The Air
// PB       Pushbutton
// SG       Stall Guard TMC2209
// SM       Step Mode
// SS       Step Size
// TC       Temperature Compensation
// TMP      Temperature Probe

// Protocol is a set of rules for exchanging data


//---------------------------------------------------
// BOARD DEFINITIONS
//---------------------------------------------------


//---------------------------------------------------
// LEGACY CONFIGURATIONS FOR ESP32DEV
// These boards will be phased out in future releases
// FSM = Fixed Step Mode
// HSB = Half Stepped Board
//---------------------------------------------------
#define PRO2ESP32DRV8825   44     // DRV8825   SM1..32
#define PRO2ESP32ULN2003   45     // ULN2003   HSB SM1..2 
#define PRO2ESP32L298N     46     // L298N     HSB SM1..2 uses ULN2003 PCB
#define PRO2ESP32L293DMINI 47     // L293DMini HSB SM1..2 uses ULN2003 PCB
#define PRO2ESP32L9110S    48     // L9110S    HSB SM1..2 uses ULN2003 PCB
#define PRO2ESP32R3WEMOS   49     // https://www.ebay.com/itm/326084359370 DRV8825+FSM
#define PRO2ESP32WEMOSDRV8825H 50 // Holger Wemos  + DRV8825 + FSM

//---------------------------------------------------
// ESP32 Expansion Board 38P
// ESP32 DEVKITC 38p Chip
// https://www.aliexpress.com/item/1005005677080016.html
// DIY
//---------------------------------------------------
#define PRO2ESP32DIY38PDRV8825 51   // DIY 38P Board + DRV8825 + FSM
#define PRO2ESP32DIY38PL298N   52   // DIY 38P Board + L298N SM1..2 + HSB
#define PRO2ESP32DIY38PULN2003 53   // DIY 38P Board + ULN2003 SM1..2 + HSB
#define PRO2ESP32DIY38PCL42T   54   // DIY 38P Board + CL42T + FSM
#define PRO2ESP32DIY38PST6128  55   // DIY 38P Board + ST6128 + FSM

//---------------------------------------------------
// PCB PRO2ESP32TMC22092225 supports TMC2209 and TMC2225
//---------------------------------------------------
#define PRO2ESP32TMC2225 56        // TMC2225 SM1..256
#define PRO2ESP32TMC2209 57        // TMC2209 SM1..256
#define PRO2ESP32TMC2209P 58       // Paul using TMC2209 for testing

//---------------------------------------------------
// PCB PRO2ESP32ST6128-CL42T
//---------------------------------------------------
#define PRO2ESP32ST6128 59         // ST6128 FSM + SM1..128
#define PRO2ESP32CL42T  70         // CL42T Closed Loop Driver FSM

//---------------------------------------------------
// LOLIN ESP32S2 MINI 
// target = LOLIN S2 MINI
// Partition Scheme = NO OTA (2MB APP, 2MB SPIFFS)
// https://www.ebay.com/itm/394939269343
// DIY
//---------------------------------------------------
#define PRO2ESP32LOLINS2MINI 60    // DRV8825 + FSM

//---------------------------------------------------
// target = ESP32 Pico-D4 
// Requires a custom configuration file
// DIY
//---------------------------------------------------
#define PRO2ESP32TMC2209LGTM 61    // LilyGo T-Motor + TMC2209 (Eric Harant)

//---------------------------------------------------
// XIAO ESP32C3 from Seeed Studio
// Target = XIAO_ESP32C3
// Partition Scheme = NO OTA (2MB APP, 2MB SPIFFS)
// DIY
//---------------------------------------------------
#define PRO2ESP32TMC2209XIAOC3 62  // TMC2209 (Eric Harant)


//---------------------------------------------------
// DRIVER CHIPS
//---------------------------------------------------
#define CL42T     1    // FSM
#define DRV8825   2    // SM1..32
#define L298N     3    // SM1..2
#define ST6128    4    // FSM
#define TMC2209   5    // SM0..256
#define TMC2225   6    // SM0..256
#define ULN2003   7    // SM1..2
#define L293DMINI 8    // SM1..2  to be deprecated
#define L9110S    9    // SM1..2  to be deprecated


//---------------------------------------------------
// myFP2ESP32: RESERVED FOR FUTURE BOARDS
//---------------------------------------------------
// 260 - 298


//---------------------------------------------------
// DEPRECATED BOARDS. DO NOT USE THESE BOARD NUMBERS
//---------------------------------------------------
// PRO2EDRV8825BIG
// PRO2ESP32L293DMINI
// PRO2ESP32L9110S

#endif  // #ifndef myBoardDefs_h

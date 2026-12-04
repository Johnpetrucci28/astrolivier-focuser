// -------------------------------------------------------------------------
// myFP2E32Dev TMC2208/2225 STEPPER DRIVER SETTINGS
// © Robert Brown 2020-2026.
// © Holger Manz 2020-2021. 
// © Paul Porters 2021-2022.
// All Rights Reserved.
// tmcstepper_defines.h
// -------------------------------------------------------------------------


// ----------------------------------------------------------------------
// TMCxxxx DEFINES
// ----------------------------------------------------------------------
// These values are in ControllerData and managed using HPSW page
#define STALL_VALUE     100  // [0... 255]
#define TMC2209CURRENT  600  // 600mA for 8HS15-0604S NEMA8 stepper motor
#define TMC2225CURRENT  300  // 300mA for stepper NEMA motor

// NOTE
// The TMCxxxx PCB uses Serial2 to communicate with the TMC chip, 
// set Motor current, Step Mode, Stall Guard, Interpolation


// DO NOT CHANGE
#define TMCSERIAL_TXD	
#define TMCSERIAL_RXD	

#define TMC2225SPEED   57600
#define TMC2209SPEED   57600

#define TOFF_VALUE          4      // [1... 15]
#define R_SENSE             0.11f  // Match to your driver
#define DRIVER_ADDRESS      0b00   // TMC2209 Driver address according to MS1 and MS2
#define DRIVER_ADDRESSLGTM  0b11   // TMC2209 Driver address for LilyGo TM Motor
#define LGTM_SW_RX 			26     // LiLyGo T-Motor SoftwareSerial receive pin
#define LGTM_SW_TX 			27     // LiLyGo T-Motor SoftwareSerial transmit pin

// NOTES
// SilentStepStick series use 0.11
// UltiMachine Einsy and Archim2 boards use 0.2
// Panucatt BSD2660 uses 0.1
// Watterott TMC5160 uses 0.075

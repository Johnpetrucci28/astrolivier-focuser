// ------------------------------------------------------------------------------------------
// myfocuser OLED  Test Program for 0.49" display
// ------------------------------------------------------------------------------------------
//
// (c) Copyright Robert Brown 2014-2017. All Rights Reserved.
// The schematic, code and ideas for myFocuser are released into the public domain. Users are free to implement these but
// may NOT sell this project or projects based on this project for commercial gain without express written permission
// granted from the author. Schematics, Code, Firmware, Ideas, Applications, Layout are protected by Copyright Law.
// Permission is NOT granted to any person to redistribute, market, manufacture or sell for commercial gain the myFocuser
// products, ideas, circuits, builds, variations and units described or discussed herein or on this site.
// Permission is granted for personal and Academic/Educational use only.
// ------------------------------------------------------------------------------------------

#include <Arduino.h>
#include <Wire.h>                // needed for I2C, installed when installing the Arduino IDE
#include <mySSD1306Ascii.h>      // oled
#include <mySSD1306AsciiWire.h>  // oled

// Arduino I2C pins
#define OLED_SDA A4  // connected to SDA pin on OLED
#define OLED_SCL A5  // connected to SCL pin on OLED, and connect OLED VCC pin to 5V and OLED GND pin to GND
// Connect OLED VCC pin to 5V and OLED GND pin to GND

// ESP32 Pins
#define I2CDATAPIN 21
#define I2CCLKPIN 22
#define PRO2ESP32LOLINS2MINI_I2CDATA 33
#define PRO2ESP32LOLINS2MINI_I2CLOCK 35
#define PRO2ESP32TMC2209LGTM_I2CDATA 22  //  LiLYGO T-Motor TMC2209
#define PRO2ESP32TMC2209LGTM_I2CLOCK 21  //  LiLYGO T-Motor TMC2209

// I2C Address of display
#define I2C_ADDRESS 0x3C

// Create the display
SSD1306AsciiWire myoled;

// Setup
void setup() {
  Serial.begin(9600);

  // Ad:\Documents\Arduino\libraries\myOLED\src\mySSD1306init.hrduino Nano-Uno
  Wire.begin();  // Setup the OLED

  // ESP32
  // Wire.begin(I2CDATAPIN, I2CCLKPIN);

  myoled.begin(&OLED64x32, I2C_ADDRESS);
  myoled.set400kHz();
  //myoled.setFont(Adafruit5x7);
  //myoled.setFont(Open_Sans_Regular_06x09);

  myoled.clear();            // clrscr OLED
  myoled.Display_Normal();   // black on white
  myoled.Display_On();       // display ON
  myoled.Display_Rotate(0);  // portrait, not rotated
  myoled.Display_Bright();
}

// Main Loop
void loop() {
  // The screen size is 64 x 32 ; 8x8 chars would be 8 chars across and 4 lines

//#include "Stang_05x07.h"
//#include "System_05x07.h"
//#include "Tiny_04x06.h"
//#include "Tiny_08x16.h"
//#include "utf8_10x16.h"
//#include "X11_06x14.h"
//#include "X11_bold_06x14.h"

  myoled.clear();
  myoled.set1X();
  myoled.setFont(Stang_05x07);
  myoled.println("Stang");
  myoled.println("05x07");

  delay(4000);

  myoled.clear();
  myoled.set1X();
  myoled.setFont(System_05x07);
  myoled.println("System");
  myoled.println("05x07");

  delay(4000);

  myoled.clear();
  myoled.set1X();
  myoled.setFont(Tiny_04x06); // stuffed
  myoled.println("Tiny");
  myoled.println("04x06");

  delay(4000);

  myoled.clear();
  myoled.setFont(Tiny_08x16);   // stuffed
  myoled.println("Tiny");
  myoled.println("08x16");

  delay(4000);

  myoled.clear();
  myoled.setFont(utf8_10x15);
  myoled.println("utf8");
  myoled.println("10x15");

  delay(4000);

  myoled.clear();
  myoled.setFont(X11_06x14);
  myoled.println("X11");
  myoled.println("06x14");

  delay(4000);

  myoled.clear();
  myoled.setFont(X11_bold_06x14);
  myoled.println("X11-Bold");
  myoled.println("07x14");

  delay(4000);

}

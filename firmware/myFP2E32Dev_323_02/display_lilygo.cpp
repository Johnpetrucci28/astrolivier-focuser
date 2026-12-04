// -------------------------------------------------------
// LILYGO 0.49" 64x32 OLED DISPLAY CLASS METHODS
// © buydisplay.com, EastRising Technology Co.,LTD
// https://www.buydisplay.com/i2c-white-0-49-inch-oled-display-module-64x32-arduino-raspberry-pi
// -------------------------------------------------------


// -------------------------------------------------------
// myFP2E32Dev DISPLAY CLASS METHODS
// Modified R Brown, Jan 2026
// display_lilygo.cpp
// Size = 10,344
// Data = 8 bytes
// -------------------------------------------------------
// These files (display_lilygo.cpp and display_lilygo.h)
// were created for the myFP2ESP32 project which converted
// the buydisplay.com sample code into an actual useable
// class library that has extra fonts and methods to
// significantly expand the funtionality of that original
// sample code.
// -------------------------------------------------------

#include <Arduino.h>
#include <Wire.h>
#include "config.h"

#if defined(DISPLAYTYPE)
#if (DISPLAYTYPE == LILYGO_OLED6432)

// Icons
#include "boot.xbm"
#include "duck.xbm"
#include "halt.xbm"
#include "motor0.xbm"
#include "motor1.xbm"
#include "reboot.xbm"
#include "stop.xbm"
#include "temp.xbm"
#include "wifi.xbm"


// -------------------------------------------------------
// EXTERNS
// -------------------------------------------------------
#include "controller_data.h"
extern CONTROLLER_DATA* ControllerData;

#include "tcpip_server.h"
extern TCPIP_SERVER* tcpipsrvr;

extern int _display_type;


// ------------------------------------------------------
// DEBUGGING
// CAUTION: DO NOT ENABLE DEBUGGING INFORMATION
// ------------------------------------------------------
// To see debug messages
//    uncomment DRVBRD_PRINT 1 below
//    reprogram controller
//    Enable and Start Debug Server
//    If output is to Port,
//        Use myDebugLogger (app) set to TCP/IP interface
//    If output is to Serial,
//        Use myDebugLogger set to Serial interface
// ------------------------------------------------------
// Remove comment below to enable messages
//#define DISPLAYLILYGO_PRINT 1

#ifdef DISPLAYLILYGO_PRINT
#define displaymsg_print(fmt) dbgsrvr_print(fmt)
#define displaymsg_println(fmt) dbgsrvr_println(fmt)
#else
#define displaymsg_print(fmt)
#define displaymsg_println(fmt)
#endif


// -------------------------------------------------------
// DEFINES
// -------------------------------------------------------
#define DISPLAY_OFF         0xAE   // turn off display
#define DISPLAY_ON          0xAF   // turn on display
#define DISPLAY_NORMAL      0xA6   // normal brightness
#define DISPLAY_BOLD        0xFF   // maximum brightness
#define DISPLAY_DIM         0x00   // minimum brightness
#define DISPLAY_INVERSE     0xA7   // invert entire display
#define DISPLAY_SETCONTRAST 0x81   // cmd to set brightness

#define IIC_CMD 0X00
#define IIC_RAM 0X40

#define command(Reg) I2C_Write_Byte(Reg, IIC_CMD)
#define data(Data) I2C_Write_Byte(Data, IIC_RAM)

#include "display_lilygo.h"


// -------------------------------------------------------
// CLASS
// -------------------------------------------------------
LILYGO_DISPLAY::LILYGO_DISPLAY(uint8_t addr, int sdapin, int sclpin)
  : _addr(addr), _sda(sdapin), _scl(sclpin) {
  _found = NOT_FOUND;
}


// -------------------------------------------------------
// START DISPLAY
// -------------------------------------------------------
bool LILYGO_DISPLAY::start() {
  displaymsg_print(Displaymsg);
  displaymsg_println(__func__);

  // prevent any attempt to start if already started
  if (display_status == STATUS_RUNNING) {
    displaymsg_println(T_RUNNING);
    return STATUS_RUNNING;
  }

  _found = NOT_FOUND;

  // if disabled then do not start
  if (ControllerData->get_display_enable() == STATE_DISABLED) {
    return STATE_DISABLED;
  }

  // check if display is present
  Wire.beginTransmission(_addr);
  if (Wire.endTransmission() != 0) {
    _found = NOT_FOUND;
    displaymsg_println(T_NOTFOUND);
    return _found;
  } else {
    _found = FOUND;
    displaymsg_println(T_FOUND);
    Wire.begin(_sda, _scl);
    off();

    I2C_Write_Byte(0xd5, IIC_CMD);  //--set display clock divide ratio/oscillator frequency
    I2C_Write_Byte(0x80, IIC_CMD);  //--set divide ratio
    I2C_Write_Byte(0xa8, IIC_CMD);  //--set multiplex ratio
    I2C_Write_Byte(0x1f, IIC_CMD);  //--1/32 duty
    I2C_Write_Byte(0xd3, IIC_CMD);  //-set display offset
    I2C_Write_Byte(0x00, IIC_CMD);  //-not offset
    I2C_Write_Byte(0x8d, IIC_CMD);  //--set Charge Pump enable/disable
    I2C_Write_Byte(0x14, IIC_CMD);  //--set(0x10) disable
    I2C_Write_Byte(0x40, IIC_CMD);  //--set start line address

    Normal();

    I2C_Write_Byte(0xa4, IIC_CMD);  // Disable Entire Display On
    I2C_Write_Byte(0xa1, IIC_CMD);  //--set segment re-map 128 to 0
    I2C_Write_Byte(0xC8, IIC_CMD);  //--Set COM Output Scan Direction 64 to 0
    I2C_Write_Byte(0xda, IIC_CMD);  //--set com pins hardware configuration
    I2C_Write_Byte(0x12, IIC_CMD);
    I2C_Write_Byte(0x81, IIC_CMD);  //--set contrast control register
    I2C_Write_Byte(0xcf, IIC_CMD);
    I2C_Write_Byte(0xd9, IIC_CMD);  //--set pre-charge period
    I2C_Write_Byte(0xf1, IIC_CMD);
    I2C_Write_Byte(0xdb, IIC_CMD);  //--set vcomh
    I2C_Write_Byte(0x40, IIC_CMD);

    _display_screen_status == DisplayOn;
    displaymsg_println(T_RUNNING);
    on();
  }
  return _found;
}

// --------------------------------------------------------
// STOP DISPLAY
// --------------------------------------------------------
void LILYGO_DISPLAY::stop(void) {
  displaymsg_print(Displaymsg);
  displaymsg_println(__func__);

  if (display_status == STATUS_RUNNING) {
    clear();
  }
  displaymsg_println(TUC_STOP);
  displaymsg_println(LilyGoDisplaymsg);
  display_status = STATUS_STOPPED;
  _found = NOT_FOUND;
}


// --------------------------------------------------------
// DISPLAY CLEAR
// --------------------------------------------------------
void LILYGO_DISPLAY::clear() {
  if (display_status == STATUS_RUNNING) {
    int i;
    for (i = 0; i < WIDTH * HEIGHT / 8; i++) {
      oled_buf[i] = 0;
    }
    display();
  }
}

// --------------------------------------------------------
// DISPLAY OFF
// --------------------------------------------------------
void LILYGO_DISPLAY::off(void) {
  if (display_status == STATUS_RUNNING) {
    I2C_Write_Byte(DISPLAY_OFF, IIC_CMD);
    _display_screen_status = DisplayOff;
  }
}

// --------------------------------------------------------
// DISPLAY ON
// --------------------------------------------------------
void LILYGO_DISPLAY::on(void) {
  if (display_status == STATUS_RUNNING) {
    I2C_Write_Byte(DISPLAY_ON, IIC_CMD);
    _display_screen_status = DisplayOn;
  }
}
// --------------------------------------------------------
// DISPLAY NORMAL
// --------------------------------------------------------
void LILYGO_DISPLAY::Normal(void) {
  if (display_status == STATUS_RUNNING) {
    I2C_Write_Byte(DISPLAY_NORMAL, IIC_CMD);
  }
}

// --------------------------------------------------------
// DISPLAY BOLD
// --------------------------------------------------------
void LILYGO_DISPLAY::Bold(void) {
  if (display_status == STATUS_RUNNING) {
    setContrast(DISPLAY_BOLD);
  }
}

// --------------------------------------------------------
// DISPLAY DIM
// --------------------------------------------------------
void LILYGO_DISPLAY::Dim(void) {
  if (display_status == STATUS_RUNNING) {
    setContrast(DISPLAY_DIM);
  }
}

// --------------------------------------------------------
// DISPLAY INVERT
// --------------------------------------------------------
void LILYGO_DISPLAY::Inverse() {
  if (display_status == STATUS_RUNNING) {
    I2C_Write_Byte(DISPLAY_INVERSE, IIC_CMD);
  }
}

// --------------------------------------------------------
// DISPLAY SET CONTRAST
// --------------------------------------------------------
void LILYGO_DISPLAY::setContrast(uint8_t value) {
  if (display_status == STATUS_RUNNING) {
    I2C_Write_Byte(value, DISPLAY_SETCONTRAST);
  }
}

// --------------------------------------------------------
// UPDATE DISPLAY PAGE
// --------------------------------------------------------
void LILYGO_DISPLAY::update(long fposition) {
    draw_main_update(fposition);
}

// --------------------------------------------------------
// UPDATE POSITION
// Focuser is moving
// --------------------------------------------------------
void LILYGO_DISPLAY::update_position(long fposition) {
    char t_buff[10];

    clear();
    if (tcpipsrvr->get_clients()) {
      // clear buff
      for (int i = 0; i < 10; i++) {
        t_buff[i] = 0;
      }

      // Font1612, size 12, width 12, height 16,
      // fill buff with position
      snprintf(t_buff, sizeof(t_buff), "%ld", fposition);
      drawStr(0, 0, t_buff, 12, 1);
      display();
    } 
}


// --------------------------------------------------------
// DRAW ICON
// --------------------------------------------------------
bool LILYGO_DISPLAY::draw_icon(DisplayIcon newicon, int x, int y) {
  displaymsg_print(Displaymsg);
  displaymsg_println(__func__);

  switch(newicon) {
    case iboot:
      displaymsg_println("boot");
      drawBitmap(x, y, iboots2, iboots2_width, iboots2_height);
      display();
      break;

    case iduck:
      displaymsg_println("duck");
      drawBitmap(x, y, iduck1, iduck1_width, iduck1_height);
      display();
      break;

    case ihalt:
      displaymsg_println("halt");
      drawBitmap(x, y, ihalt1, ihalt1_width, ihalt1_height);
      display();
      break;

    case imotor0:
      displaymsg_println("motor0");
      drawBitmap(x, y, imotor00, imotor00_width, imotor00_height);
      display();
      break;

      case imotor1:
      displaymsg_println("motor1");
      drawBitmap(x, y, imotor11, imotor11_width, imotor11_height);
      display();
      break;
      
    case ireboot:
      displaymsg_println("reboot");
      drawBitmap(x, y, ireboot1, ireboot1_width, ireboot1_height);
      display();
      break;

    case istop:
      displaymsg_println("stop");
      drawBitmap(x, y, istop1, istop1_width, istop1_height);
      display();
      break;

    case itemp:
      displaymsg_println("temp");
      drawBitmap(x, y, itemp1, itemp1_width, itemp1_height);
      display();
      break;

    case iwifi:
      displaymsg_println("wifi");
      drawBitmap(x, y, iwifi1, iwifi1_width, iwifi1_height);
      display();
      break;

    default:
      displaymsg_println("Error, invalid Icon");
      return false;
      break;
  }
  return true;
}


// --------------------------------------------------------
// DRAW MAIN UPDATE DISPLAY PAGE
// Interval is controlled by task timer
// --------------------------------------------------------
void LILYGO_DISPLAY::draw_main_update(long fposition) {
    static int pg = 1;

    clear();
    switch (pg) {
      case 1: page1(fposition); break;
      case 2: page2(); break;
      default: page1(fposition); break;
    }
    pg++;
    if (pg > 2) {
      pg = 1;
    }
}

// --------------------------------------------------
// Position
// --------------------------------------------------
void LILYGO_DISPLAY::page1(long fposition) {
  char t_buff[10];

  // Font1612
  // Height 16 Width 12, 2 rows, 5 chars perline
  // 12345 (Position 0..99999)
  // check if there is a client connected
  if (tcpipsrvr->get_clients() == false) {
    // no client connected, shut down display
    clear();
    drawStr(0, 0, _offline, 12, 1);
    drawStr(0, 16, "LilyGo", 12, 1);
    display();
  } else {
    // tcp/ip client is connected
    // clear buff
    for (int i = 0; i < 10; i++) {
      t_buff[i] = 0;
    }

    // Font1612, size 12, width 12, height 16,
    // fill buff with position
    snprintf(t_buff, sizeof(t_buff), "%ld", fposition);
    drawStr(0, 0, t_buff, 12, 1);

    // Font1206, size 6, width 6, height 12, 
    // 2 lines, chars per line = 64/6 = 10
    drawStr(0, 16, Controller_IP, 6, 1);
    display();
  }
}

// --------------------------------------------------
// temperature
// --------------------------------------------------
void LILYGO_DISPLAY::page2() {
    clear();
    drawXBitmap(0, 0, itemp1, itemp1_width, itemp1_height);
    // temperature, Font1206
    String tmp = String(temp, 2);
    const char* t = tmp.c_str();
    drawStr(0, 16, t, 6, 1);
    display();
}

// --------------------------------------------------------
// DISPLAY MSG
// Font 1608, size 8, 2 rows, 8 chars per row
// --------------------------------------------------------
void LILYGO_DISPLAY::showmsg(const char *txtmsg) {
  clear();
  drawStr(0, 0, txtmsg, 8, 1);
  display();
}

// --------------------------------------------------------
// DISPLAY SET DRAW STRING
// --------------------------------------------------------
void LILYGO_DISPLAY::drawStr(uint8_t x, uint8_t y, const char* pString, uint8_t Size, uint8_t Mode) {
  if (display_status == STATUS_RUNNING) {
    while (*pString != '\0') {
      if (x > (WIDTH - Size / 2)) {
        x = 0;
        y += Size;
        if (y > (HEIGHT - Size)) {
          y = x = 0;
        }
      }
      drawChar(x, y, *pString, Size, Mode);
      x += Size / 2;
      pString++;
    }
  }
}

// --------------------------------------------------------
// DISPLAY SET DRAW STRING v2
// Size is 6 or 8 for chars
// Size is 12 or 16 for numbers
// --------------------------------------------------------
void LILYGO_DISPLAY::drawStr2(uint8_t x, uint8_t y, const char* pString, uint8_t Size, uint8_t Mode) {
  if (display_status == STATUS_RUNNING) {
    while (*pString != '\0') {
      if (x > (WIDTH - Size / 2)) {
        x = 0;
        y += Size;
        if (y > (HEIGHT - Size)) {
          y = x = 0;
        }
      }
      switch (Size) {
        case 6:  // Font1206, size 6, 2 rows, 10 chars per row
          drawChar1206(x, y, *pString, 6, Mode);
          x += Size / 2;
          pString++;
          break;
        case 8:  // Font 1608, size 8, 2 rows, 8 chars per row
          drawChar1608(x, y, *pString, 8, Mode);
          x += Size / 2;
          pString++;
          break;
        case 12:  // Font1612, size 12, 2 rows, 5 nums per row
          drawChar1612(x, y, *pString);
          x += Size / 2;
          pString++;
          break;
        case 16:  // Font3216, size 16, 1 row, 4 nums per row
          drawchar3216(x, y, *pString);
          x += Size / 2;
          pString++;
          break;
        default:
          drawChar1612(x, y, *pString);
          x += Size / 2;
          pString++;
          break;
      }
    }
  }
}


// --------------------------------------------------------
// DISPLAY SHOW DISPLAY
// --------------------------------------------------------
void LILYGO_DISPLAY::display() {
  if (display_status == STATUS_RUNNING) {
    for (uint8_t page = 0; page < PAGES; page++) {
      I2C_Write_Byte((0xB0 + page), IIC_CMD);  // set page address
      I2C_Write_Byte(0x00, IIC_CMD);  // set low column address
      I2C_Write_Byte(0x12, IIC_CMD);  // set high column address
      for (uint8_t i = 0; i < WIDTH; i++) {
        I2C_Write_Byte(oled_buf[i + page * WIDTH], IIC_RAM);
      }
    }
  }
}

// --------------------------------------------------------
// DISPLAY SET PIXEL
// --------------------------------------------------------
void LILYGO_DISPLAY::drawPixel(int x, int y, char color) {
  if (display_status == STATUS_RUNNING) {
    if (x > WIDTH || y > HEIGHT) { 
      return;
    }
    if (color) {
      oled_buf[x + (y / 8) * WIDTH] |= 1 << (y % 8);
    } else {
      oled_buf[x + (y / 8) * WIDTH] &= ~(1 << (y % 8));
    }
  }
}

// --------------------------------------------------------
// DISPLAY DRAW BITMAP
// --------------------------------------------------------
void LILYGO_DISPLAY::drawBitmap(uint8_t x, uint8_t y, const uint8_t* pBmp, uint8_t bmWidth, uint8_t bmHeight) {
  if (display_status == STATUS_RUNNING) {
    uint8_t byteWidth = (bmWidth + 7) / 8;
    for (uint8_t j = 0; j < bmHeight; j++) {
      for (uint8_t i = 0; i < bmWidth; i++) {
        if (pgm_read_byte(pBmp + j * byteWidth + i / 8) & (128 >> (i & 7))) {
          drawPixel(x + i, y + j, 1);
        }
      }
    }
  }
}

// --------------------------------------------------------
// DRAW XBM BitMap
// Draw a PROGMEM XBitmap
// From Adafruit Adafruit_GFX_Library
// x          Top left corner x coordinate
// y          Top left corner y coordinate
// bitmap     byte array with monochrome bitmap
// bmWidth    Width of bitmap in pixels
// bmHeight   Height of bitmap in pixels
// --------------------------------------------------------
void LILYGO_DISPLAY::drawXBitmap(uint8_t x, uint8_t y, const uint8_t bitmap[], uint8_t bmWidth, uint8_t bmHeight) {
  uint8_t byteWidth = (bmWidth + 7) / 8;  // Bitmap scanline pad = whole byte
  uint8_t b = 0;

  for (uint8_t j = 0; j < bmHeight; j++, y++) {
    for (uint8_t i = 0; i < bmWidth; i++) {
      if (i & 7) {
        b >>= 1;
      } else {
        b = pgm_read_byte(&bitmap[j * byteWidth + i / 8]);
      }
      // Nearly identical to drawBitmap(), only the bit order
      // is reversed here (left-to-right = LSB to MSB):
      if (b & 0x01) {
        drawPixel(x + i, y, 1);
      }
    }
  }
}

// --------------------------------------------------------
// DISPLAY DRAW CHAR
// --------------------------------------------------------
void LILYGO_DISPLAY::drawChar(uint8_t x, uint8_t y, char acsii, uint8_t size, uint8_t mode) {
  if (display_status == STATUS_RUNNING) {
    unsigned char y0 = y;
    char temp;
    unsigned char ch = acsii - ' ';
    for (unsigned char i = 0; i < size; i++) {
      if (size == 12) {
        if (mode) {
          temp = pgm_read_byte(&Font1206[ch][i]);
        } else {
          temp = ~pgm_read_byte(&Font1206[ch][i]);
        }
      } else {
        if (mode) {
          temp = pgm_read_byte(&Font1608[ch][i]);
        } else {
          temp = ~pgm_read_byte(&Font1608[ch][i]);
        }
      }

      for (unsigned char j = 0; j < 8; j++) {
        if (temp & 0x80) {
          drawPixel(x, y, 1);
        } else {
          drawPixel(x, y, 0);
        }
        temp <<= 1;
        y++;
        if ((y - y0) == size) {
          y = y0;
          x++;
          break;
        }
      }
    }
  }
}

// --------------------------------------------------------
// DISPLAY CHAR 12x06
// --------------------------------------------------------
void LILYGO_DISPLAY::drawChar1206(uint8_t x, uint8_t y, char acsii, uint8_t size, uint8_t mode) {
  if (display_status == STATUS_RUNNING) {
    unsigned char y0 = y;
    char temp;
    unsigned char ch = acsii - ' ';
    for (unsigned char i = 0; i < size; i++) {
      if (mode) {
        temp = pgm_read_byte(&Font1206[ch][i]);
      } else {
        temp = ~pgm_read_byte(&Font1206[ch][i]);
      }

      for (unsigned char j = 0; j < 8; j++) {
        if (temp & 0x80) {
          drawPixel(x, y, 1);
        } else {
          drawPixel(x, y, 0);
        }
        temp <<= 1;
        y++;
        if ((y - y0) == size) {
          y = y0;
          x++;
          break;
        }
      }
    }
  }
}

// --------------------------------------------------------
// DISPLAY CHAR 16x08, size 8
// --------------------------------------------------------
void LILYGO_DISPLAY::drawChar1608(uint8_t x, uint8_t y, char acsii, uint8_t size, uint8_t mode) {
  if (display_status == STATUS_RUNNING) {
    unsigned char y0 = y;
    char temp;
    unsigned char ch = acsii - ' ';
    for (unsigned char i = 0; i < size; i++) {
      if (mode) {
        temp = pgm_read_byte(&Font1608[ch][i]);
      } else {
        temp = ~pgm_read_byte(&Font1608[ch][i]);
      }

      for (unsigned char j = 0; j < 8; j++) {
        if (temp & 0x80) {
          drawPixel(x, y, 1);
        } else {
          drawPixel(x, y, 0);
        }
        temp <<= 1;
        y++;
        if ((y - y0) == size) {
          y = y0;
          x++;
          break;
        }
      }
    }
  }
}

// --------------------------------------------------------
// DISPLAY DRAW NUM 16x12
// --------------------------------------------------------
void LILYGO_DISPLAY::drawChar1612(uint8_t x, uint8_t y, char chChar) {
  if (display_status == STATUS_RUNNING) {
    uint8_t chTemp = 0, y0 = y, chMode = 0;

    for (uint8_t i = 0; i < 32; i++) {
      chTemp = pgm_read_byte(&Font1612[chChar - 0x30][i]);
      for (uint8_t j = 0; j < 8; j++) {
        chMode = chTemp & 0x80 ? 1 : 0;
        drawPixel(x, y, chMode);
        chTemp <<= 1;
        y++;
        if ((y - y0) == 16) {
          y = y0;
          x++;
          break;
        }
      }
    }
  }
}

// --------------------------------------------------------
// DISPLAY DRAW NUM 32x16, size 16
// --------------------------------------------------------
void LILYGO_DISPLAY::drawchar3216(uint8_t x, uint8_t y, char chChar) {
  if (display_status == STATUS_RUNNING) {
    uint8_t chTemp = 0, y0 = y, chMode = 0;

    for (uint8_t i = 0; i < 64; i++) {
      chTemp = pgm_read_byte(&Font3216[chChar - 0x30][i]);
      for (uint8_t j = 0; j < 8; j++) {
        chMode = chTemp & 0x80 ? 1 : 0;
        drawPixel(x, y, chMode);
        chTemp <<= 1;
        y++;
        if ((y - y0) == 32) {
          y = y0;
          x++;
          break;
        }
      }
    }
  }
}

// --------------------------------------------------------
// I2C_Write_Byte SEND CMDS TO DISPLAY DRIVER CHIP
// --------------------------------------------------------
void LILYGO_DISPLAY::I2C_Write_Byte(uint8_t value, uint8_t Cmd) {
  uint8_t Addr = 0x3c;
  Wire.beginTransmission(Addr);
  Wire.write(Cmd);
  Wire.write(value);
  Wire.endTransmission();
}


#endif  // #if (DISPLAYTYPE == LILYGO_OLED6432)
#endif  // #if defined(DISPLAYTYPE)

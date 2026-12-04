/*
 * allFonts.h font header for GLCD library 
 * The fonts listed below will be available in a sketch if this file is included
 *
 * If you create your own fonts you can add the header to this file
 *
 * Note that the build environment only holds a font in Flash if its selected 
 * so there is no penalty to including a font file here if its not used 
 */

#ifndef _allmyFonts_h_
#define _allmyFonts_h_

#ifdef __AVR__
//#include <avr/pgmspace.h>
/** declare a font for AVR. */
#define GLCDFONTDECL(_n) static const uint8_t __attribute__ ((progmem))_n[]
#define readFontByte(addr) pgm_read_byte(addr)
#else  // __AVR__
/** declare a font. */
#define GLCDFONTDECL(_n) static const uint8_t _n[]
/** Fake read from flash. */
#define readFontByte(addr) (*(const unsigned char *)(addr))
#endif  // __AVR__

//------------------------------------------------------------------------------

// Font Indices
#define FONT_LENGTH			0
#define FONT_FIXED_WIDTH	2
#define FONT_HEIGHT			3
#define FONT_FIRST_CHAR		4
#define FONT_CHAR_COUNT		5
#define FONT_WIDTH_TABLE	6


// FONTS PASSED-VERIFIED
#include "Adafruit_05x07.h"

//#include "BigNumbers_14x24.h"

//#include "CalBlk_28x36.h"
//#include "Callibri_10x10.h"
//#include "Callibri_10x11.h"
//#include "Callibri_10x14.h"
//#include "Callibri_10x15.h"
//#include "Callibri_bold_10x11.h"
//#include "Callibri_italic_10x11.h"
//#include "CalLite_10x25.h"
//#include "Cooper_10x19.h"
//#include "Cooper_10x21.h"
//#include "Cooper_10x26.h"
//#include "Corsiva_10x11.h"
//#include "cp437font_08x08.h"

//#include "fixednums_07x15.h"
//#include "fixednums_08x16.h"
//#include "fixednums_15x31.h"
//#include "fixed_bold_10x15.h"

//#include "Iain_05x07.h"

//#include "lcd_05x07.h"
//#include "lcdnums_12x16.h"
//#include "lcdnums_14x24.h"

//#include "MediumNumbers_12x10.h"

//#include "Roosewood_10x22.h"
//#include "Roosewood_10x26.h"

//#include "Small_06x08.h"
//#include "Stang_05x07.h"
//#include "System_05x07.h"

//#include "TimesNewRoman_10x13.h"
//#include "TimesNewRoman_italic_10x13.h"
//#include "TimesNewRoman_10x16.h"
//#include "TimesNewRoman_bold_10x16.h"
//#include "TimesNewRoman_italic_10x16.h"

//#include "Tiny_05x07.h"
//#include "Tiny_06x08.h"

//#include "utf8_10x15.h"

//#include "Verdana_10x12.h"
//#include "Verdana_bold_10x12.h"
//#include "Verdana_digits_10x24.h"
//#include "Verdana_italic_10x12.h"

//#include "Wendy_03x05.h"

//#include "X11_06x14.h"
//#include "X11_bold_06x14.h"

//#include "ZevvPeep_07x14.h"

#endif


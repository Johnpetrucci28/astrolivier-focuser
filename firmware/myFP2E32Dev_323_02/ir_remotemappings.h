// -------------------------------------------------------
// myFP2E32Dev INFRA RED REMOTE MAPPINGS
// © Robert Brown 2014-2026. All Rights Reserved.
// © Holger M, 2019-2021. All Rights Reserved.
// irremotemappings.h
// -------------------------------------------------------

#ifndef myIRremotemappings_h
#define myIRremotemappings_h

// -------------------------------------------------------
// Includes
// -------------------------------------------------------
#include <Arduino.h>

// -------------------------------------------------------
// KEYMAPPINGS
// This file contains mappings for the IRremote keys
// -------------------------------------------------------

// IR REMOTE HAND CONTROLLER
// 7 rows of 3 keys

// IRREMOTE BUTTONS 	MAPPED TO CONTROLLER FUNCTIONS		
// CH-    CH    CH+		SLOW 		MED 		FAST
// |<<    >>|   >||		P0(5000) 	P1(1000) 	P2(2000)
//  -      +     EQ 	IN -100		--- 		OUT +100
//  0     100+  200+	HOME(0)		P3(3000) 	P4(4000)
//  1      2     3 		IN -1 		---			OUT +1
//  4      5     6 		IN -10		---			OUT +10
//  7      8     9 		IN -50		HALT 		OUT +50


// KEY VALUES
// These are the key codes generated when the key is held down
#define KEY_REPEAT 4294967295  
#define KEY_CH 16736925        // CH
#define KEY_CHMINUS 16753245   // CH-
#define KEY_CHPLUS 16769565    // CH+
#define KEY_PREV 16720605      // |<<
#define KEY_NEXT 16712445      // |>>
#define KEY_PLAY 16761405      // |>||
#define KEY_MINUS 16769055     // -
#define KEY_PLUS 16754775      // +
#define KEY_EQUALS 16748655    // EQ
#define KEY_ZERO 16738455      // 0
#define KEY_ONE 16724175
#define KEY_TWO 16718055
#define KEY_THREE 16743045
#define KEY_FOUR 16716015
#define KEY_FIVE 16726215
#define KEY_SIX 16734885
#define KEY_SEVEN 16728765
#define KEY_EIGHT 16730805
#define KEY_NINE 16732845
#define KEY_100PLUS 16750695
#define KEY_200PLUS 16756815


// MAKE A MAP TABLE
// IP_xx is the desired move, preset or motorspeed,
// and is mapped to a key on the IRRemote

// DO NOT CHANGE THE LEFT SIDE, IR_xxxxxx 
// EACH MUST HAVE A UNIQUE VALUE

// Motorspeed mapped to a key
#define IR_SLOW KEY_CHMINUS  
#define IR_MEDIUM KEY_CH
#define IR_FAST KEY_CHPLUS

// Move mapped to a key
// Each must have a unique value
#define IR_IN1 KEY_ONE
#define IR_OUT1 KEY_THREE
#define IR_IN10 KEY_FOUR
#define IR_OUT10 KEY_SIX
#define IR_IN50 KEY_SEVEN
#define IR_OUT50 KEY_NINE
#define IR_IN100 KEY_MINUS
#define IR_OUT100 KEY_EQUALS
#define IR_SETPOSZERO KEY_ZERO

// Presets mapped to a key
// Each must have a unique value
#define IR_PRESET0 KEY_PREV  
#define IR_PRESET1 KEY_NEXT 
#define IR_PRESET2 KEY_PLAY
#define IR_PRESET3 KEY_100PLUS
#define IR_PRESET4 KEY_200PLUS
#define IR_PRESET5 -1  			// -x means not assigned
#define IR_PRESET6 -2
#define IR_PRESET7 -3
#define IR_PRESET8 -4
#define IR_PRESET9 -6

// Halt
#define IR_HALT KEY_EIGHT

#endif

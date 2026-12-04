// -------------------------------------------------------
// myFP2E32Dev TASK TIMER
// © Robert Brown 2020-2026.
// All Rights Reserved.
// tasktimer.h
// Uses GP Timer
// -------------------------------------------------------
#ifndef mytasktimer_h
#define mytasktimer_h


// -------------------------------------------------------
// INCLUDES
// -------------------------------------------------------
#include <Arduino.h>


// -------------------------------------------------------
// DEFINES
// -------------------------------------------------------


// -------------------------------------------------------
// TASK TIMER FLAG STATES
// -------------------------------------------------------
// -1 the flag is disabled, task timer ignores any flag 
// set to -1;
//
// 0 set by a device so task timer can count the elapsed 
// time.
//
// 1 set by task timer when count is reached.
//
// When flag is 1, the device that set the flag to 0 
// should set the flag back to 0 and service the 
// device (update temp, update display etc).
// -------------------------------------------------------

volatile int update_temp_flag;  // if 1 read new temp reading.
volatile int park_flag;         // if 1, begin to park the focuser.
volatile int save_board_flag;   // if 1, save board data to FS.
volatile int save_focuser_flag; // if 1, save controller data to FS.
volatile int save_var_flag;     // if 1, save position+dir to FS.

volatile int update_display_flag;  // if 1, change the display page.
volatile int update_duckdns_flag;  // if 1, update duckdns IP.
volatile SemaphoreHandle_t xtimerSemaphore;


// -------------------------------------------------------
// TASK TIMER MUTEX'S
// -------------------------------------------------------
// for the flag, now its time to update page on display.
portMUX_TYPE displayMux = portMUX_INITIALIZER_UNLOCKED;      
// for updating the actual time delay value display_maxcount.
portMUX_TYPE displaytimeMux = portMUX_INITIALIZER_UNLOCKED;  
portMUX_TYPE parkMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE tempMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE boardMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE cntlrMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE varMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE duckdnsMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE duckdnsTimeMux = portMUX_INITIALIZER_UNLOCKED;
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;


// -------------------------------------------------------
// TASK TIMER CONTROLLER SETTINGS
// -------------------------------------------------------
// Subject to ControllerData->get_displaypagetime()
volatile unsigned int display_maxcount = 40;  // 4s
// Subject to ControllerData->get_parktime()
volatile unsigned int park_maxcount = 1200;   // 120s
volatile unsigned int temp_maxcount = 35;     // 3.5s
volatile unsigned int duckdns_maxcount = 600; // 60s

// DEFAULT CONTROLLER DATA SAVE TIMES
// wait 60s before saving board data to FS
unsigned int const save_board_maxcount = 600;  
// wait 60s before saving controller data to FS
unsigned int const save_cntlr_maxcount = 600;  
// wait 60s before saving position and dir data to FS
unsigned int const save_var_maxcount = 600;    


// -------------------------------------------------------
// PRIVATE
// -------------------------------------------------------
// hardware timer to manage task execution.
hw_timer_t* task_timer = NULL;

unsigned int counter_display;
unsigned int counter_park;
unsigned int counter_temp;
unsigned int counter_board;
unsigned int counter_cntlr;
unsigned int counter_var;
unsigned int counter_duckdns;


// -------------------------------------------------------
// task_100MilliTimer()
// Handle all time intervals associated with sensors, 
// services and the file system.
// Resolution: 100mS.
// -------------------------------------------------------
void IRAM_ATTR task_100MillisecondTimer() {

  // PARK
  portENTER_CRITICAL(&parkMux);
  if (park_flag == 0) {
    counter_park = counter_park + 1;
    if (counter_park > park_maxcount) {
      park_flag = 1;
      counter_park = 0;
    }
  }
  portEXIT_CRITICAL(&parkMux);

  // TEMP Sensor
  portENTER_CRITICAL(&tempMux);
  if (update_temp_flag == 0) {
    counter_temp = counter_temp + 1;
    if (counter_temp > temp_maxcount) {
      update_temp_flag = 1;
      counter_temp = 0;
    }
  }
  portEXIT_CRITICAL(&tempMux);

  // DISPLAY
  portENTER_CRITICAL(&displayMux);
  if (update_display_flag == 0) {
    counter_display = counter_display + 1;
    // displaypagetime in seconds (4), 
    // so * 10 to get to time slices.
    portENTER_CRITICAL(&displaytimeMux);
    if (counter_display > display_maxcount) {
      update_display_flag = 1;
      counter_display = 0;
    }
    portEXIT_CRITICAL(&displaytimeMux);
  }
  portEXIT_CRITICAL(&displayMux);

  // DUCKDNS
  portENTER_CRITICAL(&duckdnsMux);
  if (update_duckdns_flag == 0) {
    counter_duckdns = counter_duckdns + 1;
    // in seconds so * 10 to get to time slices.
    portENTER_CRITICAL(&duckdnsTimeMux);
    if (counter_duckdns > duckdns_maxcount) {
      update_duckdns_flag = 1;
      counter_duckdns = 0;
    }
    portEXIT_CRITICAL(&duckdnsTimeMux);
  }
  portEXIT_CRITICAL(&duckdnsMux);

  // SAVE POSITION/DIRECTION TO FILE cntlr_var.json
  portENTER_CRITICAL(&varMux);
  if (save_var_flag == 0) {
    counter_var = counter_var + 1;
    if (counter_var > save_var_maxcount) {
      save_var_flag = 1;
      counter_var = 1;
    }
  }
  portEXIT_CRITICAL(&varMux);

  // SAVE CONTROLLER DATA TO FILE cntlr_focuser.json
  portENTER_CRITICAL(&cntlrMux);
  if (save_focuser_flag == 0) {
    counter_cntlr = counter_cntlr + 1;
    if (counter_cntlr > save_cntlr_maxcount) {
      save_focuser_flag = 1;
      counter_cntlr = 1;
    }
  }
  portEXIT_CRITICAL(&cntlrMux);

  // SAVE BOARD DATA TO FILE cntlr_board.json
  portENTER_CRITICAL(&boardMux);
  if (save_board_flag == false) {
    counter_board = counter_board + 1;
    if (counter_board > save_board_maxcount) {
      save_board_flag = true;
      counter_board = 1;
    }
  }
  portEXIT_CRITICAL(&boardMux);
}

// -------------------------------------------------------
// SET ALL COUNTERS TO INITIAL VALUES
// -------------------------------------------------------
void init_task_counters() {
  counter_temp = 0;
  counter_display = 0;
  counter_park = 0;
  counter_board = 0;
  counter_cntlr = 0;
  counter_var = 0;
  counter_duckdns = 0;
  // These are dynamic and can change at any time, 
  // * 10 because there are 10 slices within 1s.

  // display page time in seconds, adjusted to time slices.
  display_maxcount = ControllerData->get_display_pagetime() * 10;
  // park time max count in seconds, adjusted to time slices.
  park_maxcount = ControllerData->get_parktime() * 10;
  // duckdns time in seconds, adjusted to time slices.
  duckdns_maxcount = ControllerData->get_duckdns_refreshtime() * 10;  
}

// -------------------------------------------------------
// INITIALISE TASK TIMER
// -------------------------------------------------------
bool init_task_timer() {
  dbgsrvr_print(TUC_START);
  dbgsrvr_println(TskTmrmsg);

  init_task_counters();

  // Set timer frequency to 1Mhz
  task_timer = timerBegin(1000000);

  if (task_timer) {
    timerAttachInterrupt(task_timer, &task_100MillisecondTimer);
    // Set alarm to call handler every 100 milliseconds
    // (100000 micoseconds).
    // timeAlarm (timer_name, timeout val uS, repeat? reload_value
    // timeAlarm also starts the timer.
    timerAlarm(task_timer, 100000, true, 0);
    dbgsrvr_println(T_RUNNING);
    return true;
  } else {
    dbgsrvr_print(T_ERROR);
    dbgsrvr_println(T_STOPPED);
    return false;
  }
}


#endif  // mytasktimer_h

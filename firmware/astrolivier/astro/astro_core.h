// AstrOlivier : commandes communes du focuser (voir astro_core.cpp)
#pragma once
extern const char* ASTRO_BUSY;
bool astro_moving(void);
const char* astro_halt(void);
const char* astro_move_rel(long n);
const char* astro_goto(long p);
const char* astro_jog(int d, long ms);
const char* astro_sync(long p);
const char* astro_speed(long sps);
const char* astro_hold(bool on);
long astro_position(void);
long astro_target(void);
long astro_maxstep(void);
int astro_stepmode(void);
unsigned long astro_sps(void);
bool astro_holding(void);
bool astro_temp(float* t);
int astro_jogdir(void);
void astro_core_loop(void);
void astro_joystick(int joyval, int zero, bool clicked);
void astro_joyinfo(int* val, int* zero, int* clicks);
const char* astro_joyspeed_name(void);
int astro_joyspeed_rpm(void);
extern volatile unsigned long astro_override_us;
void astro_text_cmd(char* line, void (*o)(const char*));
void astro_text_state(void (*o)(const char*));

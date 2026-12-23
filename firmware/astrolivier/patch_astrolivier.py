# Adapte myFP2E32Dev 323_02 a la carte AstrOlivier Focuser (ESP32 30p + A4988 + KY-023)
# usage : python -I patch_astrolivier.py <dossier_sketch_copie> AP|STA|BT
#   AP  = point d'acces Wi-Fi + page telephone     STA = Wi-Fi de la maison
#   BT  = Wi-Fi COUPE : Bluetooth LE (telephone) + USB (ASCOM/NINA)
import sys, os, re
D, MODE = sys.argv[1], sys.argv[2]

def sub(fn, old, new, count=1):
    p = os.path.join(D, fn); s = open(p, encoding='utf-8', errors='surrogateescape').read()
    n = s.count(old)
    assert n == count, f'{fn}: {n} occurrence(s) de {old[:60]!r}'
    s = s.replace(old, new)
    open(p, 'w', encoding='utf-8', errors='surrogateescape', newline='').write(s)

# course du focuser AstrOlivier : 0 a 80000 pas
sub('defines.h', 'const long DEFAULTMAXSTEPS = 20000;', 'const long DEFAULTMAXSTEPS = 80000;')

# ---------------- config.h
sub('config.h', '#define FOCUSER PRO2ESP32TMC2225       // PCB TMC22xx TMC2225 SM1..256',
    '//#define FOCUSER PRO2ESP32TMC2225       // PCB TMC22xx TMC2225 SM1..256')
sub('config.h', '//#define FOCUSER PRO2ESP32DRV8825       // PCB DRV8825     SM1..32',
    '#define FOCUSER PRO2ESP32DRV8825        // AstrOlivier : A4988 sur le brochage DRV8825 (SM1..16)')
sub('config.h', '#define STEPSPERREVOLUTION 10984   // NEMA16 HS13-0604S-PG14 1/4 STEPPED',
    '//#define STEPSPERREVOLUTION 10984   // NEMA16 HS13-0604S-PG14 1/4 STEPPED')
sub('config.h', '//#define STEPSPERREVOLUTION 200    // NEMA17 FULL STEPPED',
    '#define STEPSPERREVOLUTION 200    // NEMA17 FULL STEPPED (AstrOlivier, a ajuster)')
if MODE in ('AP', 'BT'):   # BT : config AP pour compiler, le Wi-Fi n'est jamais demarre
    sub('config.h', '//#define CONTROLLERMODE  ACCESSPOINT', '#define CONTROLLERMODE  ACCESSPOINT')
    sub('config.h', '#define CONTROLLERMODE STATION', '//#define CONTROLLERMODE STATION')
    sub('config.h', '#define WIFICONFIGTYPE READWIFICONFIG', '//#define WIFICONFIGTYPE READWIFICONFIG')
sub('config.h', '//#define IPADDRESSMODE DYNAMICIP', '#define IPADDRESSMODE DYNAMICIP')
sub('config.h', '#define IPADDRESSMODE  STATICIP', '//#define IPADDRESSMODE  STATICIP')
sub('config.h', '//#define DISPLAYTYPE   TEXT_OLED12864\n//#define DRIVERTYPE    _SSD1306_',
    '#define DISPLAYTYPE   TEXT_OLED12864\n#define DRIVERTYPE    _SSD1306_')

# ---------------- noms
sub('defines/app_defines.h', '#define DEFAULT_DEVICENAME  "SVX102T"', '#define DEFAULT_DEVICENAME  "AstrOlivier"')
sub('defines/app_defines.h', '#define DEFAULT_MDNSNAME  "BOBSFP2"', '#define DEFAULT_MDNSNAME  "astrofocus"')
sub('defines/softap_defines.h', 'char myAPSSID[64] = "myfp2esp32ap";', 'char myAPSSID[64] = "AstrOlivier-Focuser";')
sub('defines/softap_defines.h', 'char myAPPASSWORD[64] = "myfp2esp32ap";', 'char myAPPASSWORD[64] = "astrolivier";')
# identifiants d'exemple de l'auteur remplaces par des valeurs neutres (a remplir dans wificonfig.json)
for a, b in (('"myHomeWifi"', '"MON_WIFI"'), ('"xz43k3BsVF"', '"MOT_DE_PASSE"'), ('"FireFox"', '"WIFI_2"'), ('"ClintE79"', '"MOT_DE_PASSE_2"')):
    sub('defines/station_defines.h', a, b)
open(os.path.join(D, 'data', 'wificonfig.json'), 'w', newline='').write(
    '{"mySSID":"MON_WIFI","myPASSWORD":"MOT_DE_PASSE","mySSID_1":"WIFI_2","myPASSWORD_1":"MOT_DE_PASSE_2"}')

# ---------------- carte 44 : A4988 => 1/16 maxi, demarrage 1/4
sub('data/boards/44.json', '"brddrv":"DRV8825"', '"brddrv":"A4988"')
sub('data/boards/44.json', '"maxstepmode":32, "stepmode":1', '"maxstepmode":16, "stepmode":4')

# ---------------- driver_board.cpp
# 1) broches MS1-MS3 jamais passees en sortie (seulement en FSM) => microstep sans effet
sub('driver_board.cpp',
    '    if (myfixedstepmode != -1) {\n      for (int pinnum = 0; pinnum < 4; pinnum++) {',
    '    // AstrOlivier : MS1..MS3 toujours en sortie (sinon digitalWrite est ignore)\n'
    '    {\n      for (int pinnum = 0; pinnum < 4; pinnum++) {')
# 2) table de verite A4988 (differente du DRV8825 pour 1/16, 1/32 inexistant)
sub('driver_board.cpp',
    '''      case STEP16:
        digitalWrite(ControllerData->get_brdboardpins(0), 0);
        digitalWrite(ControllerData->get_brdboardpins(1), 0);
        digitalWrite(ControllerData->get_brdboardpins(2), 1);
        break;
      case STEP32:
        digitalWrite(ControllerData->get_brdboardpins(0), 1);
        digitalWrite(ControllerData->get_brdboardpins(1), 0);
        digitalWrite(ControllerData->get_brdboardpins(2), 1);
        break;''',
    '''      case STEP16:
      case STEP32:  // A4988 : 1/16 maximum (MS1 MS2 MS3 = H H H)
        digitalWrite(ControllerData->get_brdboardpins(0), 1);
        digitalWrite(ControllerData->get_brdboardpins(1), 1);
        digitalWrite(ControllerData->get_brdboardpins(2), 1);
        _stepmode = STEP16;
        break;''')
# 3) joystick 2 : la lecture analogique n'etait pas memorisee => joyval=0 => le focuser rentrait sans arret
sub('driver_board.cpp', '    analogRead(ControllerData->get_brdpb1pin());\n    //drvbrd_print("j2 ");',
    '    joyval = analogRead(ControllerData->get_brdpb1pin());\n    //drvbrd_print("j2 ");')
# 4) bouton du joystick : l'ISR appelait update_joystick2() (analogRead en interruption).
#    Desormais l'ISR ne fait que lever un drapeau ; appui = ARRET du mouvement en cours.
sub('driver_board.cpp', '''void DRIVER_BOARD::set_joystick2_swstate(bool state) {
  _joystick2_swstate = state;
  update_joystick2();
}''', '''void IRAM_ATTR DRIVER_BOARD::set_joystick2_swstate(bool state) {
  _joystick2_swstate = state;
}''')
sub('driver_board.cpp', '''      // user defined code here to handle switch pressed down
      // could be a halt''', '''      // AstrOlivier : appui sur le joystick = HALT
      ftargetPosition = _focuserposition;
      portENTER_CRITICAL(&halt_alertMux);
      halt_alert = true;
      portEXIT_CRITICAL(&halt_alertMux);
      // could be a halt''')
sub('driver_board.cpp', 'extern portMUX_TYPE stepcountMux;\n',
    'extern portMUX_TYPE stepcountMux;\nextern volatile bool halt_alert;\nextern portMUX_TYPE halt_alertMux;\n')

# 5) centre du joystick : 1837 code en dur ; le KY-023 reel au repos peut etre hors de 1837 +/- 300
#    => le focuser bougeait seul. Le centre est mesure au demarrage (voir .ino).
sub('driver_board.cpp', '#define JZEROPOINT 1837  // value read when joystick is centered',
    'int j2zero_cal = 1837;           // AstrOlivier : centre mesure au demarrage\n#define JZEROPOINT j2zero_cal')

# ---------------- reglages par defaut (premier demarrage) : OLED, sonde, joystick 2 actifs
sub('controller_data.cpp', '  // DISPLAY\n  display_enable = STATE_DISABLED;', '  // DISPLAY\n  display_enable = STATE_ENABLED;')
sub('controller_data.cpp', '  tempprobe_enable = STATE_DISABLED;\n  tempcoefficient = 0;', '  tempprobe_enable = STATE_ENABLED;\n  tempcoefficient = 0;')
sub('controller_data.cpp', '  joystick1_enable = STATE_DISABLED;\n  joystick2_enable = STATE_DISABLED;\n\n  // MANAGEMENT',
    '  joystick1_enable = STATE_DISABLED;\n  joystick2_enable = STATE_ENABLED;\n\n  // MANAGEMENT')
# le choix joystick/boutons n'etait jamais restaure au demarrage
ino = [f for f in os.listdir(D) if f.endswith('.ino')][0]
sub(ino, '  driverboard->start(ftargetPosition);\n',
    '  driverboard->start(ftargetPosition);\n'
    '  // AstrOlivier : restaurer joystick / boutons enregistres\n'
    '  // AstrOlivier : joystick 2 charge seulement s\'il est present (VRx au repos ~ milieu de course).\n'
    '  // Sans joystick, l\'entree 34 flotte pres de 0 et le focuser rentrait sans arret.\n'
    '  // La configuration enregistree n\'est pas modifiee : il suffit de brancher le joystick et redemarrer.\n'
    '#if ASTRO_JOYSTICK   // voir astro_core.h (0 = entrees 34 et 35 jamais lues)\n'
    '  if (ControllerData->get_joystick2_enable() == STATE_ENABLED) {\n'
    '    pinMode(ControllerData->get_brdpb1pin(), INPUT);\n'
    '    long jv = 0; int jmin = 4095, jmax = 0;\n'
    '    for (int i = 0; i < 64; i++) {\n'
    '      int r = analogRead(ControllerData->get_brdpb1pin());\n'
    '      jv += r; jmin = min(jmin, r); jmax = max(jmax, r); delay(3);\n'
    '    }\n'
    '    jv /= 64;\n'
    '    extern int j2zero_cal;\n'
    '    bootmsg_print("AstrOlivier : joystick VRx au repos = ");\n'
    '    bootmsg_print(jv);\n'
    '    bootmsg_print(" (ecart ");\n'
    '    bootmsg_print(jmax - jmin);\n'
    '    bootmsg_println(")");\n'
    '    // present = valeur au milieu ET stable (une entree en l\'air derive de plusieurs centaines)\n'
    '    if (jv > 300 && jv < 3800 && (jmax - jmin) < 150) {\n'
    '      j2zero_cal = (int)jv;   // centre mesure au demarrage (ne pas toucher le joystick a la mise sous tension)\n'
    '      driverboard->set_joystick2(STATE_ENABLED);\n'
    '    } else {\n'
    '      bootmsg_print("AstrOlivier : joystick absent (VRx=");\n'
    '      bootmsg_print(jv);\n'
    '      bootmsg_println("), non charge pour cette session");\n'
    '    }\n'
    '  }'
    ' else if (ControllerData->get_joystick1_enable() == STATE_ENABLED) {\n    driverboard->set_joystick1(STATE_ENABLED);\n  }'
    ' else if (ControllerData->get_pushbutton_enable() == STATE_ENABLED) {\n    driverboard->set_pushbuttons(STATE_ENABLED);\n  }\n'
    '#endif\n')
# ---------------- modules AstrOlivier : ecran, commandes communes, joystick continu, USB, page Wi-Fi / Bluetooth
import shutil
ASTRO = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'astro')
files = ['display_text.cpp', 'astro_core.cpp', 'astro_core.h', 'astro_serial.cpp', 'astro_text.cpp']
files += ['astro_ble.cpp'] if MODE == 'BT' else ['astro_ctl.cpp']
for f in files:
    shutil.copy(os.path.join(ASTRO, f), os.path.join(D, f))
radio_start = 'astro_ble_start();' if MODE == 'BT' else 'astro_ctl_start();'
radio_loop = 'astro_ble_loop();' if MODE == 'BT' else 'astro_ctl_loop();'
sub(ino, 'void setup() {', '#include "astro_core.h"\nvoid astro_ctl_start(void);  // AstrOlivier\nvoid astro_ctl_loop(void);\n'
    'void astro_ble_start(void);\nvoid astro_ble_loop(void);\nvoid astro_core_loop(void);\nvoid astro_serial_loop(void);\n\nvoid setup() {')
sub(ino, '  //-------------------------------------------------\n  // TASK TIMER START\n',
    f'  // AstrOlivier : pilotage telephone\n  {radio_start}\n\n'
    '  //-------------------------------------------------\n  // TASK TIMER START\n')
sub(ino, '  // Check TCP/IP Server\n  if (tcpipsrvr_status == STATUS_RUNNING) {',
    f'  // AstrOlivier : commandes communes, USB, telephone\n  astro_core_loop();\n  astro_serial_loop();\n  {radio_loop}\n\n'
    '  // Check TCP/IP Server\n  if (tcpipsrvr_status == STATUS_RUNNING) {')
# rafraichissement ecran : 0,3 s en mouvement, 1 s au repos (ecran sans effacement, pas de scintillement)
sub(ino, '      // Change display_maxcount\n      portENTER_CRITICAL(&displaytimeMux);\n      display_maxcount = pgtime * 10;',
    '      // Change display_maxcount\n      portENTER_CRITICAL(&displaytimeMux);\n      display_maxcount = 3;  // AstrOlivier')
sub(ino, '      // update display_maxcount\n      portENTER_CRITICAL(&displaytimeMux);\n      display_maxcount = pgtime * 10;',
    '      // update display_maxcount\n      portENTER_CRITICAL(&displaytimeMux);\n      display_maxcount = 10;  // AstrOlivier')
sub('tasktimer.h', '  display_maxcount = ControllerData->get_display_pagetime() * 10;',
    '  display_maxcount = 10;  // AstrOlivier : 1 s')

# vitesse : imposee pour le mouvement joystick (astro_override_us), sinon msdelay
sub('driver_board.cpp', '  // drvbrd_print("MSDELAY=");',
    '  if (astro_override_us) curspd = astro_override_us;  // AstrOlivier : vitesse joystick\n  // drvbrd_print("MSDELAY=");')
sub('driver_board.cpp', 'extern portMUX_TYPE stepcountMux;\n', 'extern portMUX_TYPE stepcountMux;\n#include "astro_core.h"\n')
# joystick continu : la lecture est confiee a astro_joystick() (mouvement tant qu'il est pousse,
# clic = vitesse suivante lent 3 / moyen 20 / rapide 200 tr/min)
sub('driver_board.cpp', '    joyval = analogRead(ControllerData->get_brdpb1pin());\n    //drvbrd_print("j2 ");',
    '    joyval = analogRead(ControllerData->get_brdpb1pin());\n'
    '    {  // AstrOlivier : joystick continu\n'
    '      // clic confirme seulement si le bouton est encore appuye (GPIO35 sans pull-up interne)\n'
    '      bool clk = (_joystick2_swstate == STATE_ENABLED) && (digitalRead(ControllerData->get_brdpb2pin()) == LOW);\n'
    '      _joystick2_swstate = STATE_DISABLED;\n'
    '      astro_joystick(joyval, j2zero_cal, clk);\n'
    '      return;\n    }\n    //drvbrd_print("j2 ");')

# ASTRO_JOYSTICK = 0 : refuser aussi l'activation depuis les pages de reglage ou les commandes :xx#
for f in ('set_joystick1', 'set_joystick2', 'set_pushbuttons'):
    sub('driver_board.cpp', f'bool DRIVER_BOARD::{f}(bool state) {{\n',
        f'bool DRIVER_BOARD::{f}(bool state) {{\n#if !ASTRO_JOYSTICK\n  if (state) return STATE_DISABLED;  // AstrOlivier : entrees coupees\n#endif\n')

# USB : protocole myFocuserPro2 ":xx#" traite par le code du serveur TCP (client 99)
sub('tcpip_server.h', '  void cachepresets(void);\n\nprivate:', '  void cachepresets(void);\n  void process_serial(const String &);  // AstrOlivier : USB\nprivate:')
sub('tcpip_server.cpp', 'void TCPIP_SERVER::send_reply(const char *str, int clientnum) {\n',
    'void TCPIP_SERVER::send_reply(const char *str, int clientnum) {\n'
    '  if (clientnum == 99) {  // AstrOlivier : reponse sur l\'USB\n    Serial.print(str);\n    return;\n  }\n')
sub('tcpip_server.cpp', 'void TCPIP_SERVER::process_command(int clientnum) {\n',
    'static String astro_serialcmd;  // AstrOlivier\nvoid TCPIP_SERVER::process_serial(const String &cmd) {\n'
    '  astro_serialcmd = cmd;\n  process_command(99);\n}\n\nvoid TCPIP_SERVER::process_command(int clientnum) {\n')
sub('tcpip_server.cpp', '  receiveString = _myclients[clientnum]->readStringUntil(_EOC);',
    '  receiveString = (clientnum == 99) ? astro_serialcmd : _myclients[clientnum]->readStringUntil(_EOC);')

if MODE == 'BT':
    # port serie reserve aux commandes (ASCOM) : plus de messages de demarrage
    sub('defines.h', '#define BOOT_PRINT 1', '//#define BOOT_PRINT 1  // AstrOlivier BT : USB reserve a ASCOM')
    sub('driver_board.cpp', '#define DRIVERBOARD_PRINT 1', '//#define DRIVERBOARD_PRINT 1  // AstrOlivier BT')
    # Wi-Fi jamais demarre
    p = os.path.join(D, ino); t = open(p, encoding='utf-8', errors='surrogateescape').read()
    a = t.index('  //-------------------------------------------------\n  // WIFI SETTINGS')
    b = t.index('  //-------------------------------------------------\n  // SYSTEM UP TIME START')
    t = t[:a] + '#if 0  // AstrOlivier BT : Wi-Fi coupe\n' + t[a:b] + '#endif\n' \
        '  WiFi.mode(WIFI_OFF);\n  strcpy(Controller_IP, "Bluetooth");\n\n' + t[b:]
    open(p, 'w', encoding='utf-8', errors='surrogateescape', newline='').write(t)
    for srv in ('alpacasrvr', 'mngsrvr', 'tcpipsrvr', 'websrvr'):
        sub(ino, f'  if (ControllerData->get_{srv}_enable() == STATE_ENABLED) {{',
            f'  if (false && ControllerData->get_{srv}_enable() == STATE_ENABLED) {{  // AstrOlivier BT')
    sub(ino, '  if (ControllerData->get_debugsrvr_enable() != STATE_ENABLED) {',
        '  if (true || ControllerData->get_debugsrvr_enable() != STATE_ENABLED) {  // AstrOlivier BT')
print('patch OK', MODE)

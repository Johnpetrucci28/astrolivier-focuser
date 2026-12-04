@echo off
rem Flashe une image complete AstrOlivier Focuser a l'adresse 0x0.
rem Necessite esptool : soit firmware\.toolchain (cree par construire.ps1), soit "pip install esptool".
rem Sans rien installer : https://espressif.github.io/esptool-js/ (Chrome/Edge), adresse 0x0.
setlocal
cd /d "%~dp0"
echo Images disponibles :
echo   1 = BLUETOOTH    (Wi-Fi coupe, telephone en Bluetooth, ASCOM/NINA par USB) - conseille
echo   2 = ACCESSPOINT  (le focuser cree son Wi-Fi AstrOlivier-Focuser)
set /p C=Choix (1 ou 2) :
set IMG=AstrOlivier_Focuser_BLUETOOTH_COMPLET_0x0.bin
if "%C%"=="2" set IMG=AstrOlivier_Focuser_ACCESSPOINT_COMPLET_0x0.bin
set /p PORT=Port COM de l'ESP32 (ex : COM5) :
set ET=
for /f "delims=" %%e in ('dir /b /s "%~dp0..\.toolchain\esptool.exe" 2^>nul') do set ET="%%e"
if defined ET (
  %ET% --chip esp32 --port %PORT% --baud 921600 write-flash 0x0 "%IMG%"
) else (
  python -m esptool --chip esp32 --port %PORT% --baud 921600 write-flash 0x0 "%IMG%"
)
echo.
echo Si "Failed to connect" : maintenir le bouton BOOT de l'ESP32 au debut du flash.
pause

@echo off
rem Variante "Wi-Fi de la maison" :
rem 1) Ouvrir data\wificonfig.json et y mettre le nom et le mot de passe de VOTRE Wi-Fi (rester en local, ne pas publier)
rem 2) Lancer ce fichier : il refait les pages web avec ce Wi-Fi et flashe la carte.
rem Necessite firmware\.toolchain (cree par ..\..\construire.ps1).
setlocal
cd /d "%~dp0"
set MK=
set ET=
for /f "delims=" %%e in ('dir /b /s "%~dp0..\..\.toolchain\mklittlefs.exe" 2^>nul') do set MK="%%e"
for /f "delims=" %%e in ('dir /b /s "%~dp0..\..\.toolchain\esptool.exe" 2^>nul') do set ET="%%e"
if not defined MK goto notc
if not defined ET goto notc
%MK% -c data -p 256 -b 4096 -s 1966080 bins\littlefs.bin || goto err
%ET% --chip esp32 merge-bin -o AstrOlivier_Focuser_WIFI_COMPLET_0x0.bin 0x1000 bins\bootloader.bin 0x8000 bins\partitions.bin 0xe000 bins\boot_app0.bin 0x10000 bins\firmware_station.bin 0x210000 bins\littlefs.bin || goto err
set /p PORT=Port COM de l'ESP32 (ex : COM5) :
%ET% --chip esp32 --port %PORT% --baud 921600 write-flash 0x0 AstrOlivier_Focuser_WIFI_COMPLET_0x0.bin
pause
exit /b
:notc
echo Lancer d'abord firmware\construire.ps1 (installe esptool et mklittlefs dans firmware\.toolchain).
pause
exit /b
:err
echo ERREUR
pause

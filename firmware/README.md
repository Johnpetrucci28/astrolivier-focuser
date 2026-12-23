# Firmware AstrOlivier Focuser

Basé sur **myFP2ESP32 323_02** (R. Brown et coll.), adapté à la carte AstrOlivier (ESP32 30 broches + A4988 + KY-023).

*Based on Project myFP2ESP32 on SourceForge
© Authors R Brown, C Garner, H Manz, P Porters, M Gulino, E Harant 2014-2025.
https://sourceforge.net/projects/myfocuserpro2-esp32/* — licence : [LICENSE_myFP2ESP32.txt](LICENSE_myFP2ESP32.txt).

## Flasher une image prête

Dossier [`binaires/`](binaires) : image complète (firmware + pages web) à écrire à l'adresse **0x0**.
- sans rien installer : <https://espressif.github.io/esptool-js/> (Chrome/Edge) ;
- ou `binaires\flasher.bat` (utilise `firmware\.toolchain` créé par `construire.ps1`, sinon `pip install esptool`).

Mode d'emploi détaillé (premier démarrage, page Wi-Fi, écran, commandes Bluetooth, variante Wi-Fi de la maison,
réglage de l'A4988, liste des corrections) : [LISEZMOI_FIRMWARE.txt](LISEZMOI_FIRMWARE.txt).

## Reconstruire depuis les sources

Prérequis (Windows) :

```powershell
winget install ArduinoSA.CLI
winget install Python.Python.3.12
```

Puis, dans ce dossier :

```powershell
powershell -ExecutionPolicy Bypass -File construire.ps1
```

Le script installe le core ESP32 **3.3.8** dans `firmware\.toolchain` (une fois, ~2 Go), copie les sources d'origine,
applique `astrolivier\patch_astrolivier.py` pour chaque variante (**AP**, **STA**, **BT**), compile
(schéma de partitions *No OTA*, bibliothèques de `libraries/`) et écrit les images dans `binaires/`.
`construire.ps1 BT` ne construit que la variante Bluetooth.

## Ce que fait le patch

- `myFP2E32Dev_323_02/` reste **identique à l'original** ; le patch s'applique sur une copie.
- Carte 44 (ESP32 30 broches) avec pilote A4988 : micro-pas corrigés, broches MS1-MS3 en sortie.
- **Joystick désactivé par défaut** (`#define ASTRO_JOYSTICK 0` dans `astrolivier/astro/astro_core.h`, 1 = actif) : les entrées 34 et 35
  ne sont plus lues, leurs parasites ne peuvent plus lancer de mouvement.
- Joystick KY-023 continu (clic = vitesse 3 / 20 / 200 tr/min), détection du joystick absent, calibrage du centre,
  filtre anti-parasites.
- Écran OLED AstrOlivier (une seule page lisible).
- Commandes texte communes (`astrolivier/astro/astro_core.cpp`, `astro_text.cpp`) sur USB et Bluetooth.
- Variante **BT** : Wi-Fi jamais démarré, Bluetooth LE (service UART Nordic), USB pour ASCOM.
- Variantes **AP / STA** : page de commande téléphone sur le port 80 (`astro_ctl.cpp`).
- Course par défaut 0 à 80000 pas.

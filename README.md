# AstrOlivier Focuser

Focuser motorisé pour télescope, fait maison : **ESP32 + A4988 + moteur pas à pas**, écran OLED, joystick,
sonde de température. Piloté par le **téléphone en Bluetooth** (ou en Wi-Fi) et par **N.I.N.A. / ASCOM en USB** (passerelle Alpaca fournie, rien à installer) ou en Wi-Fi.

Tout le projet est ici, pour repartir de zéro : carte (schéma, Gerber, fraisage, laser), câblage,
firmware (sources, binaires, construction), appli Android, page web et documentation.

- **Page de commande Bluetooth** : <https://johnpetrucci28.github.io/astrolivier-focuser/> (Chrome sur Android)
- **Appli Android signée** : [AstrOlivier-Focuser.apk](https://github.com/Johnpetrucci28/astrolivier-focuser/releases/latest/download/AstrOlivier-Focuser.apk)

## De zéro à la mise au point, étape par étape

| # | Étape | Où |
|---|---|---|
| 1 | Acheter les composants | [doc/NOMENCLATURE.md](doc/NOMENCLATURE.md) |
| 2 | Fabriquer la carte (CNC Mach3, laser, ou JLCPCB) | [doc/FABRICATION_CARTE.md](doc/FABRICATION_CARTE.md) |
| 3 | Souder et câbler écran, joystick, sonde, moteur, alimentation | [doc/CABLAGE.md](doc/CABLAGE.md) |
| 4 | Régler le courant de l'A4988 **avant** de brancher le moteur | [doc/CABLAGE.md#a4988](doc/CABLAGE.md#a4988) |
| 5 | Flasher le firmware (image prête à l'emploi) | [firmware/](firmware/README.md) |
| 6 | Installer l'appli sur le téléphone, se connecter en Bluetooth | ci-dessous |
| 7 | Lancer la passerelle Alpaca USB, connecter N.I.N.A. | [passerelle_alpaca/](passerelle_alpaca/README.md), [doc/ASCOM_NINA.md](doc/ASCOM_NINA.md) |

### Flasher (étape 5), le plus simple

Avec Chrome ou Edge, sans rien installer : <https://espressif.github.io/esptool-js/> → *Connect* (port de l'ESP32) →
adresse **0x0**, fichier [`firmware/binaires/AstrOlivier_Focuser_BLUETOOTH_COMPLET_0x0.bin`](firmware/binaires) → *Program*.
Sous Windows on peut aussi lancer `firmware\binaires\flasher.bat`.

| Image | Pour qui |
|---|---|
| `…_BLUETOOTH_COMPLET_0x0.bin` | **conseillée** : Wi-Fi coupé (moins de consommation), téléphone en Bluetooth, N.I.N.A. par USB (passerelle Alpaca) |
| `…_ACCESSPOINT_COMPLET_0x0.bin` | le focuser crée son réseau Wi-Fi `AstrOlivier-Focuser` (mot de passe `astrolivier`), page web `http://192.168.4.1`, pilote ASCOM en TCP/IP |
| `binaires/wifi_maison/` | le focuser rejoint le Wi-Fi de la maison (à configurer, voir [firmware/LISEZMOI_FIRMWARE.txt](firmware/LISEZMOI_FIRMWARE.txt)) |

### Téléphone (étape 6)

Installer l'[APK](https://github.com/Johnpetrucci28/astrolivier-focuser/releases/latest/download/AstrOlivier-Focuser.apk)
(Android 8+, autoriser l'installation depuis Chrome ; si Play Protect dit « appli non reconnue » : *Plus de détails › Installer quand même*),
ou ouvrir la [page web](https://johnpetrucci28.github.io/astrolivier-focuser/) dans Chrome.
*Se connecter en Bluetooth* → accepter « Appareils à proximité ».

Fonctions : position en gros chiffres, impulsions 1 / 10 / 100 / 1000 pas, rotation tant que le bouton est maintenu
ou pendant une durée, aller à une position, 4 mémoires, vitesse 20 à 4000 pas/s, moteur bloqué au repos,
définition de la position, mode nuit rouge, STOP toujours visible.

### Sur le boîtier

- **Joystick : désactivé dans les images fournies** (`ASTRO_JOYSTICK 0` dans `firmware/astrolivier/astro/astro_core.h` ;
  mettre 1 et recompiler avec `firmware/construire.ps1` pour l'utiliser). Une fois activé :
- **Joystick** poussé = le moteur tourne tant qu'on le tient ; **clic** = vitesse suivante
  (LENT 3 → MOYEN 20 → RAPIDE 200 tr/min). Ne pas toucher le joystick à la mise sous tension (calibrage du centre).
- **Écran** : état, barre de progression, position, cible ou course max, vitesse du joystick, température, état Bluetooth.
- Course : **0 à 80000 pas**.

## Contenu du dépôt

```
doc/                 câblage, nomenclature, fabrication de la carte, ASCOM / N.I.N.A.
materiel/
  easyeda/           schéma et circuit EasyEDA (V4 ; anciennes versions dans archives/)
  gerber/            Gerber + perçage (fabrication industrielle ou FAO)
  fraisage_charlyrobot/  G-code Mach3 complet, HPGL, DXF, aperçus
  gravure_laser_xtool/   fichiers laser xTool (miroir), mire, éprouvette, sérigraphie
  generation/        scripts Python qui ont généré routage, Gerber, G-code et fichiers laser
firmware/
  binaires/          images prêtes à flasher (0x0) + flasher.bat + kit Wi-Fi de la maison
  myFP2E32Dev_323_02/    sources d'origine myFP2ESP32 323_02 (non modifiées)
  astrolivier/       patch et modules AstrOlivier (écran, joystick continu, Bluetooth, USB, page Wi-Fi)
  libraries/         bibliothèques Arduino nécessaires
  construire.ps1     reconstruit les 3 firmwares depuis les sources
docs/                page web Bluetooth (GitHub Pages) — aussi embarquée dans l'appli
android/             appli Android (WebView + Bluetooth natif)
passerelle_alpaca/   passerelle USB → ASCOM Alpaca pour N.I.N.A. (Windows, rien à installer)
outils/              création de la clé de signature de l'APK
```

## Protocole Bluetooth / USB

Service UART Nordic (appareil `AstrOlivier-Focuser`) et port USB 115200 bauds, une commande texte par ligne :
`+N` / `-N` pas, `GN` aller à N, `D+ms` / `D-ms` durée, `STOP`, `VN` vitesse (pas/s), `B1` / `B0` bloqué au repos,
`PN` définir la position, `?` état, `J` joystick, `I` Bluetooth, `AIDE`.
Réponse : `Pos 1234 | Cible 1500 | Mvt 1 | V 400 | Bloq 0 | T 18.4 | Max 80000`.
Sur l'USB, les commandes myFocuserPro2 `:xx#` (ASCOM) passent en parallèle.

## Licences

- Carte, documentation, appli, page web, scripts et modules AstrOlivier : **MIT**, © 2026 Olivier (AstrOlivier) — [LICENSE](LICENSE).
- Firmware : basé sur le projet **myFP2ESP32** — *Based on Project myFP2ESP32 on SourceForge,
  © Authors R Brown, C Garner, H Manz, P Porters, M Gulino, E Harant 2014-2025,
  <https://sourceforge.net/projects/myfocuserpro2-esp32/>*. Gratuit, sources complètes fournies, ne peut pas être vendu :
  voir [firmware/LICENSE_myFP2ESP32.txt](firmware/LICENSE_myFP2ESP32.txt).
- Bibliothèques de `firmware/libraries/` : licences de leurs auteurs (fichiers inclus).
- Signature de l'APK : [SIGNATURE.md](SIGNATURE.md).

# ASCOM, N.I.N.A. et autres logiciels

Deux façons de brancher N.I.N.A. :
- **USB + passerelle Alpaca** du dépôt : toutes versions du firmware, rien à installer — **conseillé** ;
- **Wi-Fi + pilote ASCOM myFP2ESP32** des auteurs : versions point d'accès / Wi-Fi de la maison seulement.

## Pilote ASCOM myFP2ESP32 (versions Wi-Fi du firmware)

Le pilote des auteurs **ne fonctionne qu'en TCP/IP** : le support du port série a été retiré à sa version 300
(la version actuelle est la 304). Il faut donc un firmware **point d'accès** ou **Wi-Fi de la maison**.

1. **ASCOM Platform** (gratuit) : <https://ascom-standards.org/>
2. **Pilote ASCOM myFP2ESP32 304** : <https://sourceforge.net/projects/myfocuserpro2-esp32/files/ASCOM%20Drivers/>
   (`myFP2ESP32ASCOM-304.zip`). Appli de réglage des auteurs : dossier *Windows Application* (`myFP2ESP32W-3101.zip`),
   appli de test : *ASCOM Driver Client Test Application* (`myFP2ESP32ASCOMTEST-1400.zip`).
   Ces logiciels sont « All Rights Reserved » (usage personnel autorisé, redistribution interdite) :
   ils ne sont **pas** recopiés dans ce dépôt, on les télécharge chez leurs auteurs.
3. Dans le pilote : adresse `192.168.4.1` port `2020` (point d'accès), ou l'adresse donnée par la box (Wi-Fi de la maison).

**N.I.N.A.** : *Équipement › Focuser* → pilote ASCOM **myFP2ESP32** → *Propriétés* (adresse, port) → *Connecter*.
Course maximale : 80000 pas.

## Par l'USB, avec toutes les versions du firmware (y compris Bluetooth) : passerelle Alpaca

Le pilote ASCOM ci-dessus n'ayant plus de liaison série, le dépôt fournit une **passerelle Alpaca USB** :
[`passerelle_alpaca/`](../passerelle_alpaca). Double-clic sur `passerelle_alpaca.bat`, fenêtre laissée ouverte,
puis dans **N.I.N.A.** : *Équipement › Focuser* → **AstrOlivier Focuser (USB)** (section Alpaca) → *Connecter*.
Rien à installer (ni ASCOM ni pilote). Le téléphone peut rester connecté en Bluetooth en même temps.
Logiciels ASCOM classiques : ASCOM Platform 7 propose l'appareil Alpaca dans son *Chooser*.

C'est la solution conseillée avec le firmware **Bluetooth** (Wi-Fi coupé, le 7805 chauffe moins).

## Autres

- **INDI** (Linux, KStars/Ekos) : pilote *myFocuserPro2* d'INDI — non testé avec ce firmware.
- Les commandes texte du focuser (`?`, `+100`, `G12500`, `STOP`…) marchent dans un simple terminal série
  à 115200 bauds (fin de ligne LF) : pratique pour tester. L'ouverture du port redémarre l'ESP32 (reset du CH340).

# ASCOM, N.I.N.A. et autres logiciels

Le firmware parle le protocole des contrôleurs **myFP2ESP32** (commandes `:xx#`), en TCP/IP (port 2020, versions Wi-Fi)
et sur l'USB (115200 bauds, toutes les versions).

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

## Version Bluetooth du firmware (Wi-Fi coupé) et USB

Le pilote ASCOM ci-dessus ne peut pas joindre le focuser (pas de réseau, et il n'a plus de liaison série).
L'USB accepte bien les commandes `:xx#` et les commandes texte, mais il faut un pilote côté PC qui passe par
le port série : **solution en cours** (passerelle Alpaca USB, que N.I.N.A. détecte sans pilote à installer).

En attendant, pour N.I.N.A. : flasher la version **point d'accès** (ou Wi-Fi de la maison) et utiliser le pilote ASCOM en TCP/IP.

## Autres

- **INDI** (Linux, KStars/Ekos) : pilote *myFocuserPro2* d'INDI — non testé avec ce firmware.
- Les commandes texte du focuser (`?`, `+100`, `G12500`, `STOP`…) marchent dans un simple terminal série
  à 115200 bauds (fin de ligne LF) : pratique pour tester. L'ouverture du port redémarre l'ESP32 (reset du CH340).

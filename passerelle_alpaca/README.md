# Passerelle Alpaca USB

Fait apparaître le focuser AstrOlivier, branché en **USB**, comme un **focuser ASCOM Alpaca** sur le PC.
N.I.N.A. (et tout logiciel ASCOM 7 / Alpaca) le trouve tout seul : **aucun pilote à installer**.
Marche avec toutes les versions du firmware, y compris la version **Bluetooth** (Wi-Fi coupé),
et le téléphone peut rester connecté en Bluetooth en même temps.

## Installation conseillée : en arrière-plan, sans fenêtre

1. Brancher le focuser en USB et double-cliquer **`installer.bat`** (une seule fois, sans droits administrateur).
2. Dans **N.I.N.A.** : *Équipement › Focuser* → **AstrOlivier Focuser (USB)** → *Connecter*. C'est tout.

La passerelle démarre avec la session Windows et reste invisible. Elle ne prend le port USB que lorsque N.I.N.A. se connecte,
et le libère à la déconnexion, ou environ une minute après la fermeture de N.I.N.A. Si le numéro de port COM change, elle retrouve
le focuser toute seule (elle n'interroge que les convertisseurs CH340 / CP210x libres).
Pour l'enlever : `installer.bat -Desinstaller`.

## Utilisation manuelle, avec une fenêtre

1. Brancher le focuser en USB.
2. Double-cliquer **`passerelle_alpaca.bat`** et laisser la fenêtre ouverte pendant la séance.
   Le port COM du focuser est trouvé automatiquement (sinon : `passerelle_alpaca.bat -Port COM5`).
3. **N.I.N.A.** : *Équipement › Focuser* → dans la liste, section Alpaca, **AstrOlivier Focuser (USB)** → *Connecter*.
   (Si la liste ne le montre pas : bouton de rafraîchissement des appareils.)

La première fois, Windows peut demander d'autoriser PowerShell sur le réseau : « Réseaux privés » suffit
(N.I.N.A. sur le même PC fonctionne même si on refuse).

Page d'état : <http://localhost:32323/setup>

## Autres logiciels ASCOM

Avec **ASCOM Platform 7**, le *Chooser* propose les appareils Alpaca découverts : choisir
*AstrOlivier Focuser (USB)*, il crée lui-même un pilote ASCOM « dynamique ». Si la découverte ne le voit pas,
ajouter un appareil Alpaca à la main : adresse `127.0.0.1`, port `32323`, focuser n° 0.

## Ce qu'elle fait

- Serveur Alpaca (API focuser v3) sur le port TCP **32323**, découverte Alpaca sur le port UDP **32227**.
- Côté focuser : protocole texte du firmware à 115200 bauds (`?` état, `G<n>` aller à, `STOP`).
- Position absolue, course lue sur la carte (0 à 80000), température si la sonde DS18B20 est présente,
  arrêt, mouvement en cours interrompu proprement si N.I.N.A. demande une nouvelle position.
- L'ouverture du port ne redémarre pas l'ESP32 (DTR et RTS maintenus bas).
- Si la liaison USB saute un instant, le port est rouvert tout seul.
- La croix de la fenêtre est désactivée (la fermer couperait N.I.N.A.) : **Ctrl+C** pour arrêter.
- Journal : `%LOCALAPPDATA%\AstrOlivier\passerelle_alpaca.log`.

Aucune dépendance : Windows PowerShell 5.1 et .NET Framework, présents sur tout Windows 10/11.
Licence MIT, © 2026 Olivier (AstrOlivier).

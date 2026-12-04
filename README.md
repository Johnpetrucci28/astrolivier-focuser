# AstrOlivier Focuser – pilotage Bluetooth

Commande du focuser AstrOlivier (ESP32 + A4988) en **Bluetooth Low Energy**, depuis un téléphone Android.

- **Page web** : <https://johnpetrucci28.github.io/astrolivier-focuser/> – à ouvrir dans **Chrome sur Android**
  (Bluetooth web). Elle reste disponible hors ligne une fois ouverte ; « Ajouter à l'écran d'accueil » pour l'avoir comme une appli.
- **Appli Android** (APK signé) : [AstrOlivier-Focuser.apk](https://github.com/Johnpetrucci28/astrolivier-focuser/releases/latest/download/AstrOlivier-Focuser.apk) – même interface, Bluetooth natif, fonctionne sans réseau.

## Fonctions
Position en gros chiffres, état et barre de progression, impulsions (1 / 10 / 100 / 1000 pas ou valeur libre),
rotation tant que le bouton est maintenu ou pendant une durée, aller à une position, 4 mémoires,
vitesse 20 à 4000 pas/s, moteur bloqué au repos, définition de la position, mode nuit (rouge), STOP toujours visible.

## Protocole (service UART Nordic, appareil « AstrOlivier-Focuser »)
Une commande texte par ligne : `+N` / `-N` pas, `GN` aller à N, `D+ms` / `D-ms` durée, `STOP`, `VN` vitesse,
`B1` / `B0` bloqué, `PN` définir la position, `?` état, `J` joystick, `I` Bluetooth, `AIDE`.
Réponse d'état : `Pos 1234 | Cible 1500 | Mvt 1 | V 400 | Bloq 0 | T 18.4 | Max 20000`.

## Construction de l'APK
Automatique par GitHub Actions à chaque modification (`.github/workflows/apk.yml`), signé avec la clé
de l'auteur (voir [SIGNATURE.md](SIGNATURE.md)).

Licence MIT – (c) 2026 Olivier (AstrOlivier).

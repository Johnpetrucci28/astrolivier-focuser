# Câblage

Carte simple face 94 × 60 mm, schéma complet dans [`materiel/easyeda/SCH_MyFocuser_ESP32_V4.json`](../materiel/easyeda/SCH_MyFocuser_ESP32_V4.json)
(EasyEDA Standard : *Fichier › Ouvrir › EasyEDA…*). Vue des composants : [`materiel/controle_vue_composants.svg`](../materiel/controle_vue_composants.svg).

## Schéma de principe

```
 Jack 12 V (P1) ──► 1N5822 (D1) ──► VM ──┬──► A4988 VMOT          (C1 100 µF 35 V sur VM)
                                         └──► MP1584 (U3) ──► +5 V ──► ESP32 VIN
                                                                       │
                                               régulateur de l'ESP32 ──► 3V3 ──► A4988 VDD/RESET/SLEEP,
                                                                                 OLED, DS18B20, joystick
 ESP32 ──► STEP / DIR / EN / MS1-3 ──► A4988 ──► 1A 1B 2A 2B ──► moteur pas à pas (J1)
```

Alimentation conseillée : **8 à 12 V, 2 A**. Le 5 V vient d'un module abaisseur **MP1584**, qui chauffe très peu.
**Régler sa sortie à 5,0 V au multimètre avant de brancher l'ESP32** (module alimenté, ESP32 retiré).

## ESP32 (module HW-394, 30 broches)

| GPIO | Fonction | Vers |
|---|---|---|
| 33 | STEP | A4988 STEP |
| 32 | DIR | A4988 DIR |
| 14 | ENABLE (actif bas) | A4988 EN |
| 27 / 26 / 25 | MS1 / MS2 / MS3 (micro-pas) | A4988 MS1 / MS2 / MS3 |
| 34 | Joystick X (analogique) | KY-023 VRx |
| 35 | Bouton du joystick | KY-023 SW, rappel 10 kΩ (R2) vers 3V3 |
| 13 | Sonde de température (1-Wire) | DS18B20 DQ, rappel 4,7 kΩ (R1) vers 3V3 |
| 21 / 22 | I2C SDA / SCL | OLED SSD1306 0,96" |
| VIN | +5 V | sortie du MP1584 |
| 3V3 | 3,3 V | A4988 logique, OLED, DS18B20, joystick |
| GND | masse commune | |

GPIO 34 et 35 sont des entrées seules, sans résistance de rappel interne : d'où R2 sur le bouton.
Le joystick n'est utilisé que sur l'axe X (Y non câblé).

## Connecteurs

La carte fraisée a toutes ses pastilles carrées : la broche 1 se repère par sa position
(vue côté composants, antenne de l'ESP32 en haut) : OLED et TEMP en haut, joystick côté ESP32, moteur en bas.
**C1 : + vers le bas. D1 : bague vers la droite.**

| Repère | Ordre des broches depuis la broche 1 |
|---|---|
| J3 OLED | GND · VCC (3V3) · SCL · SDA |
| J5 DS18B20 | GND · DQ · 3V3 |
| J2 Joystick KY-023 | GND · 3V3 (+5V du module) · VRx · VRy (non relié) · SW |
| J1 Moteur | 2B · 2A · 1A · 1B |
| P1 Alimentation | GND · +12 V |

Moteur : une bobine sur 1A/1B, l'autre sur 2A/2B. Si le moteur tourne à l'envers, inverser **une** bobine
(ou le sens dans les réglages). Ne jamais brancher ni débrancher le moteur sous tension.

## A4988

- RESET et SLEEP reliés à 3V3, VDD à 3V3, VMOT à VM.
- **Réglage du courant avant de brancher le moteur** : Vref = I_moteur × 8 × Rs.
  Avec Rs = 0,068 Ω (le plus courant, vérifier R050 / R068 / R100 sur le module) : Vref = I × 0,544.
  Moteur 1 A → Vref = 0,54 V, mesurée entre le curseur du potentiomètre et GND. Commencer vers 70 %.
- Micro-pas par défaut 1/4 (jusqu'à 1/16 sur l'A4988).

## Liaisons avec le PC et le téléphone

- **USB** (CH340 de l'ESP32) : commandes `:xx#` et texte, 115200 bauds — voir [ASCOM_NINA.md](ASCOM_NINA.md).
- **Bluetooth LE** (version Bluetooth) : appli Android ou page web — voir le [README](../README.md).
- **Wi-Fi** (versions point d'accès / Wi-Fi de la maison) : page web et TCP/IP port 2020.

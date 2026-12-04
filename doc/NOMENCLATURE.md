# Nomenclature (V4)

| Repère | Composant | Qté | Remarque |
|---|---|---|---|
| U1 | Module ESP32-WROOM-32 « HW-394 » 30 broches (USB CH340) | 1 | sur barrettes femelles conseillé |
| U2 | Module pilote pas à pas A4988 | 1 | avec radiateur collé |
| U3 | Régulateur L7805CV (TO-220) | 1 | **radiateur obligatoire** |
| D1 | Diode Schottky 1N5822 | 1 | protection contre l'inversion d'alimentation |
| C1 | Condensateur chimique 100 µF 35 V | 1 | sur VM, au plus près de l'A4988 |
| C2 | Condensateur 330 nF | 1 | entrée du 7805 |
| C3 | Condensateur 100 nF | 1 | sortie du 7805 |
| C4 | Condensateur chimique 100 µF 16 V | 1 | sortie du 7805 |
| R1 | Résistance 4,7 kΩ | 1 | rappel de la sonde DS18B20 |
| R2 | Résistance 10 kΩ | 1 | rappel du bouton du joystick |
| P1 | Embase jack DC (ou bornier) 12 V | 1 | |
| J1 | Connecteur moteur 4 broches | 1 | |
| J2 | Connecteur 5 broches + joystick **KY-023** | 1 | |
| J3 | Connecteur 4 broches + écran **OLED SSD1306 0,96" I2C** 128×64 | 1 | adresse 0x3C |
| J5 | Connecteur 3 broches + sonde **DS18B20** (version étanche) | 1 | facultative |
| ST1 | Strap de masse | 1 | fil |
| — | Moteur pas à pas NEMA 17 (200 pas/tour) ou NEMA 14 | 1 | + accouplement sur le bouton de mise au point |
| — | Alimentation 8 à 12 V, 2 A | 1 | 8 V : le 7805 chauffe moins |
| — | Plaque cuivre simple face FR4 1,6 mm, ≥ 110 × 75 mm | 1 | |

Perçages : 0,9 mm (6), 1,0 mm (70), 1,1 mm (3), 1,4 mm (4), 3,2 mm (4 trous de fixation).

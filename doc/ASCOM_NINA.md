# ASCOM, N.I.N.A. et autres logiciels

Le firmware parle le protocole **myFocuserPro2** (commandes `:xx#`). On utilise donc les pilotes du projet
myFP2ESP32 : rien n'est à développer, il suffit de les installer.

## Ce qu'il faut sur le PC (Windows)

1. **ASCOM Platform** (gratuit) : <https://ascom-standards.org/>
2. **Pilote ASCOM myFP2ESP32** : dossier *ASCOM Drivers* du projet SourceForge
   <https://sourceforge.net/projects/myfocuserpro2-esp32/files/ASCOM%20Drivers/>.
   Les auteurs proposent aussi une appli de réglage (*Windows Application*) et une appli de test du pilote
   (*ASCOM Driver Client Test Application*) dans <https://sourceforge.net/projects/myfocuserpro2-esp32/files/>.
   Prendre les versions qui correspondent au firmware **323**. (Ces pilotes appartiennent à leurs auteurs :
   ils ne sont pas recopiés ici, on les télécharge à la source.)
3. Le pilote USB du **CH340** de l'ESP32 si le port COM n'apparaît pas (Windows 10/11 l'installe souvent tout seul).

## Réglages

- Liaison **série (USB)**, le port COM de l'ESP32 (*Gestionnaire de périphériques › Ports*), **115200 bauds**.
  Valable pour **toutes** les versions du firmware, y compris la version Bluetooth.
- En version point d'accès Wi-Fi : liaison **TCP/IP**, adresse `192.168.4.1`, port `2020`
  (ou l'adresse donnée par la box en version « Wi-Fi de la maison »).
- L'ouverture du port COM redémarre l'ESP32 (reset automatique du CH340) : le pilote attend environ 2 s.

## N.I.N.A.

*Équipement › Focuser* → choisir le pilote ASCOM **myFP2ESP32** → *Propriétés* (port COM, 115200) → *Connecter*.
Course maximale : 80000 pas. L'autofocus de N.I.N.A. fonctionne ensuite comme avec n'importe quel focuser ASCOM.

## Autres

- **INDI** (Linux, KStars/Ekos) : pilote *myFocuserPro2* intégré à INDI, liaison série 115200.
- Les commandes texte du focuser (`?`, `+100`, `G12500`, `STOP`…) marchent aussi dans un simple terminal
  série à 115200 bauds (fin de ligne LF) : pratique pour tester.
- Le pilote ASCOM et le téléphone peuvent être utilisés **en même temps** (USB + Bluetooth).

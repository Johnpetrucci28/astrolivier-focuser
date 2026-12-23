# Fabrication de la carte

Carte **simple face, cuivre dessous**, 94 × 60 mm. Trois façons de la faire, tous les fichiers sont dans [`materiel/`](../materiel).

## 1. Fraisage CNC (Charly Robot / Mach3) — [`materiel/fraisage_charlyrobot/`](../materiel/fraisage_charlyrobot)

Lire `00_LISEZMOI_FRAISAGE.txt`. En résumé :
- **Programme complet Mach3, 3 outils** : `5_MACH3_AstrOlivier_V4_3outils.tap`
  (T1 javelot 20° pointe 0,2 : isolation puis tout le cuivre à enlever du dessin EasyEDA ; T2 foret 0,6 ;
  T3 javelot 30° : contour en passes de 0,3 mm avec 4 ponts). Rien à régler dans la table d'outils.
  À chaque outil, la machine monte à Z20 au milieu de la carte et s'arrête (**M0**) : monter l'outil sur une cale
  de 20 mm, la retirer, puis *Cycle Start* (la broche repart).
- Origine X0 Y0 = coin **bas-gauche vu côté cuivre**, Z0 = surface du cuivre. Martyr sous la plaque.
- Pour un logiciel de FAO (CopperCAM, FlatCAM…) : les Gerber de [`materiel/gerber/`](../materiel/gerber).

## 2. Gravure laser (xTool F2 Ultra MOPA) — [`materiel/gravure_laser_xtool/`](../materiel/gravure_laser_xtool)

**Attention : ces fichiers sont ceux de l'ancienne carte à régulateur 7805**, pas de la version MP1584.
Lire `LISEZMOI.txt`. Fichiers déjà **en miroir** (ne pas ré-inverser), mire d'échelle et éprouvette pour régler la puissance,
sérigraphie côté composants.

## 3. Fabrication industrielle (JLCPCB, PCBWay…) — [`materiel/gerber/`](../materiel/gerber)

| Fichier | Couche |
|---|---|
| `AstrOlivier_Focuser-B_Cu.gbl` | cuivre dessous (RS-274X, mm) |
| `AstrOlivier_Focuser-Edge_Cuts.gm1` | contour 94 × 60 |
| `AstrOlivier_Focuser-PTH.drl` | perçages (Excellon, mm) |

Zipper ces trois fichiers et les envoyer en carte **1 couche**, 1,6 mm.

## Contrôles avant soudure

Pour la version MP1584, imprimer à **100 %** `materiel/fraisage_charlyrobot/APERCU_cote-cuivre.svg` et vérifier
l'empreinte du module (les modules varient). Les deux fichiers ci-dessous montrent encore l'ancienne version à 7805.

- [`materiel/verif_papier_1-1.pdf`](../materiel/verif_papier_1-1.pdf) : à imprimer **à 100 %** pour poser les composants dessus et vérifier les empreintes.
- [`materiel/controle_vue_composants.svg`](../materiel/controle_vue_composants.svg) : placement et valeurs.

## Conception

- Schéma et circuit **EasyEDA** (version courante V4) : [`materiel/easyeda/`](../materiel/easyeda) ; anciennes versions dans `archives/`.
- [`materiel/generation/`](../materiel/generation) : scripts Python qui ont produit le routage, les Gerber, le G-code Mach3
  et les fichiers laser (`mach3.py`, `fraisage.py`, `kit.py`, `export.py`…). Ils ont été écrits pour l'arborescence
  d'origine du projet : les chemins de sortie sont à adapter avant de les relancer.

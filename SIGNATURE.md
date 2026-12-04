# Signature de l'APK

L'APK publié est signé (schémas v1, v2 et v3) avec la clé de l'auteur. La clé n'est **pas** dans ce dépôt :
elle est fournie à GitHub Actions par des secrets chiffrés. Un APK non signé n'est jamais publié.

Empreinte SHA-256 du certificat : _à compléter après la création de la clé_

Vérifier un APK téléchargé (outils Android SDK) :

    apksigner verify --print-certs AstrOlivier-Focuser.apk

L'empreinte affichée doit être identique à celle ci-dessus. Le résumé de chaque construction
(onglet Actions) l'affiche aussi, avec le SHA-256 du fichier APK.

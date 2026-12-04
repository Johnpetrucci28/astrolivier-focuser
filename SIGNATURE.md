# Signature de l'APK

L'APK publié est signé (schémas v2 et v3, Android 8 et plus) avec la clé de l'auteur. La clé n'est **pas** dans ce dépôt :
elle est fournie à GitHub Actions par des secrets chiffrés. Un APK non signé n'est jamais publié.

Certificat : `CN=AstrOlivier, OU=Focuser, O=AstrOlivier, C=FR` (RSA 4096 bits)

Empreinte SHA-256 du certificat :

    98:2D:13:64:17:07:65:A0:44:73:88:52:04:BE:85:24:73:AE:4D:AC:7C:32:40:F1:DD:49:B8:B2:FA:6F:0B:03

Vérifier un APK téléchargé (outils Android SDK) :

    apksigner verify --print-certs AstrOlivier-Focuser.apk

L'empreinte affichée doit être identique à celle ci-dessus. Le résumé de chaque construction
(onglet Actions) l'affiche aussi, avec le SHA-256 du fichier APK.

# Desk Timer pour Mac

App de barre des menus qui envoie au minuteur les rendez-vous du jour, lus dans l'app Calendrier
(donc dans tous les agendas Google synchronisés). Le minuteur les place seul sur sa couronne et
lance le minuteur de chaque rendez-vous à l'heure exacte, sans rien saisir à la main.
Interface en français, anglais, espagnol, portugais, chinois et japonais, selon la
langue du Mac.

## Installer

Ouvrir `DeskTimer-<version>.dmg`, glisser **Desk Timer** dans Applications, l'ouvrir. macOS demande
l'accès au calendrier, puis au réseau local. L'icône apparaît dans la barre des menus ; ouvrir
**Réglages…**, toucher **Appairer** en face du minuteur, vérifier que le même code s'affiche sur le
Mac et sur la carte, puis toucher **Appairer** sur la carte. Cocher **Ouvrir au démarrage**.

## Sécurité

| Mesure | Effet |
| --- | --- |
| Appairage X25519 avec code à 6 chiffres confirmé sur la carte | aucun secret ne circule ; un tiers sur le réseau ne peut pas s'intercaler |
| Clé dans le trousseau du Mac et dans la NVS de la carte | une clé par minuteur, jamais exportée |
| Envois chiffrés et signés en AES-256-GCM, horodatés | la carte rejette un envoi forgé, modifié ou rejoué |
| L'app envoie, la carte reçoit | rien n'écoute sur le Mac |
| Données minimales | 24 lettres (occupé ou libre), l'heure de début et de fin de chaque rendez-vous, un nombre ; ni titre, ni nom, ni participant |
| Bac à sable, runtime durci, signature Developer ID | l'app ne peut que lire le calendrier et ouvrir des connexions sortantes |

Limites connues : la page de réglages de la carte (`minuteur.local` en français) reste ouverte à qui est sur le
même réseau, y compris le bouton « Oublier ce Mac ». Le trafic n'est pas en HTTPS ; il n'en a pas
besoin pour l'agenda, chiffré de bout en bout, mais la page de réglages circule en clair.

## Construire

```sh
./scripts/build-mac-app.sh                       # build/desk_timer_mac/DeskTimer-1.0.dmg
VERSION=1.1 ./scripts/build-mac-app.sh
NOTARY_PROFILE=desk-timer ./scripts/build-mac-app.sh   # avec notarisation Apple
```

Le script prend le premier certificat « Developer ID Application » du trousseau. Sans
notarisation, l'app s'ouvre sur le Mac qui l'a construite ; pour la diffuser, créer une fois le
profil de notarisation :

```sh
xcrun notarytool store-credentials desk-timer --apple-id <identifiant Apple> --team-id <équipe>
```

Le mot de passe demandé est un mot de passe d'app, créé sur appleid.apple.com.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `Sources/DeskTimer/AppModel.swift` | synchronisation, appairage, ouverture au démarrage |
| `Sources/DeskTimer/CalendarSource.swift` | lecture du calendrier et choix des agendas |
| `Sources/DeskTimer/DeviceNetwork.swift` | recherche Bonjour et requêtes vers la carte |
| `Sources/DeskTimer/Crypto.swift` | X25519, dérivations SHA-256 et AES-GCM, identiques au firmware |
| `Sources/DeskTimer/Views.swift` | menu et fenêtre de réglages |
| `Resources/*.lproj` | traductions |
| `Resources/Info.plist`, `DeskTimer.entitlements` | description de l'app et droits du bac à sable |
| `Tools/make_icon.swift` | dessin de l'icône |

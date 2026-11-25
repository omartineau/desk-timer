# Desk Timer

Un minuteur de bureau rond, posé à côté de l'écran. Il montre la journée comme un cadran de
montre, lance seul les pomodoros et les minuteurs de rendez-vous, et rappelle sans bruit de passer
debout avant le prochain rendez-vous. Une petite app Mac, facultative, lui envoie les rendez-vous du
calendrier.

<img src="docs/desk_timer/scene.png" alt="Le minuteur rond posé sur le bureau, à côté d'un Mac qui affiche l'agenda du jour">

Le minuteur est une carte de développement du commerce, sans soudure ni boîtier à fabriquer : la
**Waveshare ESP32-S3-Touch-AMOLED-1.75C**, un microcontrôleur **ESP32-S3** avec Wi-Fi, un écran
AMOLED rond et tactile de 1,75 pouce et un haut-parleur. On la flashe en USB et on la pose à côté
de l'écran, prise USB en haut.

<img src="docs/desk_timer/fr/watch.png" width="280" alt="Cadran : la couronne montre la journée de 8 h à 20 h">

La couronne couvre la journée de 8 h à 20 h, placée comme sur un cadran de 12 heures : les
rendez-vous en jaune, les créneaux focus en violet, le temps écoulé hachuré. L'heure est au centre,
le prochain événement juste dessous ; les points rouges marquent les rappels pour passer debout.

Le projet contient deux applications :

- **le firmware du minuteur**, pour la carte Waveshare ESP32-S3-Touch-AMOLED-1.75C ;
- **Desk Timer pour Mac**, une app de barre des menus qui lit le calendrier et l'envoie, chiffré,
  au minuteur.

## À quoi sert l'app Mac

Sans elle, il faut marquer chaque matin ses rendez-vous à la main sur le minuteur. Avec elle, il
n'y a plus rien à saisir : l'app lit l'agenda du Mac et place automatiquement les rendez-vous du
jour sur la couronne. Chaque rendez-vous lance alors son minuteur jaune à l'heure exacte, deux
rendez-vous qui se suivent restent distincts, et le rappel pour passer debout se cale sur le vrai
calendrier. L'app renvoie l'agenda dès qu'un rendez-vous est ajouté, déplacé ou annulé.

## Une journée avec le minuteur

| | | |
| --- | --- | --- |
| <img src="docs/desk_timer/fr/checkin.png" width="220"> | <img src="docs/desk_timer/fr/day.png" width="220"> | <img src="docs/desk_timer/fr/pomodoro.png" width="220"> |
| **Le matin.** À 9 h, il demande si vous êtes là. *Pas aujourd'hui* coupe les rappels du jour. | **Ma journée.** Toucher une demi-heure la fait passer de libre à réunion, puis à focus. | **Créneau focus.** Un pomodoro 25 + 5 démarre seul et remplit le créneau. |
| <img src="docs/desk_timer/fr/meeting.png" width="220"> | <img src="docs/desk_timer/fr/stand.png" width="220"> | <img src="docs/desk_timer/fr/stand_timer.png" width="220"> |
| **Rendez-vous.** Un minuteur jaune tourne pendant tout le rendez-vous. | **Passer debout.** Quelques minutes avant un rendez-vous, le bord de l'écran pulse. Sans son. | **Pendant un minuteur**, seul le bord pulse ; toucher l'écran pour répondre. |
| <img src="docs/desk_timer/fr/picker.png" width="220"> | <img src="docs/desk_timer/fr/prompt.png" width="220"> | <img src="docs/desk_timer/fr/done.png" width="220"> |
| **Choisir un minuteur.** Les flèches changent de préréglage ; glisser autour du cadran règle n'importe quelle durée. | **À l'heure pile**, il propose un pomodoro si rien ne tourne. | **Terminé.** Un son doux, le message cinq secondes, puis le cadran. |

Les sons sont doux et n'accompagnent que les minuteurs ; le rappel pour passer debout reste muet.
Le soir, la journée finie (20 h par défaut), l'écran passe en veille : l'heure en gris sous un
croissant de lune, la luminosité baissée, et ce qui restait ouvert se referme. Un toucher rallume le
cadran deux minutes ; le matin (7 h par défaut), il revient seul. Tout le dessin se décale de deux
pixels toutes les cinq minutes pour ménager l'écran AMOLED.

## Avec ou sans le Mac

| | Sans l'app Mac | Avec l'app Mac |
| --- | --- | --- |
| Rendez-vous sur la couronne | marqués à la main chaque matin dans **Ma journée** | lus dans vos agendas, mis à jour à chaque changement |
| Minuteur jaune et rappel debout avant un rendez-vous | oui, d'après les créneaux saisis | oui, d'après le vrai calendrier |
| Pomodoro, créneaux focus, bonjour du matin, sons | oui | oui |
| Ce qu'il faut | le Wi-Fi, pour l'heure | le Wi-Fi, et un Mac sur le même réseau |

La carte n'a pas d'horloge sur pile : elle a toujours besoin du Wi-Fi pour connaître l'heure. L'app
Mac lit l'app Calendrier de macOS : tout agenda qui y est synchronisé compte, y compris plusieurs
agendas Google.

## Matériel

- **Waveshare ESP32-S3-Touch-AMOLED-1.75C** ([dépôt du fabricant](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C)) :
  microcontrôleur ESP32-S3 double cœur avec Wi-Fi, écran AMOLED rond 466 × 466 tactile,
  haut-parleur, 32 Mo de flash, 8 Mo de PSRAM. Se pose **prise USB en haut** : l'affichage est
  tourné pour cela.
- Un câble USB-C pour le flash, puis pour l'alimentation.
- Pour compiler et flasher : un Mac avec [`arduino-cli`](https://arduino.github.io/arduino-cli/). Les scripts
  n'ont pas été essayés sous Linux.
- Pour l'app : un Mac sous macOS 14 ou plus récent, Apple Silicon ou Intel, avec Xcode ou les outils
  en ligne de commande (`xcode-select --install`).

## Installer le minuteur

```sh
brew install arduino-cli
./scripts/bootstrap.sh                                  # une fois : outils et bibliothèques épinglés
./scripts/flash-desk-timer.sh /dev/cu.usbmodemXXXX      # compile et flashe
```

<img src="docs/desk_timer/fr/wifi.png" width="200" align="right" alt="Écran de configuration du Wi-Fi">

Au premier démarrage, la carte ouvre un réseau Wi-Fi `Minuteur-XXXX`. Le rejoindre depuis le
téléphone, puis choisir le réseau du bureau. La carte se met ensuite à l'heure seule.

Les réglages se font sur une page web servie par la carte, **http://minuteur.local/** (ou son
adresse IP) : langue, prénom, heure du bonjour, fenêtres du rappel debout, durées du pomodoro,
couleurs, affichage de l'heure ou aiguille, luminosité, sons et volume. Six langues : français,
anglais, espagnol, portugais, chinois et japonais. Le nom de la carte suit la langue choisie :
`minuteur.local` en français, `temporizador.local` en espagnol et en portugais, `desktimer.local`
sinon.

Le fuseau horaire est celui de Paris et ne se règle pas encore depuis cette page. Ailleurs, changer
la valeur `tz` de [`firmware/desk_timer/config.h`](firmware/desk_timer/config.h) avant de compiler
(format POSIX, par exemple `EST5EDT,M3.2.0,M11.1.0` pour New York).

## Installer l'app Mac

```sh
./scripts/build-mac-app.sh          # build/desk_timer_mac/DeskTimer-1.0.dmg
```

Ouvrir l'image disque, glisser **Desk Timer** dans Applications, l'ouvrir. macOS demande l'accès
au calendrier, puis au réseau local. Une icône ronde apparaît dans la barre des menus ; l'app n'a
pas d'icône dans le Dock.

<img src="docs/desk_timer/fr/pair.png" width="200" align="right" alt="Écran d'appairage du minuteur">

Pour l'appairer, ouvrir **Réglages…** dans son menu et cliquer sur **Appairer** en face du
minuteur. Le Mac et la carte affichent chacun un code à 6 chiffres : s'ils sont identiques,
toucher **Appairer** sur la carte. Dans les réglages, cocher les agendas qui comptent et
**Ouvrir au démarrage**.

L'app suit la langue du Mac, parmi les six langues du minuteur.

## Sécurité

| Mesure | Effet |
| --- | --- |
| Appairage par échange de clés X25519, code à 6 chiffres confirmé sur la carte | aucun secret ne circule ; un tiers sur le réseau ne peut pas s'intercaler |
| Clé rangée dans le trousseau du Mac et dans la mémoire de la carte | une clé par minuteur, jamais exportée |
| Envois chiffrés et signés en AES-256-GCM, horodatés | la carte rejette un envoi forgé, modifié ou rejoué |
| C'est l'app qui envoie, la carte qui reçoit | rien n'écoute sur le Mac |
| Données minimales | l'heure de début et de fin des rendez-vous du jour ; ni titre, ni nom, ni participant |
| Bac à sable macOS, runtime durci, signature Developer ID | l'app ne peut que lire le calendrier et ouvrir des connexions sortantes |

Seuls comptent les rendez-vous qui occupent l'agenda : pas les journées entières, ni ceux marqués
*disponible*, ni les invitations refusées.

Limites connues : la page de réglages de la carte reste ouverte à qui est sur le même Wi-Fi, y
compris le bouton « Oublier ce Mac », et elle circule en clair. Pour diffuser l'app à d'autres
personnes, il faut la faire notariser par Apple ; la marche à suivre est dans
[`apps/desk_timer_mac/README.md`](apps/desk_timer_mac/README.md).

## Boutons

Le bouton **Key1** fait toujours l'action évidente de l'écran affiché :

| Écran | Key1 |
| --- | --- |
| Cadran | ouvre le choix du minuteur |
| Choix du minuteur | lance le minuteur affiché |
| Minuteur en cours | ouvre ou ferme son menu (pause, phase suivante, arrêter) |
| Bonjour du matin | répond oui |
| Ma journée | valide la journée |
| Proposition de minuteur | la lance |
| Rappel debout | le marque fait, même par-dessus un minuteur |
| Appairage | confirme l'appairage |
| Veille de nuit | rallume le cadran |

Key2 n'est pas utilisé : il est relié à la gestion d'alimentation, et un appui long éteint la
carte. Sur le cadran, le **lever de soleil** ouvre *Ma journée* et le **petit minuteur** ouvre le
choix du minuteur.

## Organisation du dépôt

| Dossier | Contenu |
| --- | --- |
| [`firmware/desk_timer/`](firmware/desk_timer/README.md) | firmware Arduino-ESP32 et LVGL 8 : écran, journée, minuteurs, réseau, appairage, traductions, polices |
| [`apps/desk_timer_mac/`](apps/desk_timer_mac/README.md) | app Mac en SwiftUI |
| [`prototypes/desk_timer/`](prototypes/desk_timer/README.md) | maquette HTML de l'écran, qui a servi à choisir l'interface |
| `tools/` | sons, polices, contrôle des traductions, simulateur de l'écran |
| `scripts/` | installation des outils, compilation, flash, copies d'écran, vidéo, app Mac |
| `docs/desk_timer/` | copies d'écran dans les six langues, illustration du README |

### Travailler sans la carte

```sh
./scripts/simulate-desk-timer.sh                 # une journée type, une image par étape
./scripts/desk-timer-screenshots.sh              # copies d'écran de docs/, six langues
./scripts/desk-timer-video.sh                    # vidéo de démonstration en anglais, 1920 × 1080
python3 tools/desk_timer_i18n.py                 # textes sans traduction
swift tools/desk_timer_scene.swift docs/desk_timer/fr/watch.png docs/desk_timer/scene.png   # illustration
```

Le simulateur compile le code d'écran du firmware et LVGL pour le Mac, avec les mêmes polices, et
enregistre ce que la carte afficherait.

## Licence

Le code de ce dépôt est sous licence [MIT](LICENSE). Il reprend quelques éléments sous leur propre
licence (pilote audio, polices, configuration LVGL) : voir [`THIRD_PARTY.md`](THIRD_PARTY.md) et le
dossier [`LICENSES/`](LICENSES/).

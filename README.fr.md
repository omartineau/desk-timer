# Desk Timer

[English](README.md) · **Français** · [Español](README.es.md) · [Português](README.pt.md) · [中文](README.zh.md) · [日本語](README.ja.md)

Un minuteur de bureau rond, posé à côté de l'écran. Il montre la journée comme un cadran de
montre, lance seul les pomodoros et les minuteurs de rendez-vous, et rappelle sans bruit de passer
debout avant le prochain rendez-vous. Une petite app Mac, facultative, lui envoie les rendez-vous du
calendrier.

<img src="docs/desk_timer/fr/scene.png" alt="Le minuteur rond posé sur le bureau, à côté d'un Mac qui affiche l'agenda du jour">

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

Pour le monter chez soi : [installation pas à pas](#installation).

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

## L'app Mac, facultative

Sans elle, il faut marquer chaque matin ses rendez-vous à la main sur le minuteur. Avec elle, il
n'y a plus rien à saisir : l'app lit l'agenda du Mac et place automatiquement les rendez-vous du
jour sur la couronne. Chaque rendez-vous lance alors son minuteur jaune à l'heure exacte, deux
rendez-vous qui se suivent restent distincts, et le rappel pour passer debout se cale sur le vrai
calendrier. L'app renvoie l'agenda dès qu'un rendez-vous est ajouté, déplacé ou annulé.

| | Sans l'app Mac | Avec l'app Mac |
| --- | --- | --- |
| Rendez-vous sur la couronne | marqués à la main chaque matin dans **Ma journée** | lus dans vos agendas, mis à jour à chaque changement |
| Minuteur jaune et rappel debout avant un rendez-vous | oui, d'après les créneaux saisis | oui, à l'heure exacte du calendrier |
| Pomodoro, créneaux focus, bonjour du matin, sons | oui | oui |
| Ce qu'il faut | le Wi-Fi, pour l'heure | le Wi-Fi, et un Mac sur le même réseau |

L'app lit l'app Calendrier de macOS : tout agenda qui y est synchronisé compte, y compris plusieurs
agendas Google ou Exchange.

## Installation

Les étapes 1 à 5 suffisent pour un minuteur autonome ; l'étape 6 ajoute l'app Mac. La première
fois, l'essentiel du temps passe à télécharger les outils de compilation.

### Ce qu'il faut

| | |
| --- | --- |
| La carte | **Waveshare ESP32-S3-Touch-AMOLED-1.75C**, vendue par Waveshare et ses revendeurs. Microcontrôleur ESP32-S3 avec Wi-Fi, écran AMOLED rond 466 × 466 tactile, haut-parleur, 32 Mo de flash, 8 Mo de PSRAM ([dépôt du fabricant](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C)). Bien prendre la version **1.75C**. |
| Un câble USB-C | qui transporte les données, pas un câble de charge seule. Il sert au flash, puis à l'alimentation. |
| Un chargeur USB | n'importe lequel, pour alimenter la carte sur le bureau. Un port du Mac convient aussi. |
| Un Mac | macOS 14 ou plus récent, Apple Silicon ou Intel, pour compiler et flasher. Les scripts n'ont pas été essayés sous Linux. |
| Un Wi-Fi 2,4 GHz | l'ESP32-S3 ne capte pas le 5 GHz. Les réseaux d'entreprise avec identifiant personnel (WPA2-Entreprise) ou page de connexion ne conviennent pas. |
| De la place sur le disque | environ 8 Go pour les outils de compilation de l'ESP32, téléchargés une seule fois. |

### 1. Préparer le Mac

Installer les outils en ligne de commande d'Apple (Git, Python, Swift), puis
[Homebrew](https://brew.sh) s'il n'y est pas déjà, et `arduino-cli` :

```sh
xcode-select --install
brew install arduino-cli
```

Récupérer le code et préparer la compilation. `bootstrap.sh` télécharge le support ESP32
d'Arduino, les bibliothèques de Waveshare et WiFiManager, à des versions fixées ; il ne touche à rien
en dehors du dossier du projet.

```sh
git clone https://github.com/omartineau/desk-timer.git
cd desk-timer
./scripts/bootstrap.sh
```

### 2. Régler le fuseau horaire (hors de France)

La carte est réglée sur l'heure de Paris, et ce réglage ne se change pas encore depuis sa page web.
Ailleurs, modifier `tz` dans [`firmware/desk_timer/config.h`](firmware/desk_timer/config.h)
avant de flasher, au format POSIX. Pour corriger plus tard, modifier la même ligne et reflasher.

| Lieu | Valeur de `tz` |
| --- | --- |
| Paris, Bruxelles, Genève (par défaut) | `CET-1CEST,M3.5.0,M10.5.0/3` |
| Londres, Lisbonne | `GMT0BST,M3.5.0/1,M10.5.0` |
| Montréal, New York | `EST5EDT,M3.2.0,M11.1.0` |
| Los Angeles | `PST8PDT,M3.2.0,M11.1.0` |
| Tokyo | `JST-9` |
| Shanghai | `CST-8` |

### 3. Flasher la carte

Brancher la carte au Mac en USB-C, puis :

```sh
./scripts/flash-desk-timer.sh
```

Le script trouve la carte seul quand une seule est branchée ; sinon, lui donner le port, visible
avec `ls /dev/cu.usbmodem*`. La première compilation prend quelques minutes. Le script se termine
par « Timer flashed on … » et la carte redémarre.

### 4. Connecter la carte au Wi-Fi

<img src="docs/desk_timer/en/wifi.png" width="200" align="right" alt="Écran de configuration du Wi-Fi">

Au premier démarrage, la carte est en anglais ; elle passera en français à l'étape 5.

1. La carte affiche **Set up Wi-Fi** (« configurer le Wi-Fi ») et le nom d'un réseau,
   `DeskTimer-XXXX`.
2. Sur le téléphone, rejoindre ce réseau ; il n'a pas de mot de passe.
3. La page de configuration s'ouvre seule (sinon, ouvrir `http://192.168.4.1` dans le
   navigateur). Toucher **Configure WiFi**, choisir le réseau du bureau, saisir son mot de passe,
   puis **Save**.
4. La carte affiche **Connecting to Wi-Fi**, puis **Setting the time**, puis le cadran.

La carte retient ce réseau. Si un jour il ne répond plus pendant 20 secondes au démarrage, elle
rouvre d'elle-même le réseau `DeskTimer-XXXX` pour en choisir un autre.

### 5. Poser et régler le minuteur

La poser **prise USB en haut**, l'affichage est tourné pour cela, et la brancher sur un chargeur
USB. Elle n'a pas d'horloge sur pile : à chaque démarrage, elle reprend l'heure par le Wi-Fi.

Depuis un ordinateur ou un téléphone sur le même Wi-Fi, ouvrir **http://desktimer.local/**. Le
premier réglage de la page est la langue : choisir **Français** et enregistrer. Cette page règle
aussi le prénom du bonjour, son heure, les fenêtres du rappel debout, les durées du
pomodoro, les couleurs, l'heure en chiffres ou à aiguille, la luminosité de jour et de nuit, les
sons et le volume. Six langues : français, anglais, espagnol, portugais, chinois et japonais.

Le nom de la carte suit sa langue : `minuteur.local` en français, `temporizador.local` en espagnol
et en portugais, `desktimer.local` dans les autres langues. Une fois la carte en français, la page
est à **http://minuteur.local/**.

Le lendemain matin, à 9 h, le minuteur demande si vous êtes là : c'est le début de sa journée.

### 6. Installer l'app Mac (facultatif)

Construire l'app sur le Mac qui a vos agendas :

```sh
./scripts/build-mac-app.sh          # build/desk_timer_mac/DeskTimer-1.0.dmg
```

Sans certificat Apple Developer ID, l'app est signée pour ce Mac seulement, ce qui suffit pour son
propre usage. Pour la donner à d'autres, voir
[`apps/desk_timer_mac/README.md`](apps/desk_timer_mac/README.md).

1. Ouvrir l'image disque, glisser **Desk Timer** dans Applications, l'ouvrir. Une icône ronde
   apparaît dans la barre des menus ; l'app n'a pas d'icône dans le Dock.
2. macOS demande l'accès au calendrier, puis au réseau local : accepter les deux.
3. Dans le menu de l'icône, ouvrir **Réglages…**. Le minuteur y apparaît s'il est sur le même
   Wi-Fi. Cliquer sur **Appairer** en face de lui.

   <img src="docs/desk_timer/fr/pair.png" width="200" align="right" alt="Écran d'appairage du minuteur">

4. Le Mac et la carte affichent chacun un code à 6 chiffres. S'ils sont identiques, toucher
   **Appairer** sur la carte. Le Mac confirme : « Vos rendez-vous s'affichent maintenant sur le
   minuteur ».
5. Toujours dans les réglages, cocher les agendas qui comptent (anniversaires et jours fériés sont
   décochés d'office) et **Ouvrir au démarrage**.

Le menu de l'icône indique ensuite « Synchronisé à … ». L'app suit la langue du Mac, parmi les six
langues du minuteur.

## Mettre à jour

```sh
git pull
./scripts/bootstrap.sh               # ne réinstalle rien si les versions n'ont pas changé
./scripts/flash-desk-timer.sh
./scripts/build-mac-app.sh           # si l'app Mac est installée
```

Le flash ne réécrit que le programme : le Wi-Fi, les réglages et l'appairage restent sur la carte.
Pour l'app, remplacer l'ancienne dans Applications par la nouvelle. Mettre à jour la carte et l'app
ensemble : une app plus ancienne que la carte, ou l'inverse, fonctionne, mais fusionne les
rendez-vous qui se suivent.

## En cas de problème

| Ce qu'on voit | Ce qu'il faut faire |
| --- | --- |
| Le flash répond « No board found, or several » | Essayer un autre câble : beaucoup ne font que charger. Avec plusieurs cartes branchées, donner le port : `./scripts/flash-desk-timer.sh /dev/cu.usbmodem…`. |
| Le réseau du bureau n'apparaît pas dans la liste | La carte ne voit que le 2,4 GHz. Sur une box qui mélange les deux bandes sous un même nom, le réseau apparaît quand même. |
| La carte reste sur **Setting the time** (**Mise à l'heure** en français) | Le réseau bloque l'heure par Internet (NTP). Essayer un autre réseau, par exemple le partage de connexion du téléphone. |
| L'heure est décalée d'une ou plusieurs heures | Le fuseau horaire n'est pas le bon : voir l'étape 2, puis reflasher. |
| `minuteur.local` ne s'ouvre pas | Vérifier la langue de la carte, le nom en dépend. Sinon, ouvrir l'adresse IP de la carte, visible dans la liste des appareils de la box. |
| L'app indique « Aucun minuteur sur ce réseau » | Le Mac et la carte doivent être sur le même Wi-Fi ; les réseaux invités isolent souvent les appareils. Vérifier aussi que Desk Timer est autorisé dans Réglages Système → Confidentialité et sécurité → Réseau local. |
| L'app demande « Appairez à nouveau le minuteur » | La carte a oublié ce Mac (bouton « Oublier ce Mac » de sa page web). Refaire l'appairage de l'étape 6. |
| L'app indique « L'heure du minuteur et celle du Mac ne concordent pas » | Le fuseau de la carte n'est pas celui du Mac : voir l'étape 2. |
| Un rendez-vous n'apparaît pas | Vérifier que son agenda est coché dans l'app. Ne comptent pas les journées entières, les rendez-vous marqués *disponible*, les invitations refusées, ni ce qui sort de 8 h à 20 h. |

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
compris le bouton « Oublier ce Mac », et elle circule en clair.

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

## Pour les développeurs

### Organisation du dépôt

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
./scripts/desk-timer-screenshots.sh              # copies d'écran et illustrations de docs/, six langues
./scripts/desk-timer-video.sh                    # vidéo de démonstration en anglais, 1920 × 1080
python3 tools/desk_timer_i18n.py                 # textes sans traduction
```

Le simulateur compile le code d'écran du firmware et LVGL pour le Mac, avec les mêmes polices, et
enregistre ce que la carte afficherait.

## Licence

Le code de ce dépôt est sous licence [MIT](LICENSE). Il reprend quelques éléments sous leur propre
licence (pilote audio, polices, configuration LVGL) : voir [`THIRD_PARTY.md`](THIRD_PARTY.md) et le
dossier [`LICENSES/`](LICENSES/).

# Firmware du minuteur — AMOLED 1.75C

Fiche technique du firmware. Le fonctionnement et l'installation sont décrits dans le
[README du dépôt](../../README.fr.md).

Arduino-ESP32 3.3.11 et LVGL 8.4, pour la Waveshare ESP32-S3-Touch-AMOLED-1.75C. Un seul objet
LVGL plein écran est redessiné à la demande : chaque écran est une fonction qui trace arcs,
disques, traits et textes dans le repère logique de la maquette (360 × 360), mis à l'échelle de la
dalle 466 × 466. Affichage et tactile sont tournés de 180° pour une carte posée prise USB en haut.

## Compiler et flasher

```sh
./scripts/bootstrap.sh                               # une fois
./scripts/build-desk-timer.sh                        # compile sans toucher la carte
./scripts/flash-desk-timer.sh /dev/cu.usbmodemXXXX   # compile puis flashe
```

Le flash ne réécrit que l'application : le Wi-Fi enregistré, les réglages et l'appairage restent
dans la NVS de la carte.

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `desk_timer.ino` | écran CO5300, LVGL, tactile CST9217, bouton Key1, luminosité |
| `ui.cpp` | logique de la journée, minuteurs, rappels et dessin des écrans |
| `net.cpp` | portail Wi-Fi, heure NTP, annonce Bonjour, API de l'app Mac, page de réglages |
| `pairing.cpp` | appairage X25519 et déchiffrement AES-256-GCM des agendas (mbedTLS) |
| `audio.cpp`, `es8311.*` | codec ES8311 et lecture des sons ; pilote repris de l'exemple Waveshare |
| `settings.cpp`, `config.h` | réglages par défaut et sauvegarde en NVS |
| `i18n.cpp` | traductions espagnol, portugais, chinois et japonais, retrouvées par le texte anglais |
| `font_*.c` | Montserrat avec le Latin-1 ; `font_*_zh.c` et `font_*_ja.c` : Noto Sans CJK réduite aux caractères de l'écran |
| `lv_conf.h` | configuration LVGL propre au minuteur |
| `chimes.h` | sons, générés à la compilation par `tools/desk_timer_chimes.py`, non versionnés |

## API pour l'app Mac

La carte s'annonce en Bonjour sous `_desktimer._tcp`, avec son identifiant et son état
d'appairage dans l'enregistrement TXT.

| Requête | Rôle |
| --- | --- |
| `GET /api/info` | identifiant, nom réseau, appairée ou non |
| `POST /api/pair/start` | `{"pub", "name"}` : clé publique X25519 du Mac ; la carte affiche le code et répond avec sa clé |
| `POST /api/pair/status` | `{"pub"}` : `pending`, `accepted`, `rejected` ou `none` |
| `POST /api/agenda` | base64 de nonce + texte chiffré + étiquette ; 401 si la clé ne convient pas, 409 si le message est ancien ou d'un autre jour |

Dérivations, identiques dans l'app (`Crypto.swift`) :

```
secret = X25519(clé privée, clé publique de l'autre)
clé    = SHA-256("desk-timer key v1"  || secret || pub Mac || pub carte)
code   = SHA-256("desk-timer code v1" || secret || pub Mac || pub carte)[0..4] mod 1 000 000
envoi  = AES-256-GCM, nonce 12 octets, données associées "desk-timer agenda v1"
```

Le texte chiffré est `{"date","slots","meetings","events","ts"}` : 24 lettres pour les demi-heures
de 8 h à 20 h (`m` occupé, `.` libre), qui colorent la couronne ; les rendez-vous exacts, en
minutes depuis minuit (`"660-720,720-780"`), qui lancent chaque minuteur à la bonne minute et
gardent distincts deux rendez-vous qui se suivent ; le nombre de rendez-vous et un horodatage en
millisecondes. Sans `meetings` (app plus ancienne), la carte prend chaque bloc jaune de la couronne
pour un seul rendez-vous. La carte refuse un horodatage plus ancien que le dernier accepté ou
éloigné de plus de dix minutes de son heure.

## Traductions et polices

Chaque texte passe par `L("français", "English")`, et `i18n.cpp` en donne les quatre autres
langues. Après une modification :

```sh
python3 tools/desk_timer_i18n.py     # textes sans traduction
./tools/desk_timer_fonts.sh          # polices remises à jour, y compris les caractères CJK
```

Les polices intégrées à LVGL 8 s'arrêtent à l'ASCII : Montserrat est convertie avec le Latin-1, qui
couvre aussi l'espagnol et le portugais. Le chinois et le japonais ont leurs propres polices,
limitées aux caractères des textes et qui renvoient à Montserrat pour le latin et les chiffres.
Les sons sont la synthèse de la maquette réécrite en Python : mêmes notes, mêmes enveloppes.

## Simulateur

`./scripts/simulate-desk-timer.sh [dossier] [fr|en|es|pt|zh|ja]` compile `ui.cpp` et LVGL pour le
Mac, déroule une journée type et enregistre une image PNG par étape. Il sert aussi aux copies
d'écran (`desk-timer-screenshots.sh`) et à la vidéo de démonstration (`desk-timer-video.sh`, dont
les légendes sont dans `tools/desk_timer_sim/video.cpp`). Le décalage anti-marquage y est coupé
pour que les images restent stables.

## À valider sur la carte

- appairage complet avec l'app Mac : même code des deux côtés, puis premier agenda reçu ;
- fluidité du dessin pendant les animations (pulsation, comète) ;
- volume réel du haut-parleur et absence de souffle.

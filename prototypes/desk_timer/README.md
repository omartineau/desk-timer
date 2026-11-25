# Minuteur de bureau — maquette

Maquette HTML d'un nouveau firmware pour l'écran rond : un minuteur à secteur pour les séquences
de travail, un bonjour le matin et un rappel muet pour passer au bureau debout. Le firmware qui en découle est
[`firmware/desk_timer`](../../firmware/desk_timer/README.md).

Ouvrir `index.html` dans un navigateur, sans serveur. Seule la police Montserrat est chargée depuis
Google Fonts ; hors ligne, le navigateur prend une police proche.

## Ce que montre la maquette

| Écran | Déclencheur | Rôle |
| --- | --- | --- |
| Bonjour | heure réglée, 9 h par défaut | « Tu es là ? » ; « Pas aujourd'hui » coupe les rappels du jour |
| Ma journée | après le bonjour, ou depuis l'horloge | couronne de 24 demi-heures de 8 h à 20 h, placée comme sur un cadran ; toucher un créneau le fait passer de libre à réunion puis à focus |
| Horloge | repos | cadran de montre sans chiffres d'heure : couronne de la journée (réunions en jaune, focus en violet, temps écoulé hachuré), une graduation identique par heure et seulement 9h, 12h, 15h et 18h écrits, une aiguille des heures au choix (bâton à bout jaune par défaut, fine, dauphine, contrepoids, pastille, faisceau), le prochain événement en petit ; un lever de soleil ouvre « Ma journée », un petit minuteur ouvre le choix du minuteur |
| Choix du minuteur | bouton « Minuteur » | Pomodoro, travail profond, un focus, sprint, ou durée libre en glissant sur le cadran |
| Minuteur | lancement | secteur coloré sur un cadran de 60 minutes qui se vide dans le sens du minuteur mécanique ; couleur différente pour focus et pause, barre de séquence en bas ; en fin de séquence ou de rendez-vous, le message s'affiche 5 secondes puis disparaît seul |
| Pomodoro du créneau | début d'un créneau focus de « Ma journée » | lancé sans confirmation, en cycles 25 + 5 qui remplissent le créneau (une heure donne deux cycles) ; si la journée est validée en plein créneau, il part tout de suite pour le temps restant ; désactivable dans les réglages |
| Minuteur de rendez-vous | début d'un créneau réunion | secteur jaune pour toute la durée du rendez-vous, lancé seul ; remplace un minuteur en cours ; son propre de fin ; désactivable dans les réglages |
| Proposition | chaque heure pile, ou pile et demie | « On lance un pomodoro ? » si aucun minuteur ne tourne et que le créneau n'est pas une réunion ; disparaît seule après 3 minutes |
| Debout | calculé chaque jour | bord de l'écran qui pulse, clignote ou tourne, sans son ; pendant un minuteur, le cadran reste visible |

## Règle du rappel debout

Deux fenêtres, matin (9 h 30 à 11 h) et après-midi (14 h 30 à 16 h). Dans chacune, le rappel vise
le premier rendez-vous qui commence à une heure pile ou une demie ; sans rendez-vous, la fin de la
fenêtre. Il tombe cinq minutes avant, pour laisser le temps de monter le bureau. Il ne tombe jamais
pendant une réunion, se repousse de 5 minutes et s'arrête de lui-même après 20 minutes sans réponse.
Toutes ces valeurs se changent dans l'onglet « Réglages ».

## Sons

Six sons synthétisés dans le navigateur : Aube, Carillon, Kalimba, Goutte, Arpège et Vibraphone.
L'onglet « Sons » les fait écouter, les associe aux moments (lancement, fin de focus, fin de pause,
fin de séquence) et les exporte en WAV 22 kHz mono 16 bits, prêts à embarquer dans la flash.

## Pour le firmware

- **Carte** : la maquette simule la LCD 1.85B (360 px) et l'AMOLED 1.75C (466 px). Les deux sont
  tactiles et ont un haut-parleur. Le noir pur de l'AMOLED convient mieux à un fond noir permanent,
  mais l'horloge fixe impose de déplacer légèrement l'affichage pour éviter le marquage.
- **Heure** : synchronisation NTP par Wi-Fi au démarrage ; le rappel debout dépend d'une heure juste.
- **Réglages** : les plus fréquents restent sur l'écran (journée, choix du minuteur) ; les autres
  peuvent passer par une petite page web servie par la carte sur le réseau local.
- **Rendu** : le cadran à secteur, la couronne et les boutons correspondent à des objets LVGL
  (`lv_arc`, `lv_canvas`, `lv_button`) et à la police Montserrat fournie avec LVGL.
- **Agenda** : la journée se saisit à la main dans la maquette ; sur la carte, l'app Mac la remplit.

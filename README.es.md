# Desk Timer

[English](README.md) · [Français](README.fr.md) · **Español** · [Português](README.pt.md) · [中文](README.zh.md) · [日本語](README.ja.md)

Un temporizador de escritorio redondo que se coloca junto a tu pantalla. Muestra tu día como la
esfera de un reloj, inicia solo los pomodoros y los temporizadores de reunión, y te recuerda en
silencio que te pongas de pie antes de la siguiente reunión. Una pequeña app para Mac, opcional, le
envía las reuniones de tu calendario.

<img src="docs/desk_timer/es/scene.png" alt="El temporizador redondo sobre un escritorio, junto a un Mac que muestra el calendario del día">

El temporizador es una placa de desarrollo comercial, sin nada que soldar ni carcasa que fabricar:
la **Waveshare ESP32-S3-Touch-AMOLED-1.75C**, un microcontrolador **ESP32-S3** con Wi-Fi, una
pantalla táctil AMOLED redonda de 1,75 pulgadas y un altavoz. Se programa por USB y se coloca junto a
la pantalla, con el puerto USB hacia arriba.

<img src="docs/desk_timer/es/watch.png" width="280" alt="Esfera del reloj: el anillo muestra el día de 8:00 a 20:00">

El anillo abarca el día de 8:00 a 20:00, dispuesto como la esfera de un reloj de 12 horas: las
reuniones en amarillo, las franjas de concentración en morado y el tiempo transcurrido rayado. La
hora aparece en el centro, con el siguiente evento justo debajo; los puntos rojos marcan los avisos
para ponerte de pie.

El proyecto tiene dos partes:

- **el firmware del temporizador**, para la placa Waveshare ESP32-S3-Touch-AMOLED-1.75C;
- **Desk Timer para Mac**, una app de la barra de menús que lee tu calendario y se lo envía,
  cifrado, al temporizador.

Para montar el tuyo: [instalación paso a paso](#instalación).

## Un día con el temporizador

| | | |
| --- | --- | --- |
| <img src="docs/desk_timer/es/checkin.png" width="220"> | <img src="docs/desk_timer/es/day.png" width="220"> | <img src="docs/desk_timer/es/pomodoro.png" width="220"> |
| **Por la mañana.** A las 9:00 te pregunta si estás. *Hoy no* desactiva los avisos del día. | **Mi día.** Cada toque en una media hora la cambia de libre a reunión y a concentración. | **Franja de concentración.** Un pomodoro de 25 + 5 se inicia solo y ocupa la franja. |
| <img src="docs/desk_timer/es/meeting.png" width="220"> | <img src="docs/desk_timer/es/stand.png" width="220"> | <img src="docs/desk_timer/es/stand_timer.png" width="220"> |
| **Reunión.** Un temporizador amarillo corre durante toda la reunión. | **De pie.** Unos minutos antes de una reunión, el borde de la pantalla late. Sin sonido. | **Durante un temporizador**, solo late el borde; toca la pantalla para responder. |
| <img src="docs/desk_timer/es/picker.png" width="220"> | <img src="docs/desk_timer/es/prompt.png" width="220"> | <img src="docs/desk_timer/es/done.png" width="220"> |
| **Elegir un temporizador.** Las flechas cambian de preajuste; deslizar el dedo alrededor del dial fija cualquier duración. | **A cada hora en punto**, propone un pomodoro si no hay nada en marcha. | **Hecho.** Un timbre suave, el mensaje durante cinco segundos y vuelta a la esfera. |

Los sonidos son suaves y solo acompañan a los temporizadores; el aviso para ponerte de pie es
silencioso. Por la noche, cuando termina el día (a las 20:00 por defecto), la pantalla entra en
reposo: la hora en gris bajo una luna creciente, menos brillo, y todo lo que quedaba abierto se
cierra. Un toque despierta la esfera durante dos minutos; por la mañana (a las 7:00 por defecto)
vuelve sola. Todo el dibujo se desplaza dos píxeles cada cinco minutos para proteger la pantalla
AMOLED.

## La app para Mac, opcional

Sin ella, marcas tus reuniones a mano en el temporizador cada mañana. Con ella, no hay nada que
introducir: la app lee el calendario de tu Mac y coloca automáticamente en el anillo las reuniones
del día. Cada reunión inicia entonces su temporizador amarillo a la hora exacta, las reuniones
seguidas se mantienen separadas y el aviso para ponerte de pie sigue tu calendario real. La app
vuelve a enviar el calendario en cuanto se añade, se mueve o se cancela una reunión.

| | Sin la app para Mac | Con la app para Mac |
| --- | --- | --- |
| Reuniones en el anillo | marcadas a mano cada mañana en **Mi día** | leídas de tus calendarios, actualizadas con cada cambio |
| Temporizador amarillo y aviso para ponerte de pie antes de una reunión | sí, a partir de las franjas que marcaste | sí, a la hora exacta del calendario |
| Pomodoro, franjas de concentración, saludo de la mañana, sonidos | sí | sí |
| Qué necesitas | Wi-Fi, para la hora | Wi-Fi y un Mac en la misma red |

La app lee la app Calendario de macOS: cuenta cualquier calendario sincronizado en ella, incluidos
varios calendarios de Google o Exchange.

## Instalación

Los pasos 1 a 5 bastan para un temporizador autónomo; el paso 6 añade la app para Mac. La primera
vez, casi toda la espera se va en descargar las herramientas de compilación.

### Qué necesitas

| | |
| --- | --- |
| La placa | **Waveshare ESP32-S3-Touch-AMOLED-1.75C**, a la venta en Waveshare y sus distribuidores. Microcontrolador ESP32-S3 con Wi-Fi, pantalla táctil AMOLED redonda de 466 × 466, altavoz, 32 MB de flash, 8 MB de PSRAM ([repositorio del fabricante](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C)). Asegúrate de que sea la versión **1.75C**. |
| Un cable USB-C | que transmita datos, no uno solo de carga. Sirve para programar la placa y luego para alimentarla. |
| Un cargador USB | cualquiera, para alimentar la placa en tu escritorio. También vale un puerto de tu Mac. |
| Un Mac | macOS 14 o posterior, Apple Silicon o Intel, para compilar y programar. Los scripts no se han probado en Linux. |
| Wi-Fi de 2,4 GHz | el ESP32-S3 no ve las redes de 5 GHz. Las redes corporativas con usuario personal (WPA2-Enterprise) o con página de inicio de sesión no funcionan. |
| Espacio en disco | unos 8 GB para las herramientas de compilación del ESP32, que se descargan una sola vez. |

### 1. Preparar el Mac

Instala las herramientas de línea de comandos de Apple (Git, Python, Swift), luego
[Homebrew](https://brew.sh) si aún no lo tienes, y `arduino-cli`:

```sh
xcode-select --install
brew install arduino-cli
```

Descarga el código y prepara la compilación. `bootstrap.sh` descarga el soporte ESP32 de Arduino,
las bibliotecas de Waveshare y WiFiManager, en versiones fijadas; no toca nada fuera de la carpeta
del proyecto.

```sh
git clone https://github.com/omartineau/desk-timer.git
cd desk-timer
./scripts/bootstrap.sh
```

### 2. Configurar la zona horaria

La placa viene con la hora de París, y por ahora no se puede cambiar desde su página web. Si estás en
otro lugar, edita `tz` en [`firmware/desk_timer/config.h`](firmware/desk_timer/config.h) antes de
programarla, en formato POSIX. Para corregirla más adelante, edita la misma línea y vuelve a
programar la placa.

| Lugar | Valor de `tz` |
| --- | --- |
| París, Madrid, Bruselas, Ginebra (por defecto) | `CET-1CEST,M3.5.0,M10.5.0/3` |
| Londres, Lisboa | `GMT0BST,M3.5.0/1,M10.5.0` |
| Montreal, Nueva York | `EST5EDT,M3.2.0,M11.1.0` |
| Los Ángeles | `PST8PDT,M3.2.0,M11.1.0` |
| Ciudad de México | `CST6` |
| Buenos Aires | `<-03>3` |
| Tokio | `JST-9` |
| Shanghái | `CST-8` |

### 3. Programar la placa

Conecta la placa al Mac con el cable USB-C y luego:

```sh
./scripts/flash-desk-timer.sh
```

El script encuentra la placa por sí solo cuando solo hay una conectada; si no, indícale el puerto,
que aparece con `ls /dev/cu.usbmodem*`. La primera compilación tarda unos minutos. El script termina
con “Minuteur flashé sur …” (“temporizador programado en …”) y la placa se reinicia.

### 4. Conectar la placa al Wi-Fi

<img src="docs/desk_timer/fr/wifi.png" width="200" align="right" alt="Pantalla de configuración del Wi-Fi, en francés en el primer arranque">

En el primer arranque, la placa está en francés; la pasarás a español en el paso 5.

1. La placa muestra **Wi-Fi à configurer** (“configurar el Wi-Fi”) y un nombre de red,
   `Minuteur-XXXX`.
2. En tu móvil, conéctate a esa red; no tiene contraseña.
3. La página de configuración se abre sola (si no, abre `http://192.168.4.1` en el navegador). Toca
   **Configure WiFi**, elige tu red, escribe su contraseña y luego **Save**.
4. La placa muestra **Connexion au Wi-Fi** (“conectando”), luego **Mise à l'heure** (“ajustando la
   hora”) y después la esfera.

La placa recuerda esta red. Si algún día no responde en 20 segundos al arrancar, la placa vuelve a
abrir la red `Minuteur-XXXX` para que elijas otra.

### 5. Colocar y configurar el temporizador

Colócalo **con el puerto USB hacia arriba**, ya que la pantalla está girada para esa posición, y
conéctalo a un cargador USB. No tiene reloj con batería: en cada arranque vuelve a obtener la hora
por Wi-Fi.

Desde un ordenador o un móvil conectado al mismo Wi-Fi, abre **http://minuteur.local/**. El primer
ajuste de esa página es el idioma: elige **Español** y guarda. Esta página también permite ajustar el
nombre del saludo de la mañana y su hora, las franjas del aviso para ponerte de pie, la duración de
los pomodoros, los colores, la hora en cifras o con aguja, el brillo de día y de noche, los sonidos y
el volumen. Seis idiomas: inglés, francés, español, portugués, chino y japonés.

El nombre de red de la placa depende de su idioma: `desktimer.local` en inglés, chino y japonés,
`minuteur.local` en francés y `temporizador.local` en español y portugués. Una vez en español, la
página está en **http://temporizador.local/**.

A la mañana siguiente, a las 9:00, el temporizador te pregunta si estás: así empieza su día.

### 6. Instalar la app para Mac (opcional)

Compila la app en el Mac que tiene tus calendarios:

```sh
./scripts/build-mac-app.sh          # build/desk_timer_mac/DeskTimer-1.0.dmg
```

Sin un certificado Apple Developer ID, la app se firma solo para este Mac, lo que basta para tu
propio uso. Para dársela a otras personas, consulta [`apps/desk_timer_mac/README.md`](apps/desk_timer_mac/README.md).

1. Abre la imagen de disco, arrastra **Desk Timer** a Aplicaciones y ábrela. Aparece un icono
   redondo en la barra de menús; la app no tiene icono en el Dock.
2. macOS pide acceso a tu calendario y luego a la red local: permite ambos.
3. En el menú del icono, abre **Ajustes…**. El temporizador aparece ahí si está en el mismo Wi-Fi.
   Haz clic en **Emparejar** junto a él.

   <img src="docs/desk_timer/es/pair.png" width="200" align="right" alt="Pantalla de emparejamiento en el temporizador">

4. El Mac y la placa muestran cada uno un código de 6 cifras. Si coinciden, toca **Emparejar** en
   la placa. El Mac lo confirma: “Emparejado. Tus reuniones ya aparecen en el temporizador.”
5. Sin salir de los ajustes, marca los calendarios que cuentan (los cumpleaños y los festivos están
   desmarcados por defecto) y **Abrir al iniciar sesión**.

El menú del icono muestra entonces “Sincronizado a las …”. La app sigue el idioma del Mac, entre los
seis idiomas del temporizador.

## Actualizar

```sh
git pull
./scripts/bootstrap.sh               # no reinstala nada si las versiones no han cambiado
./scripts/flash-desk-timer.sh
./scripts/build-mac-app.sh           # si usas la app para Mac
```

Programar la placa solo reescribe el programa: el Wi-Fi, los ajustes y el emparejamiento se
conservan en la placa. Para la app, sustituye la antigua por la nueva en Aplicaciones. Actualiza la
placa y la app a la vez: una app más antigua que la placa, o al revés, sigue funcionando pero junta
las reuniones seguidas.

## Solución de problemas

| Lo que ves | Qué hacer |
| --- | --- |
| Al programar aparece “Port ambigu ou absent” (ningún puerto o varios) | Prueba con otro cable: muchos solo cargan. Con varias placas conectadas, indica el puerto: `./scripts/flash-desk-timer.sh /dev/cu.usbmodem…`. |
| Tu red no aparece en la lista | La placa solo ve el 2,4 GHz. En un router que usa el mismo nombre para las dos bandas, la red aparece igualmente. |
| La placa se queda en **Mise à l'heure** / **Ajustando la hora** | La red bloquea la hora por internet (NTP). Prueba con otra red, por ejemplo el punto de acceso de tu móvil. |
| La hora está desfasada una o varias horas | La zona horaria es incorrecta: consulta el paso 2 y vuelve a programar la placa. |
| `temporizador.local` no se abre | Comprueba el idioma de la placa, ya que el nombre depende de él. Si no, abre la dirección IP de la placa, que aparece entre los dispositivos de tu router. |
| La app dice “No hay ningún temporizador en esta red” | El Mac y la placa deben estar en el mismo Wi-Fi; las redes de invitados suelen aislar los dispositivos. Comprueba también que Desk Timer tenga permiso en Ajustes del Sistema → Privacidad y seguridad → Red local. |
| La app te pide “Vuelve a emparejar el temporizador” | La placa ha olvidado este Mac (botón **Olvidar este Mac** en su página web). Vuelve a emparejarlos como en el paso 6. |
| La app dice “La hora del temporizador y la de este Mac no coinciden.” | La zona horaria de la placa no es la del Mac: consulta el paso 2. |
| Una reunión no aparece | Comprueba que su calendario esté marcado en la app. No cuentan los eventos de todo el día, los marcados como *libre*, las invitaciones rechazadas ni nada fuera de la franja de 8:00 a 20:00. |

## Seguridad

| Medida | Efecto |
| --- | --- |
| Emparejamiento por intercambio de claves X25519, con un código de 6 cifras confirmado en la placa | ningún secreto viaja por la red; nadie conectado a ella puede interponerse |
| Clave guardada en el llavero del Mac y en la memoria de la placa | una clave por temporizador, nunca exportada |
| Actualizaciones cifradas y autenticadas con AES-256-GCM, con marca de tiempo | la placa rechaza una actualización falsificada, modificada o reenviada |
| La app envía, la placa recibe | nada escucha en el Mac |
| Datos mínimos | horas de inicio y fin de las reuniones del día; sin títulos, nombres ni asistentes |
| Sandbox de macOS, hardened runtime, firma Developer ID | la app solo puede leer el calendario y abrir conexiones salientes |

Solo cuentan las reuniones que te marcan como ocupado: ni los eventos de todo el día, ni los marcados
como *libre*, ni las invitaciones rechazadas.

Límites conocidos: la página de ajustes de la placa está abierta a cualquiera que esté en el mismo
Wi-Fi, incluido el botón **Olvidar este Mac**, y viaja sin cifrar.

## Botones

El botón **Key1** siempre hace la acción evidente de la pantalla actual:

| Pantalla | Key1 |
| --- | --- |
| Esfera | abre el selector de temporizador |
| Selector de temporizador | inicia el temporizador mostrado |
| Temporizador en marcha | abre o cierra su menú (pausa, fase siguiente, detener) |
| Saludo de la mañana | responde que sí |
| Mi día | confirma el día |
| Propuesta de temporizador | lo inicia |
| Aviso para ponerte de pie | lo da por hecho, incluso sobre un temporizador |
| Emparejamiento | confirma el emparejamiento |
| Reposo nocturno | despierta la esfera |

Key2 no se usa: está conectado a la gestión de energía, y una pulsación larga apaga la placa. En la
esfera, el **amanecer** abre *Mi día* y el **pequeño temporizador** abre el selector de
temporizador.

## Para desarrolladores

La documentación técnica de cada parte está en francés.

### Organización del repositorio

| Carpeta | Contenido |
| --- | --- |
| [`firmware/desk_timer/`](firmware/desk_timer/README.md) | Firmware Arduino-ESP32 y LVGL 8: pantalla, día, temporizadores, red, emparejamiento, traducciones, fuentes |
| [`apps/desk_timer_mac/`](apps/desk_timer_mac/README.md) | App para Mac en SwiftUI |
| [`prototypes/desk_timer/`](prototypes/desk_timer/README.md) | Maqueta HTML de la pantalla, usada para diseñar la interfaz |
| `tools/` | sonidos, fuentes, comprobación de traducciones, simulador de pantalla, ilustración del README |
| `scripts/` | instalación de herramientas, compilación, programación, capturas, vídeo, app para Mac |
| `docs/desk_timer/` | capturas e ilustración del README en los seis idiomas |

### Trabajar sin la placa

```sh
./scripts/simulate-desk-timer.sh                 # un día típico, una imagen por paso
./scripts/desk-timer-screenshots.sh              # capturas e ilustraciones en docs/, seis idiomas
./scripts/desk-timer-video.sh                    # vídeo de demostración en inglés, 1920 × 1080
python3 tools/desk_timer_i18n.py                 # cadenas sin traducir
```

El simulador compila para el Mac el código de pantalla del firmware y LVGL, con las mismas fuentes,
y guarda lo que mostraría la placa.

## Licencia

El código de este repositorio está bajo la licencia [MIT](LICENSE). Incluye algunos componentes con
sus propias licencias (controlador de audio, fuentes, configuración de LVGL): consulta
[`THIRD_PARTY.md`](THIRD_PARTY.md) y la carpeta [`LICENSES/`](LICENSES/).

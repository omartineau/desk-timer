# Desk Timer

[English](README.md) · [Français](README.fr.md) · [Español](README.es.md) · **Português** · [中文](README.zh.md) · [日本語](README.ja.md)

Um temporizador de mesa redondo, que fica ao lado da tela. Ele mostra o seu dia como o mostrador de
um relógio, inicia sozinho os pomodoros e os temporizadores de reunião e lembra você, sem fazer
barulho, de ficar em pé antes da próxima reunião. Um pequeno app para Mac, opcional, envia a ele as
reuniões da sua agenda.

<img src="docs/desk_timer/pt/scene.png" alt="O temporizador redondo sobre a mesa, ao lado de um Mac que mostra a agenda do dia">

O temporizador é uma placa de desenvolvimento comprada pronta, sem nada para soldar nem caixa para
montar: a **Waveshare ESP32-S3-Touch-AMOLED-1.75C**, um microcontrolador **ESP32-S3** com Wi-Fi, uma
tela AMOLED redonda e sensível ao toque de 1,75 polegada e um alto-falante. Você grava o firmware
pela USB e a coloca ao lado da tela, com a porta USB para cima.

<img src="docs/desk_timer/pt/watch.png" width="280" alt="Mostrador: o anel mostra o dia das 8h às 20h">

O anel cobre o dia das 8h às 20h, disposto como num mostrador de 12 horas: reuniões em amarelo,
horários de foco em roxo e o tempo já passado hachurado. A hora fica no centro, com o próximo evento
logo abaixo; os pontos vermelhos marcam os lembretes para ficar em pé.

O projeto tem duas partes:

- **o firmware do temporizador**, para a placa Waveshare ESP32-S3-Touch-AMOLED-1.75C;
- **Desk Timer para Mac**, um app da barra de menus que lê a sua agenda e a envia, criptografada, ao
  temporizador.

Para montar o seu: [instalação passo a passo](#instalação).

## Um dia com o temporizador

| | | |
| --- | --- | --- |
| <img src="docs/desk_timer/pt/checkin.png" width="220"> | <img src="docs/desk_timer/pt/day.png" width="220"> | <img src="docs/desk_timer/pt/pomodoro.png" width="220"> |
| **De manhã.** Às 9h, ele pergunta se você está aí. *Hoje não* desliga os lembretes do dia. | **Meu dia.** Tocar numa meia hora alterna entre livre, reunião e foco. | **Horário de foco.** Um pomodoro 25 + 5 começa sozinho e preenche o horário. |
| <img src="docs/desk_timer/pt/meeting.png" width="220"> | <img src="docs/desk_timer/pt/stand.png" width="220"> | <img src="docs/desk_timer/pt/stand_timer.png" width="220"> |
| **Reunião.** Um temporizador amarelo corre durante toda a reunião. | **Em pé.** Alguns minutos antes de uma reunião, a borda da tela pulsa. Sem som. | **Durante um temporizador**, só a borda pulsa; toque na tela para responder. |
| <img src="docs/desk_timer/pt/picker.png" width="220"> | <img src="docs/desk_timer/pt/prompt.png" width="220"> | <img src="docs/desk_timer/pt/done.png" width="220"> |
| **Escolher um temporizador.** As setas trocam de predefinição; arrastar em volta do mostrador ajusta qualquer duração. | **Na hora cheia**, ele sugere um pomodoro se nada estiver rodando. | **Fim.** Um toque suave, a mensagem por cinco segundos e depois o mostrador. |

Os sons são suaves e só acompanham os temporizadores; o lembrete para ficar em pé é silencioso. À
noite, quando o dia termina (20h por padrão), a tela entra em repouso: a hora em cinza sob uma lua
crescente, o brilho reduzido, e o que ainda estava aberto se fecha. Um toque reacende o mostrador
por dois minutos; de manhã (7h por padrão), ele volta sozinho. O desenho inteiro se desloca dois
pixels a cada cinco minutos para preservar a tela AMOLED.

## O app para Mac, opcional

Sem ele, você marca as suas reuniões à mão no temporizador toda manhã. Com ele, não há nada para
digitar: o app lê a agenda do Mac e coloca automaticamente as reuniões do dia no anel. Cada reunião
então inicia o seu temporizador amarelo no horário exato, reuniões seguidas continuam separadas e o
lembrete para ficar em pé acompanha a sua agenda real. O app envia a agenda de novo assim que uma
reunião é adicionada, movida ou cancelada.

| | Sem o app para Mac | Com o app para Mac |
| --- | --- | --- |
| Reuniões no anel | marcadas à mão toda manhã em **Meu dia** | lidas das suas agendas, atualizadas a cada mudança |
| Temporizador amarelo e lembrete para ficar em pé antes de uma reunião | sim, a partir dos horários que você marcou | sim, no horário exato da agenda |
| Pomodoro, horários de foco, bom-dia, sons | sim | sim |
| Do que você precisa | Wi-Fi, para a hora | Wi-Fi e um Mac na mesma rede |

O app lê o app Calendário do macOS: toda agenda sincronizada nele conta, inclusive várias agendas do
Google ou do Exchange.

## Instalação

As etapas 1 a 5 bastam para um temporizador independente; a etapa 6 acrescenta o app para Mac. Na
primeira vez, a maior parte da espera é o download das ferramentas de compilação.

### Do que você precisa

| | |
| --- | --- |
| A placa | **Waveshare ESP32-S3-Touch-AMOLED-1.75C**, vendida pela Waveshare e seus revendedores. Microcontrolador ESP32-S3 com Wi-Fi, tela AMOLED redonda de 466 × 466 sensível ao toque, alto-falante, 32 MB de flash, 8 MB de PSRAM ([repositório do fabricante](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C)). Confira se é a versão **1.75C**. |
| Um cabo USB-C | que transmita dados, e não um cabo só de carga. Ele serve para gravar a placa e depois para alimentá-la. |
| Um carregador USB | qualquer um, para alimentar a placa na mesa. Uma porta do Mac também serve. |
| Um Mac | macOS 14 ou posterior, Apple Silicon ou Intel, para compilar e gravar. Os scripts não foram testados no Linux. |
| Wi-Fi de 2,4 GHz | o ESP32-S3 não enxerga redes de 5 GHz. Redes corporativas com login pessoal (WPA2-Enterprise) ou com página de acesso não funcionam. |
| Espaço em disco | cerca de 8 GB para as ferramentas de compilação do ESP32, baixadas uma única vez. |

### 1. Prepare o Mac

Instale as ferramentas de linha de comando da Apple (Git, Python, Swift), depois o
[Homebrew](https://brew.sh), se você ainda não tiver, e o `arduino-cli`:

```sh
xcode-select --install
brew install arduino-cli
```

Baixe o código e prepare a compilação. O `bootstrap.sh` baixa o suporte ao ESP32 do Arduino, as
bibliotecas da Waveshare e o WiFiManager, em versões fixas; ele não mexe em nada fora da pasta do
projeto.

```sh
git clone https://github.com/omartineau/desk-timer.git
cd desk-timer
./scripts/bootstrap.sh
```

### 2. Ajuste o fuso horário

A placa vem com o horário de Paris, e isso ainda não pode ser alterado pela página web dela. Em
qualquer outro lugar, edite `tz` em [`firmware/desk_timer/config.h`](firmware/desk_timer/config.h)
antes de gravar, no formato POSIX. Para corrigir depois, edite a mesma linha e grave de novo.

| Local | Valor de `tz` |
| --- | --- |
| Paris, Bruxelas, Genebra (padrão) | `CET-1CEST,M3.5.0,M10.5.0/3` |
| Londres, Lisboa | `GMT0BST,M3.5.0/1,M10.5.0` |
| Montreal, Nova York | `EST5EDT,M3.2.0,M11.1.0` |
| Los Angeles | `PST8PDT,M3.2.0,M11.1.0` |
| São Paulo | `<-03>3` |
| Tóquio | `JST-9` |
| Xangai | `CST-8` |

### 3. Grave a placa

Conecte a placa ao Mac com o cabo USB-C e depois rode:

```sh
./scripts/flash-desk-timer.sh
```

O script encontra a placa sozinho quando só uma está conectada; caso contrário, informe a porta,
listada por `ls /dev/cu.usbmodem*`. A primeira compilação leva alguns minutos. O script termina com
“Minuteur flashé sur …” (“temporizador gravado em …”) e a placa reinicia.

### 4. Conecte a placa ao Wi-Fi

<img src="docs/desk_timer/fr/wifi.png" width="200" align="right" alt="Tela de configuração do Wi-Fi, em francês na primeira inicialização">

Na primeira inicialização, a placa fala francês; você vai mudar para português na etapa 5.

1. A placa mostra **Wi-Fi à configurer** (“configure o Wi-Fi”) e o nome de uma rede, `Minuteur-XXXX`.
2. No celular, conecte-se a essa rede; ela não tem senha.
3. A página de configuração abre sozinha (se não abrir, acesse `http://192.168.4.1` no navegador).
   Toque em **Configure WiFi**, escolha a sua rede, digite a senha e toque em **Save**.
4. A placa mostra **Connexion au Wi-Fi** (“conectando”), depois **Mise à l'heure** (“acertando a
   hora”) e então o mostrador.

A placa memoriza essa rede. Se um dia ela não responder em 20 segundos na inicialização, a placa
abre de novo a rede `Minuteur-XXXX` para você escolher outra.

### 5. Posicione e configure o temporizador

Coloque-o em pé **com a porta USB para cima**, já que a imagem é girada para essa posição, e ligue-o
num carregador USB. Ele não tem relógio com bateria: a cada inicialização, busca a hora de novo
pelo Wi-Fi.

Num computador ou celular conectado ao mesmo Wi-Fi, abra **http://minuteur.local/**. A primeira
opção dessa página é o idioma: escolha **Português** e salve. A página também define o nome exibido
no bom-dia e o horário dele, as janelas do lembrete para ficar em pé, as durações do pomodoro, as
cores, a hora em números ou com ponteiro, o brilho de dia e de noite, os sons e o volume. São seis
idiomas: inglês, francês, espanhol, português, chinês e japonês.

O nome da placa na rede acompanha o idioma: `desktimer.local` em inglês, chinês e japonês,
`minuteur.local` em francês e `temporizador.local` em espanhol e português. Depois de mudar para
português, a página fica em **http://temporizador.local/**.

Na manhã seguinte, às 9h, o temporizador pergunta se você está aí: é assim que o dia dele começa.

### 6. Instale o app para Mac (opcional)

Compile o app no Mac que tem as suas agendas:

```sh
./scripts/build-mac-app.sh          # build/desk_timer_mac/DeskTimer-1.0.dmg
```

Sem um certificado Apple Developer ID, o app é assinado só para este Mac, o que basta para uso
próprio. Para distribuí-lo a outras pessoas, veja [`apps/desk_timer_mac/README.md`](apps/desk_timer_mac/README.md).

1. Abra a imagem de disco, arraste o **Desk Timer** para Aplicativos e abra-o. Um ícone redondo
   aparece na barra de menus; o app não tem ícone no Dock.
2. O macOS pede acesso à sua agenda e depois à rede local: permita os dois.
3. No menu do ícone, abra **Ajustes…**. O temporizador aparece ali se estiver no mesmo Wi-Fi.
   Clique em **Parear** ao lado dele.

   <img src="docs/desk_timer/pt/pair.png" width="200" align="right" alt="Tela de pareamento no temporizador">

4. O Mac e a placa mostram, cada um, um código de 6 dígitos. Se forem iguais, toque em **Parear** na
   placa. O Mac confirma: “Pareado. Suas reuniões agora aparecem no temporizador.”
5. Ainda nos ajustes, marque as agendas que contam (aniversários e feriados vêm desmarcados por
   padrão) e **Abrir ao iniciar sessão**.

O menu do ícone passa então a mostrar “Sincronizado às …”. O app segue o idioma do Mac, entre os
seis idiomas do temporizador.

## Atualização

```sh
git pull
./scripts/bootstrap.sh               # não reinstala nada se as versões não mudaram
./scripts/flash-desk-timer.sh
./scripts/build-mac-app.sh           # se você usa o app para Mac
```

A gravação só reescreve o programa: o Wi-Fi, os ajustes e o pareamento continuam na placa. Para o
app, substitua o antigo em Aplicativos pelo novo. Atualize a placa e o app juntos: um app mais antigo
que a placa, ou o contrário, ainda funciona, mas junta as reuniões seguidas numa só.

## Solução de problemas

| O que você vê | O que fazer |
| --- | --- |
| A gravação diz “Port ambigu ou absent” (nenhuma porta ou várias) | Tente outro cabo: muitos só carregam. Com várias placas conectadas, informe a porta: `./scripts/flash-desk-timer.sh /dev/cu.usbmodem…`. |
| A sua rede não aparece na lista | A placa só enxerga 2,4 GHz. Num roteador que usa o mesmo nome nas duas bandas, a rede aparece mesmo assim. |
| A placa fica parada em **Mise à l'heure** / **Acertando a hora** | A rede bloqueia a hora pela internet (NTP). Tente outra rede, por exemplo o hotspot do celular. |
| A hora está adiantada ou atrasada uma ou mais horas | O fuso horário está errado: veja a etapa 2 e grave de novo. |
| `temporizador.local` não abre | Confira o idioma da placa, porque o nome depende dele. Senão, abra o endereço IP da placa, que aparece na lista de dispositivos do roteador. |
| O app diz “Nenhum temporizador nesta rede” | O Mac e a placa precisam estar no mesmo Wi-Fi; redes de convidados costumam isolar os dispositivos. Verifique também se o Desk Timer está autorizado em Ajustes do Sistema → Privacidade e Segurança → Rede Local. |
| O app pede “Pareie o temporizador de novo” | A placa esqueceu este Mac (botão **Esquecer este Mac** na página web dela). Pareie de novo como na etapa 6. |
| O app diz “O relógio do temporizador e o deste Mac não coincidem.” | O fuso horário da placa não é o mesmo do Mac: veja a etapa 2. |
| Uma reunião não aparece | Verifique se a agenda dela está marcada no app. Eventos de dia inteiro, eventos marcados como *disponível*, convites recusados e tudo o que fica fora das 8h às 20h não contam. |

## Segurança

| Medida | Efeito |
| --- | --- |
| Pareamento por troca de chaves X25519, com código de 6 dígitos confirmado na placa | nenhum segredo trafega pela rede; ninguém nela consegue se interpor |
| Chave guardada no porta-chaves do Mac e na memória da placa | uma chave por temporizador, nunca exportada |
| Envios criptografados e autenticados com AES-256-GCM, com carimbo de hora | a placa rejeita um envio forjado, alterado ou repetido |
| O app envia, a placa recebe | nada fica escutando no Mac |
| Dados mínimos | horários de início e fim das reuniões do dia; sem títulos, nomes ou participantes |
| Sandbox do macOS, hardened runtime, assinatura Developer ID | o app só consegue ler a agenda e abrir conexões de saída |

Só contam as reuniões que deixam você ocupado: não contam eventos de dia inteiro, eventos marcados
como *disponível* nem convites recusados.

Limites conhecidos: a página de ajustes da placa fica aberta a qualquer pessoa no mesmo Wi-Fi,
inclusive o botão **Esquecer este Mac**, e trafega sem criptografia.

## Botões

O botão **Key1** sempre faz a ação óbvia da tela atual:

| Tela | Key1 |
| --- | --- |
| Mostrador | abre o seletor de temporizador |
| Seletor de temporizador | inicia o temporizador mostrado |
| Temporizador em andamento | abre ou fecha o menu dele (pausar, próxima fase, parar) |
| Bom-dia | responde sim |
| Meu dia | confirma o dia |
| Sugestão de temporizador | inicia o temporizador |
| Lembrete para ficar em pé | marca como feito, mesmo sobre um temporizador |
| Pareamento | confirma o pareamento |
| Repouso noturno | reacende o mostrador |

O Key2 não é usado: ele está ligado ao gerenciamento de energia, e um toque longo desliga a placa.
No mostrador, o **nascer do sol** abre *Meu dia* e o **pequeno temporizador** abre o seletor de
temporizador.

## Para desenvolvedores

A documentação técnica de cada parte está em francês.

### Organização do repositório

| Pasta | Conteúdo |
| --- | --- |
| [`firmware/desk_timer/`](firmware/desk_timer/README.md) | firmware Arduino-ESP32 e LVGL 8: tela, dia, temporizadores, rede, pareamento, traduções, fontes |
| [`apps/desk_timer_mac/`](apps/desk_timer_mac/README.md) | app para Mac em SwiftUI |
| [`prototypes/desk_timer/`](prototypes/desk_timer/README.md) | maquete HTML da tela, usada para projetar a interface |
| `tools/` | sons, fontes, verificação das traduções, simulador da tela, ilustração do README |
| `scripts/` | instalação das ferramentas, compilação, gravação, capturas de tela, vídeo, app para Mac |
| `docs/desk_timer/` | capturas de tela e ilustração do README nos seis idiomas |

### Trabalhar sem a placa

```sh
./scripts/simulate-desk-timer.sh                 # um dia típico, uma imagem por etapa
./scripts/desk-timer-screenshots.sh              # capturas de tela e ilustrações em docs/, seis idiomas
./scripts/desk-timer-video.sh                    # vídeo de demonstração em inglês, 1920 × 1080
python3 tools/desk_timer_i18n.py                 # textos sem tradução
```

O simulador compila o código de tela do firmware e a LVGL para o Mac, com as mesmas fontes, e salva
o que a placa mostraria.

## Licença

O código deste repositório está sob a licença [MIT](LICENSE). Ele inclui alguns componentes com
licenças próprias (driver de áudio, fontes, configuração da LVGL): veja [`THIRD_PARTY.md`](THIRD_PARTY.md)
e a pasta [`LICENSES/`](LICENSES/).

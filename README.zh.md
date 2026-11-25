# Desk Timer

[English](README.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português](README.pt.md) · **中文** · [日本語](README.ja.md)

一个放在屏幕旁边的圆形桌面计时器。它像表盘一样显示你的一天，会自动启动番茄钟和会议计时，并在下一场会议前无声地提醒你站起来。另有一个可选的小巧 Mac 应用，负责把日历中的会议发送给它。

<img src="docs/desk_timer/zh/scene.png" alt="桌上的圆形计时器，旁边的 Mac 显示着今天的日历">

计时器就是一块现成的开发板，不用焊接，也不用做外壳：**Waveshare ESP32-S3-Touch-AMOLED-1.75C**，搭载带 Wi-Fi 的 **ESP32-S3** 微控制器、1.75 英寸圆形 AMOLED 触摸屏和扬声器。通过 USB 刷入固件后，把它立在屏幕旁边，USB 接口朝上即可。

<img src="docs/desk_timer/zh/watch.png" width="280" alt="表盘：圆环显示 8 点至 20 点的一天">

圆环覆盖 8 点至 20 点的一天，排布方式与 12 小时表盘相同：会议为黄色，专注时段为紫色，已过去的时间用斜线标出。时间显示在中央，下方是下一个事件；红点表示站立提醒。

项目分为两部分：

- **计时器固件**，用于 Waveshare ESP32-S3-Touch-AMOLED-1.75C 开发板；
- **Desk Timer for Mac**，一个菜单栏应用，读取你的日历并加密发送给计时器。

想自己做一个：[分步安装](#安装)。

## 计时器陪伴的一天

| | | |
| --- | --- | --- |
| <img src="docs/desk_timer/zh/checkin.png" width="220"> | <img src="docs/desk_timer/zh/day.png" width="220"> | <img src="docs/desk_timer/zh/pomodoro.png" width="220"> |
| **早上。** 9 点时它会问你今天在不在。选 *今天不在* 会关闭当天的提醒。 | **我的一天。** 点按某个半小时，它会在空闲、会议、专注之间切换。 | **专注时段。** 25 + 5 的番茄钟自动开始，填满整个时段。 |
| <img src="docs/desk_timer/zh/meeting.png" width="220"> | <img src="docs/desk_timer/zh/stand.png" width="220"> | <img src="docs/desk_timer/zh/stand_timer.png" width="220"> |
| **会议。** 黄色计时器贯穿整场会议。 | **站起来。** 会议开始前几分钟，屏幕边缘开始脉动，没有声音。 | **计时进行中**只有边缘脉动；点按屏幕即可回应。 |
| <img src="docs/desk_timer/zh/picker.png" width="220"> | <img src="docs/desk_timer/zh/prompt.png" width="220"> | <img src="docs/desk_timer/zh/done.png" width="220"> |
| **选择计时器。** 用箭头切换预设；沿表盘拖动可设定任意时长。 | **整点时**，如果没有计时在运行，它会建议开始一个番茄钟。 | **完成。** 一声轻柔的提示音，消息显示五秒，然后回到表盘。 |

声音很轻，只在计时时出现；站立提醒始终无声。晚上一天结束后（默认 20 点），屏幕进入休眠：新月下方以灰色显示时间，亮度降低，所有未关闭的内容都会关闭。点按一下可唤醒表盘两分钟；早上（默认 7 点）它会自动亮起。为了保护 AMOLED 屏幕，整个画面每五分钟偏移两个像素。

## Mac 应用（可选）

没有它，你每天早上要在计时器上手动标出会议。有了它，什么都不用输入：应用读取 Mac 上的日历，自动把当天的会议放到圆环上。之后每场会议都会准时启动黄色计时器，紧挨着的会议也会分开显示，站立提醒则跟随你真实的日程。只要有会议被添加、移动或取消，应用就会重新发送日历。

| | 不用 Mac 应用 | 使用 Mac 应用 |
| --- | --- | --- |
| 圆环上的会议 | 每天早上在 **我的一天** 中手动标出 | 从你的日历读取，每次变动都会更新 |
| 会议前的黄色计时器和站立提醒 | 有，依据你输入的时段 | 有，与日历时间完全一致 |
| 番茄钟、专注时段、早安问候、声音 | 有 | 有 |
| 你需要 | Wi-Fi，用于获取时间 | Wi-Fi，以及一台在同一网络中的 Mac |

应用读取的是 macOS 的“日历”应用：凡是同步到那里的日历都算在内，包括多个 Google 或 Exchange 日历。

## 安装

只做第 1 到第 5 步就能得到一个独立使用的计时器；第 6 步加上 Mac 应用。第一次安装时，大部分时间花在下载编译工具上。

### 准备清单

| | |
| --- | --- |
| 开发板 | **Waveshare ESP32-S3-Touch-AMOLED-1.75C**，可在 Waveshare 及其经销商处购买。ESP32-S3 微控制器，带 Wi-Fi，466 × 466 圆形 AMOLED 触摸屏，扬声器，32 MB 闪存，8 MB PSRAM（[厂商代码仓库](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C)）。请确认买的是 **1.75C** 版本。 |
| 一根 USB-C 数据线 | 必须能传输数据，不能是只能充电的线。先用它刷写开发板，之后用它供电。 |
| 一个 USB 充电器 | 任意一个都行，用来在桌上给开发板供电。Mac 上的接口也可以。 |
| 一台 Mac | macOS 14 或更高版本，Apple 芯片或 Intel 均可，用于编译和刷写。脚本尚未在 Linux 上测试过。 |
| 2.4 GHz Wi-Fi | ESP32-S3 无法发现 5 GHz 网络。需要个人账号登录的企业网络（WPA2-Enterprise）或带登录页面的网络无法使用。 |
| 磁盘空间 | ESP32 编译工具约需 8 GB，只下载一次。 |

### 1. 准备 Mac

安装 Apple 的命令行工具（Git、Python、Swift），如果还没有 [Homebrew](https://brew.sh) 就先装上，然后安装 `arduino-cli`：

```sh
xcode-select --install
brew install arduino-cli
```

获取代码并准备编译环境。`bootstrap.sh` 会按固定版本下载 Arduino 的 ESP32 支持包、Waveshare 的库和 WiFiManager；它不会改动项目文件夹以外的任何内容。

```sh
git clone https://github.com/omartineau/desk-timer.git
cd desk-timer
./scripts/bootstrap.sh
```

### 2. 设置时区

开发板默认使用巴黎时间，目前还不能在它的网页上修改。如果你在其他地方，请在刷写前修改 [`firmware/desk_timer/config.h`](firmware/desk_timer/config.h) 中的 `tz`，格式为 POSIX。之后想改，修改同一行再重新刷写即可。

| 地点 | `tz` 值 |
| --- | --- |
| 巴黎、布鲁塞尔、日内瓦（默认） | `CET-1CEST,M3.5.0,M10.5.0/3` |
| 上海、北京 | `CST-8` |
| 台北 | `CST-8` |
| 香港 | `HKT-8` |
| 伦敦、里斯本 | `GMT0BST,M3.5.0/1,M10.5.0` |
| 蒙特利尔、纽约 | `EST5EDT,M3.2.0,M11.1.0` |
| 洛杉矶 | `PST8PDT,M3.2.0,M11.1.0` |
| 东京 | `JST-9` |

### 3. 刷写开发板

用 USB-C 数据线把开发板连接到 Mac，然后运行：

```sh
./scripts/flash-desk-timer.sh
```

如果只连接了一块开发板，脚本会自动找到它；否则请指定端口，可用 `ls /dev/cu.usbmodem*` 列出。第一次编译需要几分钟。脚本最后会显示“Minuteur flashé sur …”（已刷写到……），随后开发板重启。

### 4. 将开发板连接到 Wi-Fi

<img src="docs/desk_timer/fr/wifi.png" width="200" align="right" alt="Wi-Fi 设置界面，首次启动时为法语">

首次启动时开发板显示的是法语；你会在第 5 步把它切换为中文。

1. 开发板显示 **Wi-Fi à configurer**（“设置 Wi-Fi”）和一个网络名称 `Minuteur-XXXX`。
2. 用手机连接这个网络，它没有密码。
3. 设置页面会自动打开（如果没有，请在浏览器中打开 `http://192.168.4.1`）。点按 **Configure WiFi**，选择你的网络，输入密码，然后点 **Save**。
4. 开发板依次显示 **Connexion au Wi-Fi**（“正在连接”）、**Mise à l'heure**（“正在校准时间”），然后是表盘。

开发板会记住这个网络。如果某天启动时它在 20 秒内没有连上，开发板会重新开启 `Minuteur-XXXX` 网络，让你选择另一个网络。

### 5. 摆放并设置计时器

将它 **USB 接口朝上** 立放，因为显示画面是按这个方向旋转的，然后接上 USB 充电器。它没有带电池的时钟：每次启动都会重新通过 Wi-Fi 获取时间。

在连接同一 Wi-Fi 的电脑或手机上打开 **http://minuteur.local/**。页面上的第一项设置是语言：选择 **中文** 并保存。这个页面还可以设置早安问候中的名字及问候时间、站立提醒的时间范围、番茄钟时长、颜色、数字时间或指针样式、白天和夜间亮度、声音和音量。支持六种语言：英语、法语、西班牙语、葡萄牙语、中文和日语。

开发板在网络上的名称随语言而变：英语、中文和日语为 `desktimer.local`，法语为 `minuteur.local`，西班牙语和葡萄牙语为 `temporizador.local`。切换为中文后，页面地址是 **http://desktimer.local/**。

第二天早上 9 点，计时器会问你今天在不在：它的一天就从这里开始。

### 6. 安装 Mac 应用（可选）

在存有你日历的那台 Mac 上编译应用：

```sh
./scripts/build-mac-app.sh          # build/desk_timer_mac/DeskTimer-1.0.dmg
```

如果没有 Apple Developer ID 证书，应用只为这台 Mac 签名，自己用已经足够。如果要分发给别人，请参阅 [`apps/desk_timer_mac/README.md`](apps/desk_timer_mac/README.md)。

1. 打开磁盘映像，把 **Desk Timer** 拖到“应用程序”文件夹并打开。菜单栏中会出现一个圆形图标；应用在程序坞中没有图标。
2. macOS 会请求访问你的日历，然后请求访问本地网络：两者都要允许。
3. 从图标菜单中打开 **设置…**。如果计时器在同一 Wi-Fi 中，就会出现在这里。点击它旁边的 **配对**。

   <img src="docs/desk_timer/zh/pair.png" width="200" align="right" alt="计时器上的配对界面">

4. Mac 和开发板各自显示一个 6 位数代码。如果两者一致，在开发板上点按 **配对**。Mac 会确认：“配对成功。你的会议现在会显示在计时器上。”
5. 仍在设置中，勾选要计入的日历（生日和节假日默认不勾选），并勾选 **登录时打开**。

之后图标菜单会显示“已于 … 同步”。应用跟随 Mac 的语言，范围限于计时器支持的六种语言。

## 更新

```sh
git pull
./scripts/bootstrap.sh               # 如果版本没有变化，不会重新安装任何东西
./scripts/flash-desk-timer.sh
./scripts/build-mac-app.sh           # 如果你使用 Mac 应用
```

刷写只会重写程序：Wi-Fi、设置和配对信息都保留在开发板上。应用方面，用新版本替换“应用程序”文件夹中的旧版本即可。请同时更新开发板和应用：应用比开发板旧（或反过来）仍然能用，但紧挨着的会议会被合并成一场。

## 故障排除

| 现象 | 处理方法 |
| --- | --- |
| 刷写时提示“Port ambigu ou absent”（没有端口或有多个端口） | 换一根线试试：很多线只能充电。如果连接了多块开发板，请指定端口：`./scripts/flash-desk-timer.sh /dev/cu.usbmodem…`。 |
| 列表中没有你的网络 | 开发板只能发现 2.4 GHz 网络。如果路由器的两个频段使用同一个名称，网络仍会显示出来。 |
| 开发板一直停在 **Mise à l'heure** / **正在校准时间** | 网络屏蔽了互联网时间服务（NTP）。换一个网络试试，例如手机热点。 |
| 时间差了一个或几个小时 | 时区设置有误：参见第 2 步，然后重新刷写。 |
| `desktimer.local` 打不开 | 检查开发板的语言，名称取决于语言。也可以直接打开开发板的 IP 地址，它会出现在路由器的设备列表中。 |
| 应用提示“此网络上没有计时器” | Mac 和开发板必须在同一 Wi-Fi 中；访客网络通常会隔离设备。另外请检查是否已在“系统设置 → 隐私与安全性 → 本地网络”中允许 Desk Timer。 |
| 应用提示“请重新配对计时器” | 开发板已忘记这台 Mac（其网页上的 **忘记这台 Mac** 按钮）。按第 6 步重新配对。 |
| 应用提示“计时器的时间与这台 Mac 不一致。” | 开发板的时区与 Mac 不同：参见第 2 步。 |
| 某场会议没有显示 | 检查应用中是否勾选了它所在的日历。全天事件、标记为 *空闲* 的事件、已拒绝的邀请以及 8 点至 20 点以外的内容都不计入。 |

## 安全

| 措施 | 效果 |
| --- | --- |
| 通过 X25519 密钥交换配对，6 位数代码在开发板上确认 | 没有任何密钥在网络上传输；网络上的人无法从中插手 |
| 密钥保存在 Mac 的钥匙串和开发板的存储中 | 每个计时器一把密钥，从不导出 |
| 更新使用 AES-256-GCM 加密和认证，并带时间戳 | 开发板会拒绝伪造、篡改或重放的更新 |
| 应用负责发送，开发板负责接收 | Mac 上没有任何程序监听网络 |
| 数据最少化 | 只有当天会议的开始和结束时间；不含标题、姓名或参与者 |
| macOS 沙盒、强化运行时、Developer ID 签名 | 应用只能读取日历和发起对外连接 |

只有让你处于“忙碌”状态的会议才计入：全天事件、标记为 *空闲* 的事件和已拒绝的邀请都不算。

已知限制：开发板的设置页面对同一 Wi-Fi 中的任何人开放，包括 **忘记这台 Mac** 按钮，而且传输时未加密。

## 按键

**Key1** 按键总是执行当前界面最直接的操作：

| 界面 | Key1 |
| --- | --- |
| 表盘 | 打开计时器选择界面 |
| 计时器选择 | 启动显示的计时器 |
| 正在运行的计时器 | 打开或关闭它的菜单（暂停、下一阶段、停止） |
| 早安问候 | 回答“在” |
| 我的一天 | 确认当天安排 |
| 计时器建议 | 启动它 |
| 站立提醒 | 标记为完成，计时进行中也可以 |
| 配对 | 确认配对 |
| 夜间休眠 | 唤醒表盘 |

Key2 没有使用：它连接的是电源管理，长按会关闭开发板。在表盘上，点按 **日出** 图标打开 *我的一天*，点按 **小计时器** 图标打开计时器选择界面。

## 开发者说明

各部分的技术文档均为法语。

### 仓库结构

| 文件夹 | 内容 |
| --- | --- |
| [`firmware/desk_timer/`](firmware/desk_timer/README.md) | Arduino-ESP32 和 LVGL 8 固件：显示、日程、计时器、网络、配对、翻译、字体 |
| [`apps/desk_timer_mac/`](apps/desk_timer_mac/README.md) | SwiftUI Mac 应用 |
| [`prototypes/desk_timer/`](prototypes/desk_timer/README.md) | 屏幕的 HTML 原型，用于设计界面 |
| `tools/` | 声音、字体、翻译检查、屏幕模拟器、README 插图 |
| `scripts/` | 工具安装、编译、刷写、截图、视频、Mac 应用 |
| `docs/desk_timer/` | 六种语言的截图和 README 插图 |

### 不用开发板进行开发

```sh
./scripts/simulate-desk-timer.sh                 # 典型的一天，每一步一张图
./scripts/desk-timer-screenshots.sh              # 生成 docs/ 中的截图和插图，六种语言
./scripts/desk-timer-video.sh                    # 英文演示视频，1920 × 1080
python3 tools/desk_timer_i18n.py                 # 未翻译的字符串
```

模拟器会为 Mac 编译固件的屏幕代码和 LVGL，使用相同的字体，并保存开发板将要显示的画面。

## 许可证

本仓库中的代码采用 [MIT](LICENSE) 许可证。其中包含少量采用各自许可证的组件（音频驱动、字体、LVGL 配置）：参见 [`THIRD_PARTY.md`](THIRD_PARTY.md) 和 [`LICENSES/`](LICENSES/) 文件夹。

// Traductions espagnol, portugais (Brésil), chinois (simplifié) et japonais.
//
// Chaque ligne part du texte anglais passé à L() dans ui.cpp, net.cpp et audio.cpp. Un texte
// absent de la table s'affiche en anglais : tools/desk_timer_i18n.py le signale, et c'est aussi lui
// qui tire de cette table les caractères chinois et japonais à mettre dans les polices de l'écran.
// Les espaces et la ponctuation en bord de fragment comptent : les phrases sont recollées autour
// d'une heure ou d'un nombre.
#include <string.h>

#include "config.h"

namespace dt {

namespace {

struct Row {
  const char *en, *es, *pt, *zh, *ja;
};

const Row kRows[] = {
    // --- Écran ---------------------------------------------------------------------------------
    {"Pomodoro", "Pomodoro", "Pomodoro", "番茄钟", "ポモドーロ"},
    {"Deep work", "Trabajo profundo", "Trabalho profundo", "深度工作", "ディープワーク"},
    {"One focus", "Un enfoque", "Um foco", "单次专注", "集中1回"},
    {"Sprint", "Sprint", "Sprint", "冲刺", "スプリント"},
    {"Focus", "Enfoque", "Foco", "专注", "集中"},
    {"Free", "Libre", "Livre", "自由", "フリー"},
    {"drag to set", "desliza para ajustar", "arraste para ajustar", "滑动调整", "なぞって調整"},
    {" min", " min", " min", " 分钟", "分"},
    {"Long break", "Descanso largo", "Pausa longa", "长休息", "長い休憩"},
    {"Meeting", "Reunión", "Reunião", "会议", "会議"},
    {"Break", "Descanso", "Pausa", "休息", "休憩"},
    {"until ", "hasta las ", "até ", "至 ", "終了 "},
    {"Stand", "De pie", "Em pé", "站立", "立ち作業"},
    {"Morning, ", "Hola, ", "Olá, ", "早上好，", "おはよう、"},
    {"Good morning", "Buenos días", "Bom dia", "早上好", "おはよう"},
    {"Are you in?", "¿Estás?", "Está aí?", "你在吗？", "いますか？"},
    {"Yes", "Sí", "Sim", "在", "はい"},
    {"Not today", "Hoy no", "Hoje não", "今天不在", "今日はお休み"},
    {"My day", "Mi día", "Meu dia", "我的一天", "今日の予定"},
    {"Tap a slot", "Toca una franja", "Toque num horário", "点按时段", "枠をタップ"},
    {"Stand ", "De pie ", "Em pé ", "站立 ", "立ち作業 "},
    {" and ", " y ", " e ", " 和 ", " と "},
    {"Let's go", "Vamos", "Vamos lá", "开始", "スタート"},
    {"Start", "Iniciar", "Iniciar", "开始", "開始"},
    {"Stand up?", "¿De pie?", "Em pé?", "站起来？", "立とう？"},
    {"paused", "en pausa", "pausado", "已暂停", "一時停止中"},
    {"Resume", "Reanudar", "Retomar", "继续", "再開"},
    {"Pause", "Pausar", "Pausar", "暂停", "一時停止"},
    {"Next phase", "Siguiente fase", "Próxima fase", "下一阶段", "次のフェーズ"},
    {"Stop", "Detener", "Parar", "停止", "停止"},
    {"Close", "Cerrar", "Fechar", "关闭", "閉じる"},
    // Appairage avec l'app Mac.
    {"Pair this Mac?", "¿Emparejar este Mac?", "Parear este Mac?", "配对这台 Mac？", "この Mac とペアリング？"},
    {"Same code on the Mac?", "¿El mismo código en el Mac?", "Mesmo código no Mac?", "Mac 上是同一个代码吗？", "Mac と同じコード？"},
    {"Pair", "Emparejar", "Parear", "配对", "ペアリング"},
    {"Cancel", "Cancelar", "Cancelar", "取消", "キャンセル"},
    // Proposition sur deux lignes : « Start a » puis le nom du minuteur suivi de « ? ».
    {"Start a", "¿Empezamos un", "Começar um", "来一个", "そろそろ"},
    {"?", "?", "?", "？", "？"},
    {"Pick another", "Elegir otro", "Escolher outro", "换一个", "ほかを選ぶ"},
    {"Later", "Más tarde", "Mais tarde", "稍后", "あとで"},
    {"Meeting over", "Reunión terminada", "Reunião encerrada", "会议结束", "会議終了"},
    {"Sequence done", "Secuencia completa", "Sequência concluída", "序列完成", "シーケンス完了"},
    // « 4 focus, 100 min of work »
    {" focus, ", " bloques, ", " focos, ", " 次专注，", "回集中、"},
    {" min of work", " min de trabajo", " min de trabalho", " 分钟工作", "分の作業"},
    {"Reminders off today", "Avisos desactivados hoy", "Lembretes desligados hoje", "今天不提醒", "今日は通知オフ"},
    {"Time to stand?", "¿Un rato de pie?", "Vamos ficar em pé?", "站起来吧？", "立ちましょう？"},
    {"Desk up before ", "Sube la mesa antes de ", "Suba a mesa até ", "升起桌面，最晚 ", "机を上げる目安 "},
    // « Focus running, 3:20 left »
    {" running, ", " en curso, quedan ", " em andamento, faltam ", "进行中，还剩 ", "：残り "},
    {" left", "", "", "", ""},
    {"Done", "Hecho", "Feito", "完成", "完了"},
    {"In 5 min", "En 5 min", "Em 5 min", "5 分钟后", "5分後"},
    {"Set up Wi-Fi", "Configura el Wi-Fi", "Configure o Wi-Fi", "设置 Wi-Fi", "Wi-Fi を設定"},
    {"On your phone, join", "En el teléfono, conéctate a", "No celular, conecte-se a", "用手机连接", "スマホで接続："},
    {"then pick your office network", "y elige la red de la oficina", "e escolha a rede do escritório", "然后选择办公室网络",
     "次にオフィスのネットワークを選択"},
    {"Connecting to Wi-Fi", "Conectando al Wi-Fi", "Conectando ao Wi-Fi", "正在连接 Wi-Fi", "Wi-Fi に接続中"},
    {"Setting the time", "Ajustando la hora", "Acertando a hora", "正在校准时间", "時刻を合わせています"},

    // --- Réseau : nom sur le réseau local et point d'accès Wi-Fi, en ASCII ------------------------
    {"desktimer", "temporizador", "temporizador", "desktimer", "desktimer"},
    {"DeskTimer-%04X", "Temporizador-%04X", "Temporizador-%04X", "DeskTimer-%04X", "DeskTimer-%04X"},

    // --- Page de réglages --------------------------------------------------------------------
    {"Desk timer", "Temporizador de escritorio", "Timer de mesa", "桌面计时器", "デスクタイマー"},
    {"Language", "Idioma", "Idioma", "语言", "言語"},
    {"Screen and page language", "Idioma de la pantalla y de esta página", "Idioma da tela e desta página",
     "屏幕和本页面的语言", "画面とこのページの言語"},
    {"Time zone", "Zona horaria", "Fuso horário", "时区", "タイムゾーン"},
    {"This browser is on ", "Este navegador usa la hora de ", "Este navegador está no horário de ", "此浏览器使用的时区：",
     "このブラウザのタイムゾーン："},
    {"Use this time zone", "Usar esta zona horaria", "Usar este fuso horário", "使用此时区", "このタイムゾーンを使う"},
    {"Morning", "Por la mañana", "De manhã", "早上", "朝"},
    {"Name shown", "Nombre mostrado", "Nome exibido", "显示的名字", "表示する名前"},
    {"Morning check-in", "Hora del saludo", "Hora do bom-dia", "早安问候时间", "朝のあいさつの時刻"},
    {"Standing up", "Ponerse de pie", "Ficar em pé", "站立", "立ち作業"},
    {"The reminder comes a few minutes before the hour or half hour, silently.",
     "El aviso llega unos minutos antes de la hora en punto o la media, sin sonido.",
     "O lembrete aparece alguns minutos antes da hora cheia ou da meia hora, sem som.",
     "提醒会在整点或半点前几分钟出现，没有声音。", "リマインダーは正時または30分の数分前に、音なしで表示されます。"},
    {"Morning, not before", "Mañana, no antes de", "Manhã, não antes de", "上午，不早于", "午前、この時刻以降"},
    {"Morning, at the latest", "Mañana, a más tardar", "Manhã, no máximo até", "上午，最晚", "午前、遅くとも"},
    {"Afternoon, not before", "Tarde, no antes de", "Tarde, não antes de", "下午，不早于", "午後、この時刻以降"},
    {"Afternoon, at the latest", "Tarde, a más tardar", "Tarde, no máximo até", "下午，最晚", "午後、遅くとも"},
    {"Minutes ahead", "Minutos de antelación", "Minutos de antecedência", "提前分钟数", "何分前に知らせるか"},
    {"Visual signal", "Señal visual", "Sinal visual", "视觉提示", "表示の合図"},
    {"Pulse", "Pulso", "Pulsação", "脉动", "パルス"},
    {"Blink", "Parpadeo", "Piscar", "闪烁", "点滅"},
    {"Comet", "Cometa", "Cometa", "彗星", "彗星"},
    {"Stop pulsing after (min)", "Detener el pulso tras (min)", "Parar de pulsar após (min)", "停止提示（分钟后）",
     "合図を止めるまで（分）"},
    {"Timers", "Temporizadores", "Timers", "计时器", "タイマー"},
    {"Offer a timer", "Proponer un temporizador", "Sugerir um timer", "建议计时器", "タイマーを提案"},
    {"On the hour", "A la hora en punto", "Na hora cheia", "整点", "正時"},
    {"Hour and half hour", "En punto y a la media", "Hora cheia e meia hora", "整点和半点", "正時と30分"},
    {"Never", "Nunca", "Nunca", "从不", "しない"},
    {"Timer offered", "Temporizador propuesto", "Timer sugerido", "建议的计时器", "提案するタイマー"},
    {"Start a pomodoro on focus slots", "Pomodoro automático al empezar una franja de enfoque",
     "Pomodoro automático no início de um horário de foco", "专注时段开始时自动启动番茄钟",
     "集中枠の開始時にポモドーロを自動で開始"},
    {"Yellow timer when a meeting starts", "Temporizador amarillo al empezar una reunión",
     "Timer amarelo no início de uma reunião", "会议开始时显示黄色计时器", "会議の開始時に黄色のタイマー"},
    {"Pomodoro: focus (min)", "Pomodoro: enfoque (min)", "Pomodoro: foco (min)", "番茄钟：专注（分钟）",
     "ポモドーロ：集中（分）"},
    {"Pomodoro: break (min)", "Pomodoro: descanso (min)", "Pomodoro: pausa (min)", "番茄钟：休息（分钟）",
     "ポモドーロ：休憩（分）"},
    {"Pomodoro: focus count", "Pomodoro: número de bloques", "Pomodoro: número de focos", "番茄钟：专注次数",
     "ポモドーロ：集中の回数"},
    {"Pomodoro: final long break (min)", "Pomodoro: descanso largo final (min)", "Pomodoro: pausa longa final (min)",
     "番茄钟：最后的长休息（分钟）", "ポモドーロ：最後の長い休憩（分）"},
    {"Screen", "Pantalla", "Tela", "屏幕", "画面"},
    {"Time", "Hora", "Hora", "时间", "時刻"},
    {"Digital", "En cifras", "Em números", "数字", "デジタル"},
    {"Baton hand", "Aguja de bastón", "Ponteiro bastão", "棒形指针", "バトン針"},
    {"Thin hand", "Aguja fina", "Ponteiro fino", "细指针", "細い針"},
    {"Dauphine hand", "Aguja dauphine", "Ponteiro dauphine", "Dauphine 指针", "ドフィーヌ針"},
    {"Counterweight hand", "Aguja con contrapeso", "Ponteiro com contrapeso", "带配重的指针", "カウンターウェイト付き針"},
    {"Dot", "Punto", "Ponto", "圆点", "ドット"},
    {"Beam", "Haz", "Feixe", "光束", "ビーム"},
    {"Focus colour", "Color del enfoque", "Cor do foco", "专注颜色", "集中の色"},
    {"Break colour", "Color de los descansos", "Cor das pausas", "休息颜色", "休憩の色"},
    {"Day brightness", "Brillo de día", "Brilho de dia", "白天亮度", "日中の明るさ"},
    {"Night brightness", "Brillo de noche", "Brilho à noite", "夜间亮度", "夜間の明るさ"},
    {"Night from", "Noche desde", "Noite a partir de", "夜间开始", "夜間の開始"},
    {"Night until", "Noche hasta", "Noite até", "夜间结束", "夜間の終了"},
    {"Sounds", "Sonidos", "Sons", "声音", "サウンド"},
    {"Timer start", "Inicio", "Início", "开始计时", "開始時"},
    {"End of focus", "Fin de un enfoque", "Fim de um foco", "专注结束", "集中の終了"},
    {"End of break", "Fin de un descanso", "Fim de uma pausa", "休息结束", "休憩の終了"},
    {"End of sequence", "Fin de la secuencia", "Fim da sequência", "序列结束", "シーケンスの終了"},
    {"End of meeting", "Fin de una reunión", "Fim de uma reunião", "会议结束", "会議の終了"},
    {"Volume", "Volumen", "Volume", "音量", "音量"},
    {"Calendar", "Calendario", "Agenda", "日历", "カレンダー"},
    {"Paired Mac: ", "Mac emparejado: ", "Mac pareado: ", "已配对的 Mac：", "ペアリング済みの Mac："},
    {"Forget this Mac", "Olvidar este Mac", "Esquecer este Mac", "忘记这台 Mac", "この Mac を解除"},
    {"No Mac paired. Open the Desk Timer app on your Mac to pair it.",
     "Ningún Mac emparejado. Abre la app Desk Timer en tu Mac para emparejarlo.",
     "Nenhum Mac pareado. Abra o app Desk Timer no Mac para parear.",
     "尚未配对 Mac。请在 Mac 上打开 Desk Timer 应用进行配对。",
     "ペアリングされた Mac はありません。Mac で Desk Timer アプリを開いてペアリングしてください。"},
    {"Save", "Guardar", "Salvar", "保存", "保存"},
    {"Play a sound:", "Escuchar un sonido:", "Ouvir um som:", "试听声音：", "サウンドを再生："},

    // --- Noms des sons (tools/desk_timer_chimes.py) --------------------------------------------
    {"Dawn", "Alba", "Alvorada", "黎明", "夜明け"},
    {"Chimes", "Carillón", "Carrilhão", "钟声", "チャイム"},
    {"Kalimba", "Kalimba", "Kalimba", "卡林巴", "カリンバ"},
    {"Droplet", "Gota", "Gota", "水滴", "しずく"},
    {"Arpeggio", "Arpegio", "Arpejo", "琶音", "アルペジオ"},
    {"Vibraphone", "Vibráfono", "Vibrafone", "颤音琴", "ビブラフォン"},
};

}  // namespace

const char *translate(const char *en) {
  for (const Row &r : kRows) {
    if (strcmp(r.en, en) != 0) continue;
    switch (cfg.lang) {
      case Lang::Es: return r.es;
      case Lang::Pt: return r.pt;
      case Lang::Zh: return r.zh;
      case Lang::Ja: return r.ja;
      default: return en;
    }
  }
  return en;
}

}  // namespace dt

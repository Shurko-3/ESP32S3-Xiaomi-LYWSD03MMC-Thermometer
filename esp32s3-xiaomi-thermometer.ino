/*
  ============================================================================
  Термометр Xiaomi LYWSD03MMC на ESP32-S3 + дисплей ST7789 240x320 (SPI)
  Xiaomi LYWSD03MMC BLE thermometer on ESP32-S3 + ST7789 240x320 SPI display
  ============================================================================

  При включении 2 с показывается заставка: "Xiaomi" и "LYWSD03MMC"
  крупными чёрными буквами на белом фоне.
  On boot a 2-second splash shows "Xiaomi" and "LYWSD03MMC" in large
  black letters on a white background.

  [RU] Что делает программа
  -------------------------
  * При SAVE_SENSOR = 1 подключается к датчику, сохранённому в NVS (Preferences).
    При SAVE_SENSOR = 0 MAC не сохраняется, каждый запуск начинается с поиска.
  * Если датчик не сохранён, 30 секунд ищет BLE-устройства и выводит найденные
    градусники: имя слева, MAC-адрес справа, с гарантированным зазором между ними.
    В список попадают только устройства с точным именем "LYWSD03MMC" (до 12 штук).
    Проверено с заводской прошивкой Xiaomi: BLE-пакет из 5 байт — температура
    (2 байта со знаком), влажность (1 байт), напряжение батареи (2 байта, мВ).
    Датчик может работать параллельно с родным шлюзом Xiaomi.
    После поиска список ждёт выбора ещё 30 с; в верхней строке справа видна подсказка
    `autoconnect` с обратным отсчётом. Без короткого нажатия или удержания подключается
    первый в списке, и при SAVE_SENSOR = 1 его MAC сохраняется. Короткое нажатие или
    удержание в списке отменяет автоподключение; дабл клик только меняет тему и его не
    отменяет. Если список пуст, поиск повторяется. После ручного перезапуска поиска
    с главного экрана автоподключение взводится снова.
  * Кнопка BOOT (GPIO0, активна LOW):
      - короткое нажатие (<700 мс): в списке — выбрать следующий датчик;
                                    на экране температуры — обновить данные вне очереди,
                                    если обновление уже не идёт;
      - нажатие 700..1500 мс игнорируется;
      - удержание (>1500 мс): в списке — подключиться к выбранному датчику и сохранить
                               его MAC, если память включена; пустой список запускает поиск
                               заново, но автоподключение отменяется.
                               Вне списка — забыть сохранённый датчик (если память включена)
                               и начать поиск заново;
      - дабл клик: в любом режиме только переключает тему. Короткое действие выполняется
                   через 300 мс, чтобы отличить его от дабл клика.
  * До первого пакета BLE температура показывается как `--.-`, влажность как `--`.
    Подключение асинхронное, поэтому экран не зависает и не показывает "Connecting...".
  * Обновление по таймеру: ESP32 подключается к датчику каждые UPDATE_INTERVAL_MIN минут
    (1–30, по умолчанию 2), получает свежий пакет и отключается, чтобы датчик меньше
    расходовал батарею. Попытка ждёт пакет не дольше 30 с после подписки. Если пакета
    нет, спустя 5 с попытка повторяется. Показания остаются на экране, а значок
    Bluetooth показывает состояние:
      - основной цвет — идёт обновление (подключение или ожидание пакета);
      - серый — данные актуальны, соединения сейчас нет;
      - мигает — последнее обновление не удалось; показания при этом серые.
    Данные считаются актуальными UPDATE_INTERVAL_MIN + 60 с после последнего пакета;
    позже показания приглушаются.
  * Новый поиск — долгим нажатием в любой момент: на главном экране, во время
    подключения или в ожидании данных. После него автоподключение взводится снова.
  * Главный экран: крупная температура сегментными цифрами, смайлик комфорта,
    влажность и %. Смайлик весёлый при 19..27 °C и влажности 20..85%, иначе нейтральный;
    при устаревших данных выражение сохраняется, но цвет приглушается. Десятые получаются
    усечением сотых, как на родном экране; в Serial видно точное значение.
    Инверсия цветов не сохраняется — после перезагрузки снова белая тема.
  * Источник заряда батареи выбирается в USER SETTINGS: из BLE-пакета датчика
    (байты 3-4 — напряжение, шкала CR2032 2500..3000 мВ -> 0..100%), с ADC-пина
    ESP32 с делителем 2:1 или скрыта. Буфер кадра — 8-битный спрайт с палитрой
    (76,8 КБ вместо 153,6 КБ); PSRAM не требуется. Новый BLE-пакет выводится в Serial
    не чаще раза в 3 с, а нажатия кнопок — отдельными сообщениями.

  [EN] What it does
  -----------------
  * With SAVE_SENSOR = 1 it connects to the last sensor saved in NVS (Preferences).
    With SAVE_SENSOR = 0 no MAC is stored and every boot starts with a scan.
  * If no sensor is saved, it scans BLE for 30 seconds and shows the found
    thermometers: name on the left, MAC address on the right, with a guaranteed
    gap between them. Only devices with the exact advertised name "LYWSD03MMC"
    are listed (up to 12). Tested with the stock Xiaomi firmware: the 5-byte BLE packet is
    temperature (signed 2 bytes), humidity (1 byte) and battery voltage (2 bytes, mV).
    The sensor can also keep working with the native Xiaomi gateway at the same time. After the scan the list waits another 30 seconds for
    a choice; the top line shows `autoconnect` with a countdown on the right.
    Without a short press or hold, the first device is connected, and with SAVE_SENSOR = 1
    its MAC is saved. A short press or hold in the list cancels auto-connect; a double
    click only toggles the theme and does not cancel it. An empty list restarts scanning.
    A manual rescan started from the main screen arms auto-connect again.
  * BOOT button (GPIO0, active LOW):
      - short press (<700 ms): in the list, select the next sensor; on the temperature
                               screen, trigger an immediate update unless one is running;
      - a 700..1500 ms press is ignored;
      - long hold (>1500 ms): in the list, connect to the selected sensor and save
                              its MAC if memory is enabled; an empty list restarts
                              scanning, but auto-connect is still cancelled.
                              Outside the list, forget the saved sensor (if memory is
                              enabled) and start scanning again;
      - double click: toggles the theme in any mode. A short action is delayed by 300 ms
                      so it can be told apart from a double click.
  * Until the first BLE packet the temperature reads `--.-` and humidity reads `--`.
    The BLE connection is asynchronous, so the UI keeps refreshing and never shows
    a "Connecting..." screen.
  * Periodic update: the ESP32 connects to the sensor every UPDATE_INTERVAL_MIN minutes
    (1-30, default 2), takes one fresh packet and disconnects, so the sensor's
    battery lasts longer. An attempt waits at most 30 s for a packet after subscribing.
    If no packet arrives, it retries after 5 s. Readings stay on screen and the
    Bluetooth icon shows the state:
      - main color: an update is running (connecting or waiting for a packet);
      - grey: data is current, no link right now;
      - blinking: the last update failed; the readings turn grey.
    Data counts as current for UPDATE_INTERVAL_MIN + 60 s after the last packet;
    after that the readings are dimmed.
  * A long hold starts a new scan at any time: on the main screen, while connecting
    or while waiting for data. Auto-connect is armed again after that rescan.
  * Main screen: large 7-segment temperature, comfort smiley, humidity and %.
    The smiley is happy at 19..27 °C and 20..85% humidity, neutral otherwise;
    when data is stale the expression stays but the color is dimmed. Tenths are truncated
    from hundredths, like on the stock display; Serial shows the exact value.
    The color inversion is not stored in NVS (white theme on every reboot).
  * Battery icon source is selectable in USER SETTINGS: from the sensor BLE
    packet (voltage bytes 3-4, CR2032 scale 2500..3000 mV -> 0..100%), from an
    ESP32 ADC pin with a 2:1 divider, or hidden. The frame buffer is an 8-bit
    palette sprite (76.8 KB instead of 153.6 KB); PSRAM is optional. A new BLE packet
    is printed to Serial at most once every 3 s; button events are separate messages.

  [RU] Необходимые библиотеки (Arduino IDE -> Инструменты -> Менеджер библиотек)
  -----------------------------------------------------------------------------
  * LovyanGFX от lovyan03 .......................... 1.2+ (проверено 1.3.1)
  * NimBLE-Arduino от h2zero ....................... 2.x (проверено 2.6.0, важна 2.x)
  Arduino.h и Preferences.h входят в ядро ESP32 для Arduino.

  [EN] Required libraries (Arduino IDE -> Tools -> Manage Libraries)
  ------------------------------------------------------------------
  * LovyanGFX by lovyan03 .......................... 1.2+ (tested with 1.3.1)
  * NimBLE-Arduino by h2zero ....................... 2.x (tested with 2.6.0, IMPORTANT: 2.x)
  Arduino.h and Preferences.h are part of the ESP32 Arduino core.

  [RU] Настройки платы в Arduino IDE (Инструменты)
  ------------------------------------------------
  Плата: "ESP32S3 Dev Module"; USB CDC On Boot: Disabled;
  Частота CPU: 240 МГц; режим Flash: QIO; размер Flash: 4 МБ или больше;
  Разметка: любая подходящая (например, Default для 4 МБ);
  PSRAM: OPI PSRAM (или Disabled, если её нет);
  скорость загрузки: 115200.

  [EN] Arduino IDE board settings (Tools)
  ---------------------------------------
  Board: "ESP32S3 Dev Module"; USB CDC On Boot: Disabled;
  CPU Frequency: 240 MHz; Flash Mode: QIO; Flash Size: 4 MB or more;
  Partition Scheme: any suitable (e.g. Default for 4 MB);
  PSRAM: OPI PSRAM (or Disabled if your chip has no PSRAM); Upload Speed: 115200.
  ============================================================================
*/

#include <Arduino.h>
#include <Preferences.h>
#include <NimBLEDevice.h>

// ===========================================================================
// НАСТРОЙКИ -- укажи свои пины и параметры / USER SETTINGS -- change these to match your wiring and board
// ===========================================================================

// --- Пины SPI дисплея ST7789 --- / --- ST7789 SPI pins ---
// Для неподключённого сигнала ставь -1 (например, нет RST или подсветки). / Use -1 for a signal you do not connect (for example no RST or no backlight).
#define TFT_SCK        17    // тактовая частота SPI / CLK / SCK (RG_GPIO_LCD_CLK)
#define TFT_MOSI       16    // линия данных / MOSI / SDA (RG_GPIO_LCD_MOSI)
#define TFT_CS         42    // выбор кристалла / CS (RG_GPIO_LCD_CS)
#define TFT_DC         15    // данные-команда / DC / A0 (RG_GPIO_LCD_DC)
#define TFT_RST        41    // сброс, -1 = не подключён / RESET (RG_GPIO_LCD_RST)
#define TFT_BL         18    // подсветка, -1 = не подключена / Backlight (RG_GPIO_LCD_BCKL)

// --- Параметры дисплея --- / --- Display options ---
#define TFT_ROTATION   1     // 0..3 (1 = альбомная 320x240) / 0..3 (1 = 320x240 landscape)
#define TFT_BRIGHTNESS 255   // яркость подсветки, 0..255 / backlight brightness, 0..255
#define TFT_INVERT     false // true, если цвета инвертированы / true if the colors look inverted
#define TFT_RGB_ORDER  false // true, если красный и синий поменялись местами / true if red and blue are swapped
#define TFT_BL_INVERTED false // true: LOW = ВКЛ, false: HIGH = ВКЛ / true: backlight LOW = ON, false: HIGH = ON

// --- Иконка батареи справа сверху --- / --- Battery icon (top right) ---
// 0 = скрыта
// 1 = встроенная батарея платы через ADC ESP32 (настройки BATT_ADC_*)
// 2 = заряд из BLE-пакета градусника (рекомендуется, настройки BATT_SENSOR_*)
// 0 = hidden
// 1 = ESP32 ADC on BATT_PIN, linear scale set by BATT_ADC_*
// 2 = battery level from the LYWSD03MMC BLE packet, linear scale set by BATT_SENSOR_* (recommended)
#define BATT_SOURCE    2

// Шкала CR2032 для BATT_SOURCE == 2 / CR2032 scale for BATT_SOURCE == 2: mV -> percent
// линейно между ними / linear between them (3000 mV = 100%, 2500 mV = 0%)
#define BATT_SENSOR_MAX_MV 3000
#define BATT_SENSOR_MIN_MV 2500

// Пин ADC, только при BATT_SOURCE == 1 / ADC pin, used only when BATT_SOURCE == 1
#define BATT_PIN       -1

// Шкала встроенной батареи для BATT_SOURCE == 1 / Battery scale for BATT_SOURCE == 1
// линейно между ними: мВ батареи -> проценты / linear: battery mV -> percent
#define BATT_ADC_MAX_MV 4050
#define BATT_ADC_MIN_MV 3250

// Делитель напряжения и опорное напряжение АЦП / Voltage divider and ADC reference voltage
// 2.0 = делитель 2:1 / 2.0 = 2:1 divider; vbat_mV = raw * BATT_ADC_VREF * BATT_ADC_DIVIDER * 1000 / 4095
#define BATT_ADC_DIVIDER 2.0f
#define BATT_ADC_VREF    3.3f

// --- Память выбранного градусника --- / --- Remember the selected sensor ---
// 1 = сохранять MAC во Flash (NVS); при включении подключаемся к последнему датчику
// 0 = не сохранять; при каждом включении сканируем и подключаемся к первому в списке
// 1 = save the MAC in flash (NVS); on boot connect to the last sensor
// 0 = do not save; every boot scans and connects to the first one in the list
#define SAVE_SENSOR    1

// --- Интервал обновления данных --- / --- Data update interval ---
// Как часто ESP32 подключается к датчику за свежими данными: 1..30 минут (вне диапазона обрезается)
// How often the ESP32 connects to the sensor for fresh data: 1..30 minutes (clamped outside this range)
#define UPDATE_INTERVAL_MIN 2

// --- Кнопка --- / --- Button ---
#define BTN_PIN        0     // встроенная кнопка BOOT, активна LOW / onboard BOOT button, active LOW

#include "lgfx_config.h"

// ===========================================================================
// Константы датчика и таймингов / Sensor and timing constants
// ===========================================================================
static const char *SENSOR_NAME = "LYWSD03MMC";
static const char *DATA_CHAR   = "ebe0ccc1-7a0a-4b0c-8a1a-6ff2997da3a6";

static const uint32_t SCAN_MS  = 30000; // время сканирования / scan duration
static const uint32_t SELECT_MS = 30000; // время ожидания выбора / idle time in the list before auto-connect
static const uint32_t UPDATE_MS = (UPDATE_INTERVAL_MIN < 1 ? 1 : (UPDATE_INTERVAL_MIN > 30 ? 30 : UPDATE_INTERVAL_MIN)) * 60000UL; // период обновления / update period
static const uint32_t ATTEMPT_MS = 30000;   // лимит ожидания пакета после подписки / time limit for the packet after subscribing
static const uint32_t RECONNECT_MS = 5000;  // повтор после неудачной попытки / retry after a failed attempt
static const uint32_t FRESH_MS = UPDATE_MS + 60000; // данные старше этого времени устаревшие / data older than this is "stale"
static const uint32_t SHORT_MS  = 700;   // короткое нажатие / short button press
static const uint32_t LONG_MS   = 1500;  // долгое нажатие / long button press
static const uint32_t DOUBLE_MS = 300;   // окно дабл клика / double-click window

static const int MAX_DEVICES = 12;

// ===========================================================================
// Состояние / State
// ===========================================================================
enum AppState { ST_SCANNING, ST_SELECT, ST_WAITING, ST_MAIN };

static LGFX lcd;
static lgfx::LGFX_Sprite canvas(&lcd);

static Preferences gPrefs;
static NimBLEClient *gClient = nullptr;
static NimBLEScan *gScan = nullptr;

static volatile bool gHaveData = false;
static volatile float gTemp = 0.0f;
static volatile int16_t gRawTemp = 0;  // сотые градуса из BLE / raw hundredths from BLE
static volatile uint8_t gHum = 0;
static volatile uint32_t gLastRx = 0;
static volatile uint8_t gSensorBatt = 0;        // заряд из BLE-пакета / battery percent from BLE
static volatile bool gSensorBattValid = false;  // напряжение принято / battery mV received
static volatile bool gConnecting = false;      // асинхронное подключение / async connect in progress
static volatile bool gConnectPending = false;  // нужна подписка / linked, subscription needed
static volatile bool gSubscribed = false;      // подписка активна / notifications active
static volatile bool gDropLink = false;        // отбросить запоздалое соединение / drop a late link after a long hold

static AppState gState = ST_SCANNING;
static String gSavedMac;
static String gTargetMac;          // MAC текущего подключения / MAC of the current connection
static uint32_t gStateStart = 0;   // время начала сканирования/ожидания / scan/wait start time
static volatile bool gAttempting = false;     // идёт попытка обновления / update attempt in progress
static volatile uint32_t gAttemptStart = 0;   // начало попытки / attempt start time
static volatile uint32_t gNextTry = 0;        // когда начать следующую попытку / when the next attempt starts
static volatile bool gFailed = false;         // последняя попытка не удалась / last attempt failed
static bool gInverted = false;     // инверсия не сохраняется / inversion is not saved
static volatile bool gAutoConnect = false; // автоподключение при старте / auto-connect on boot when no MAC is saved

// цвета темы (дабл клик в любом режиме) / theme colors (toggled by a double click in any mode)
static uint16_t colBg  = TFT_WHITE;
static uint16_t colInk = TFT_BLACK;
static uint16_t colDim = 0x9CD3;   // «выцветший» серый ЖКИ (#9a9a9a) / faded LCD gray (#9a9a9a)

// найденные датчики (заполняются BLE-колбэком) / found sensors (filled by the BLE callback)
static portMUX_TYPE gDevMux = portMUX_INITIALIZER_UNLOCKED;
static char gDevName[MAX_DEVICES][20];
static char gDevMac[MAX_DEVICES][18];
static int  gDevCount = 0;
static int  gSelected = 0;

// ===========================================================================
// Колбэки сканирования BLE / BLE scan callbacks
// ===========================================================================
class ScanCallbacks : public NimBLEScanCallbacks {
  void onResult(const NimBLEAdvertisedDevice *dev) override {
    if (!dev || !dev->haveName()) return;
    if (dev->getName() != SENSOR_NAME) return;   // точное совпадение имени / exact name match
    String mac = dev->getAddress().toString().c_str();

    portENTER_CRITICAL(&gDevMux);
    bool known = false;
    for (int i = 0; i < gDevCount; i++) {
      if (strcmp(gDevMac[i], mac.c_str()) == 0) { known = true; break; }
    }
    if (!known && gDevCount < MAX_DEVICES) {
      strncpy(gDevName[gDevCount], dev->getName().c_str(), sizeof(gDevName[0]) - 1);
      strncpy(gDevMac[gDevCount], mac.c_str(), sizeof(gDevMac[0]) - 1);
      gDevName[gDevCount][sizeof(gDevName[0]) - 1] = 0;
      gDevMac[gDevCount][sizeof(gDevMac[0]) - 1] = 0;
      gDevCount++;
    }
    portEXIT_CRITICAL(&gDevMux);
  }
};
static ScanCallbacks gScanCallbacks;

// ===========================================================================
// Вспомогательные функции / Utilities
// ===========================================================================
// Линейно от minMv (0%) до maxMv (100%) / linear from minMv (0%) to maxMv (100%)
static int battPercent(uint16_t mv, uint16_t minMv, uint16_t maxMv) {
  if (maxMv <= minMv) return 0;   // защита от деления на ноль / avoid division by zero
  if (mv >= maxMv) return 100;
  if (mv <= minMv) return 0;
  return (mv - minMv) * 100 / (maxMv - minMv);
}

static void setTheme(bool inverted) {
  gInverted = inverted;
  if (inverted) {
    colBg = TFT_BLACK; colInk = TFT_WHITE; colDim = 0x8410;
  } else {
    colBg = TFT_WHITE; colInk = TFT_BLACK; colDim = 0x9CD3;
  }
}

static int findSavedInList() {
  int result = -1;
  portENTER_CRITICAL(&gDevMux);
  for (int i = 0; i < gDevCount; i++) {
    if (gSavedMac.length() && strcmp(gDevMac[i], gSavedMac.c_str()) == 0) {
      result = i; break;
    }
  }
  portEXIT_CRITICAL(&gDevMux);
  return result;
}

static String selectedMac() {
  String result;
  portENTER_CRITICAL(&gDevMux);
  if (gDevCount > 0) {
    if (gSelected >= gDevCount) gSelected = 0;
    result = gDevMac[gSelected];
  }
  portEXIT_CRITICAL(&gDevMux);
  return result;
}

static void saveMac(const String &mac) {
#if SAVE_SENSOR
  gSavedMac = mac;
  gPrefs.putString("mac", gSavedMac);
#else
  (void)mac;   // память отключена: датчик выбирается заново при каждом старте / memory disabled: reselect on every boot
#endif
}

static void clearMac() {
#if SAVE_SENSOR
  gSavedMac = "";
  gPrefs.remove("mac");
#endif
}

// ===========================================================================
// Отрисовка / Rendering
// ===========================================================================
static const uint8_t SEG_MAP[12][7] = {
  {1,1,1,1,1,1,0}, // 0
  {0,1,1,0,0,0,0}, // 1
  {1,1,0,1,1,0,1}, // 2
  {1,1,1,1,0,0,1}, // 3
  {0,1,1,0,0,1,1}, // 4 (f,g,b,c — without the lower-left segment)
  {1,0,1,1,0,1,1}, // 5
  {1,0,1,1,1,1,1}, // 6
  {1,1,1,0,0,0,0}, // 7
  {1,1,1,1,1,1,1}, // 8
  {1,1,1,1,0,1,1}, // 9
  {0,0,0,0,0,0,1}, // -
  {0,0,0,0,0,0,0}  // ' '
};

static void thickLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                      int16_t r, uint16_t color) {
  int16_t dx = x1 - x0, dy = y1 - y0;
  int16_t adx = dx < 0 ? -dx : dx;
  int16_t ady = dy < 0 ? -dy : dy;
  int16_t steps = adx > ady ? adx : ady;
  if (steps < 1) steps = 1;
  for (int16_t i = 0; i <= steps; i++) {
    canvas.fillCircle(x0 + (int32_t)dx * i / steps,
                      y0 + (int32_t)dy * i / steps, r, color);
  }
}

// Кольцо: сплошная окружность толщиной lw по радиусу r.
// Рисуем двумя заливками, а не набором концентрических контуров: соседние
// drawCircle оставляют на диагоналях микро-зазоры, и в кольце проступают
// белые точки. Внутренний круг заливаем цветом фона.
// Ring of thickness lw centered on radius r: drawn with two filled disks.
// Concentric drawCircle outlines leave 1-pixel diagonal gaps, so background
// speckles show through the stroke; the inner disk restores the background.
static void ring(int16_t cx, int16_t cy, int16_t r, int16_t lw, uint16_t color) {
  int16_t rOut = r + lw / 2;
  int16_t rIn = r - (lw + 1) / 2;
  if (rOut < 1) return;
  canvas.fillCircle(cx, cy, rOut, color);
  if (rIn > 0) canvas.fillCircle(cx, cy, rIn, colBg);
}

// Безье для скобок смайлика: округление + 16 отрезков / Quadratic Bezier for the smile brackets: rounding + 16 segments
// чтобы скобки были зеркально симметричными. / make the brackets mirror-symmetric.
static void quadCurve(int16_t ax, int16_t ay, int16_t bx, int16_t by,
                      int16_t cx, int16_t cy, int16_t r, uint16_t color) {
  const int32_t N = 16;
  const int32_t D = N * N;
  int32_t px = ax, py = ay;
  for (int32_t i = 1; i <= N; i++) {
    int32_t t = i, nt = N - i;
    int32_t nx = (nt * nt * ax + 2 * nt * t * bx + t * t * cx + D / 2) / D;
    int32_t ny = (nt * nt * ay + 2 * nt * t * by + t * t * cy + D / 2) / D;
    thickLine((int16_t)px, (int16_t)py, (int16_t)nx, (int16_t)ny, r, color);
    px = nx; py = ny;
  }
}

static void segH(int16_t x0, int16_t x1, int16_t yc, int16_t t, uint16_t color) {
  int16_t y0 = yc - t / 2;
  int16_t xs = x0 + t / 2, xe = x1 - t / 2;
  if (xe > xs) canvas.fillRect(xs, y0, xe - xs, t, color);
  canvas.fillTriangle(x0, yc, xs, y0, xs, y0 + t - 1, color);
  canvas.fillTriangle(x1, yc, xe, y0, xe, y0 + t - 1, color);
}

static void segV(int16_t xc, int16_t y0, int16_t y1, int16_t t, uint16_t color) {
  int16_t xl = xc - t / 2, xr = xl + t - 1;
  int16_t ys = y0 + t / 2, ye = y1 - t / 2;
  if (ye > ys) canvas.fillRect(xl, ys, t, ye - ys, color);
  canvas.fillTriangle(xc, y0, xl, ys, xr, ys, color);
  canvas.fillTriangle(xc, y1, xl, ye, xr, ye, color);
}

static void drawDigit7(int16_t x, int16_t y, int16_t w, int16_t h, int16_t t,
                       const uint8_t *seg, uint16_t color) {
  int16_t g = (t * 30 + 50) / 100;
  if (g < 1) g = 1;
  int16_t xL = x + t / 2, xR = x + w - t / 2;
  int16_t yT = y + t / 2, yM = y + h / 2, yB = y + h - t / 2;
  if (seg[0]) segH(xL + g, xR - g, yT, t, color);
  if (seg[6]) segH(xL + g, xR - g, yM, t, color);
  if (seg[3]) segH(xL + g, xR - g, yB, t, color);
  if (seg[5]) segV(xL, yT + g, yM - g, t, color);
  if (seg[1]) segV(xR, yT + g, yM - g, t, color);
  if (seg[4]) segV(xL, yM + g, yB - g, t, color);
  if (seg[2]) segV(xR, yM + g, yB - g, t, color);
}

static int16_t fitSegW(const char *str, int16_t maxW, int16_t gap) {
  int units20 = 0, n = 0;
  for (const char *p = str; *p; p++, n++) units20 += (*p == '.') ? 7 : 20;
  int16_t gaps = (n > 0 ? n - 1 : 0) * gap;
  int16_t avail = maxW - gaps;
  if (units20 <= 0 || avail <= 0) return 8;
  int16_t w = (int16_t)((int32_t)avail * 20 / units20);
  return w < 8 ? 8 : w;
}

static int16_t segTextW(const char *str, int16_t w, int16_t gap) {
  int16_t total = 0, n = 0;
  for (const char *p = str; *p; p++, n++) {
    total += (*p == '.') ? (int16_t)(w * 35 / 100) : w;
    if (n) total += gap;
  }
  return total;
}

static void drawSegText(const char *str, int16_t x, int16_t y,
                        int16_t w, int16_t h, int16_t t, int16_t gap, uint16_t color) {
  for (const char *p = str; *p; p++) {
    char ch = *p;
    if (ch == '.') {
      int16_t ds = (t * 115 + 50) / 100;
      // Форма точки: /2 — круг, /3 и /4 — мягче углы. / Dot shape: /2 = circle, /3 and /4 = softer corners.
      canvas.fillRoundRect(x, y + h - ds, ds, ds, ds / 3, color);
      x += w * 35 / 100 + gap;
    } else if (ch == ' ') {
      x += w + gap;
    } else if (ch >= '0' && ch <= '9') {
      drawDigit7(x, y, w, h, t, SEG_MAP[ch - '0'], color);
      x += w + gap;
    } else if (ch == '-') {
      drawDigit7(x, y, w, h, t, SEG_MAP[10], color);
      x += w + gap;
    }
  }
}

static void drawBluetooth(int16_t x, int16_t y, int16_t h, uint16_t color) {
  int16_t r = h * 13 / 200;
  if (r < 1) r = 1;
  int16_t w = h * 58 / 100;
  int16_t mx = x + w * 42 / 100;
  thickLine(mx, y, mx, y + h, r, color);
  thickLine(mx, y, x + w, y + h * 30 / 100, r, color);
  thickLine(x + w, y + h * 30 / 100, mx, y + h / 2, r, color);
  thickLine(mx, y + h / 2, x + w, y + h * 70 / 100, r, color);
  thickLine(x + w, y + h * 70 / 100, mx, y + h, r, color);
}

static void drawBattery(int16_t x, int16_t y, int16_t w, int16_t h,
                        int16_t level, uint16_t color) {
  canvas.drawRect(x, y, w, h, color);
  canvas.drawRect(x + 1, y + 1, w - 2, h - 2, color);
  canvas.fillRect(x + w, y + h * 28 / 100, 3, h * 44 / 100, color);
  int16_t fw = (w - 6) * level / 100;
  if (fw > 0) canvas.fillRect(x + 3, y + 3, fw, h - 6, color);
}

static int16_t drawSmiley(int16_t x, int16_t y, int16_t h, bool happy, uint16_t color) {
  int16_t w = h * 18 / 10;
  int16_t r = h * 10 / 200;
  if (r < 1) r = 1;
  int16_t p1x = x + h * 40 / 100;
  int16_t p2x = x + w - h * 40 / 100;
  int16_t midY = y + h / 2;
  quadCurve(p1x, y, x - h * 5 / 100, midY, p1x, y + h, r, color);
  quadCurve(p2x, y, x + w + h * 5 / 100, midY, p2x, y + h, r, color);

  int16_t es = h * 30 / 100;
  int16_t ex1 = x + h * 45 / 100;
  int16_t ex2 = x + w - h * 45 / 100 - es;
  int16_t ey = y + h * 24 / 100;
  if (happy) {
    thickLine(ex1, ey + es, ex1 + es / 2, ey, r, color);
    thickLine(ex1 + es / 2, ey, ex1 + es, ey + es, r, color);
    thickLine(ex2, ey + es, ex2 + es / 2, ey, r, color);
    thickLine(ex2 + es / 2, ey, ex2 + es, ey + es, r, color);
  } else {
    int16_t eyy = ey + es * 55 / 100;
    thickLine(ex1, eyy, ex1 + es, eyy, r, color);
    thickLine(ex2, eyy, ex2 + es, eyy, r, color);
  }

  int16_t mcx = x + w / 2;
  int16_t mh = h * 30 / 100;
  int16_t mouthY = y + h * 72 / 100;
  if (happy) {
    thickLine(mcx - mh, mouthY, mcx + mh, mouthY, r, color);
  } else {
    int16_t ch = es / 2;
    thickLine(mcx - mh, mouthY + ch / 2, mcx, mouthY - ch / 2, r, color);
    thickLine(mcx, mouthY - ch / 2, mcx + mh, mouthY + ch / 2, r, color);
  }
  return w;
}

// Цвет значка Bluetooth / Bluetooth icon color:
// основной цвет текста — идёт попытка обновления; серый — данные актуальны, соединения нет;
// мигание — последнее обновление не удалось (градусника нет рядом).
// ink = text color: update attempt running; grey = data current, no link;
// blinking = last update failed (sensor not reachable).
static uint16_t btColor() {
  if (gAttempting) return colInk;
  if (gFailed) return ((millis() / 500) & 1) ? colInk : colDim;
  return colDim;
}

// ---------- экраны ---------- / ---------- screens ----------
static void drawMainScreen() {
  bool fresh = gHaveData && !gFailed && (millis() - gLastRx < FRESH_MS);
  uint16_t ink = fresh ? colInk : colDim;
  canvas.fillScreen(colBg);

  // верхняя строка / top row
  drawBluetooth(14, 14, 16, btColor());
  canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);
  canvas.setTextSize(1);
  canvas.setTextDatum(textdatum_t::baseline_center);
  canvas.setTextColor(ink);
  canvas.drawString(SENSOR_NAME, 160, 27);

#if BATT_SOURCE == 1
  if (BATT_PIN >= 0) {
    int raw = analogRead(BATT_PIN);
    uint16_t vbatMv = (uint16_t)(raw * BATT_ADC_VREF * BATT_ADC_DIVIDER * 1000.0f / 4095.0f);
    int pct = battPercent(vbatMv, BATT_ADC_MIN_MV, BATT_ADC_MAX_MV);
    drawBattery(274, 14, 30, 15, pct, colInk);
  }
#elif BATT_SOURCE == 2
  if (fresh && gSensorBattValid) {
    drawBattery(274, 14, 30, 15, gSensorBatt, ink);
  }
#endif

  // температура / temperature
  char tBuf[8];
  if (gHaveData) {
    // Как на родном экране: сотые отбрасываются, а не округляются. / Like the stock display: truncate hundredths.
    int16_t t10 = gRawTemp / 10;
    bool neg = (t10 < 0);
    int16_t v = neg ? (int16_t)-t10 : t10;
    if (neg) snprintf(tBuf, sizeof(tBuf), "-%d.%d", v / 10, v % 10);
    else snprintf(tBuf, sizeof(tBuf), "%d.%d", v / 10, v % 10);
  } else snprintf(tBuf, sizeof(tBuf), "--.-");
  const int16_t tgap = 10;
  const int16_t ty = 56;
  int16_t tw = fitSegW(tBuf, 230, tgap);
  int16_t th = (tw * 124 + 50) / 100;
  int16_t tt = (tw * 175 + 500) / 1000;
  int16_t totalW = segTextW(tBuf, tw, tgap);

  // Цифры до точки и точку сдвигаем вместе, чтобы зазоры слева и справа от точки были равны.
  // Shift the digits before the dot together with it for even gaps on both sides.
  const int16_t dotShift = 8;
  const char *dot = strchr(tBuf, '.');
  if (dot) {
    char before[8], after[8];
    size_t n = (size_t)(dot - tBuf) + 1;  // включая точку / including the dot
    memcpy(before, tBuf, n);
    before[n] = 0;
    strcpy(after, dot + 1);
    drawSegText(before, 20 + dotShift, ty, tw, th, tt, tgap, ink);
    // segTextW() не включает зазор после последнего символа. / segTextW() excludes the trailing gap.
    drawSegText(after, 20 + segTextW(before, tw, tgap) + tgap, ty, tw, th, tt, tgap, ink);
  } else {
    drawSegText(tBuf, 20, ty, tw, th, tt, tgap, ink);
  }

  int16_t cx = 20 + totalW + 14;
  int16_t degR = (tw * 14 + 50) / 100;
  int16_t degLw = (tw * 5 + 50) / 100;
  if (degLw < 2) degLw = 2;
  ring(cx + (tw * 15 + 50) / 100, ty + (tw * 17 + 50) / 100, degR, degLw, ink);
  canvas.setFont(&lgfx::fonts::FreeSans24pt7b);
  canvas.setTextSize(1.2f);
  canvas.setTextDatum(textdatum_t::baseline_left);
  canvas.setTextColor(ink);
  canvas.drawString("C", cx + 8, ty + th * 92 / 100);

  // нижняя строка: смайлик + влажность + % / bottom row: smiley + humidity + %
  const int16_t smH = 52, hy = 167;
  bool comfortable = (gHum >= 20 && gHum <= 85) && (gTemp >= 19 && gTemp <= 27);
  int16_t smW = drawSmiley(24, hy, smH, comfortable, ink);

  char hBuf[4];
  if (gHaveData) snprintf(hBuf, sizeof(hBuf), "%u", (unsigned)gHum);
  else snprintf(hBuf, sizeof(hBuf), "--");
  const int16_t hgap = 8;
  int16_t hw = fitSegW(hBuf, 116, hgap);
  int16_t hwCap = (smH * 100 + 62) / 124;
  if (hw > hwCap) hw = hwCap;
  int16_t hh = (hw * 124 + 50) / 100;
  int16_t ht = (hw * 18 + 50) / 100;
  int16_t hTotal = segTextW(hBuf, hw, hgap);
  int16_t hx = 24 + smW + 22;
  int16_t dy = hy + (smH - hh) / 2;
  drawSegText(hBuf, hx, dy, hw, hh, ht, hgap, ink);

  int16_t px = hx + hTotal + 10;
  int16_t pw = (hh * 80 + 50) / 100;
  int16_t py = dy + hh - pw;
  int16_t plw = (ht * 55 + 50) / 100;
  if (plw < 3) plw = 3;
  int16_t cr = (pw * 14 + 50) / 100;
  if (cr < 3) cr = 3;
  int16_t pr = plw / 2;
  if (pr < 1) pr = 1;
  thickLine(px + pr, py + pw - pr, px + pw - pr, py + pr, pr, ink);
  for (int i = 0; i < 2; i++) {
    int16_t ccx = px + pw * (i ? 75 : 25) / 100;
    int16_t ccy = py + pw * (i ? 75 : 25) / 100;
    canvas.fillCircle(ccx, ccy, cr, colBg);
    ring(ccx, ccy, cr, plw, ink);
  }
}

static void drawList(const char *title) {
  canvas.fillScreen(colBg);
  canvas.setFont(&lgfx::fonts::FreeSansBold9pt7b);  // встроенный шрифт, только латиница / built-in font, Latin only
  canvas.setTextSize(1);
  canvas.setTextColor(colInk);

  canvas.setTextDatum(textdatum_t::baseline_left);
  canvas.drawString(title, 16, 26);

  // подсказка в правой части верхней строки: автоподключение и обратный отсчёт
  // hint on the right of the top line: auto-connect and a countdown
  if (gState == ST_SELECT && gAutoConnect) {
    uint32_t elapsed = millis() - gStateStart;
    uint32_t leftMs = (elapsed >= SELECT_MS) ? 0 : (SELECT_MS - elapsed);
    uint16_t leftSec = (leftMs + 999) / 1000;
    char hint[24];
    snprintf(hint, sizeof(hint), "autoconnect %us", leftSec);
    canvas.setTextDatum(textdatum_t::baseline_right);
    canvas.drawString(hint, 306, 26);
    canvas.setTextDatum(textdatum_t::baseline_left);
  }

  // индикатор сканирования / scan progress bar
  if (gState == ST_SCANNING) {
    int elapsed = millis() - gStateStart;
    if (elapsed > (int)SCAN_MS) elapsed = SCAN_MS;
    int w = 288 * elapsed / SCAN_MS;
    canvas.drawRect(16, 34, 288, 4, colInk);
    if (w > 0) canvas.fillRect(16, 34, w, 4, colInk);
  }

  // копируем строки под мьютексом, рисуем вне критической секции / copy visible rows under the mutex, draw outside the critical section
  char names[5][20], macs[5][18];
  int count, sel, top;
  portENTER_CRITICAL(&gDevMux);
  count = gDevCount;
  sel = gSelected;
  top = sel > 4 ? sel - 4 : 0;
  for (int row = 0; row < 5 && top + row < count; row++) {
    strncpy(names[row], gDevName[top + row], sizeof(names[0]) - 1);
    strncpy(macs[row], gDevMac[top + row], sizeof(macs[0]) - 1);
    names[row][sizeof(names[0]) - 1] = 0;
    macs[row][sizeof(macs[0]) - 1] = 0;
  }
  portEXIT_CRITICAL(&gDevMux);

  for (int row = 0; row < 5; row++) {
    int i = top + row;
    if (i >= count) break;
    int y = 68 + row * 30;
    bool selected = (i == sel);
    if (selected) canvas.fillRect(10, y - 18, 300, 24, colInk);
    uint16_t textColor = selected ? colBg : colInk;
    canvas.setTextColor(textColor);
    // Name column starts at 16; keep a guaranteed gap before the MAC.
    // Имя начинается с 16; перед MAC гарантированно остаётся зазор.
    const int16_t nameX = 16;
    const int16_t macRight = 306;
    const int16_t minGap = 12;
    char nameFit[20];
    strncpy(nameFit, names[row], sizeof(nameFit) - 1);
    nameFit[sizeof(nameFit) - 1] = 0;
    int16_t maxNameW = macRight - (int16_t)canvas.textWidth(macs[row]) - minGap - nameX;
    while (nameFit[0] && (int16_t)canvas.textWidth(nameFit) > maxNameW) {
      nameFit[strlen(nameFit) - 1] = 0;
    }
    canvas.setTextDatum(textdatum_t::baseline_left);
    canvas.drawString(nameFit, nameX, y);
    canvas.setTextDatum(textdatum_t::baseline_right);
    canvas.drawString(macs[row], macRight, y);
  }

  canvas.setTextColor(colInk);
  canvas.setTextDatum(textdatum_t::baseline_center);
  canvas.drawString("Short: select   Hold: connect", 160, 226);
}

// ===========================================================================
// Работа с BLE / BLE underlyings
// ===========================================================================
static portMUX_TYPE gPktMux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t gPkt[5];
static size_t gPktLen = 0;
static bool gPktNew = false;

static void onData(NimBLERemoteCharacteristic *, uint8_t *data, size_t len, bool) {
  if (len < 3) return;
  int16_t raw = (int16_t)(data[0] | (data[1] << 8));
  gRawTemp = raw;
  gTemp = raw / 100.0f;
  gHum = data[2];

  // ebe0ccc1 sends 5 bytes: temp(2), hum(1), battery mV(2).
  if (len >= 5) {
    uint16_t battMv = (uint16_t)(data[3] | (data[4] << 8));
    gSensorBatt = (uint8_t)battPercent(battMv, BATT_SENSOR_MIN_MV, BATT_SENSOR_MAX_MV);
    gSensorBattValid = true;
  }

  portENTER_CRITICAL(&gPktMux);
  gPktLen = len < sizeof(gPkt) ? len : sizeof(gPkt);
  memcpy(gPkt, data, gPktLen);
  gPktNew = true;
  portEXIT_CRITICAL(&gPktMux);

  gLastRx = millis();
  gHaveData = true;
}

// Печать последнего BLE-пакета из loop(), а не из колбэка / prints the last BLE packet from loop(), not from the callback
static void logPacket() {
  uint8_t pkt[sizeof(gPkt)];
  size_t len;
  portENTER_CRITICAL(&gPktMux);
  bool fresh = gPktNew;
  gPktNew = false;
  len = gPktLen;
  memcpy(pkt, gPkt, len);
  portEXIT_CRITICAL(&gPktMux);
  if (!fresh || len < 3) return;

  int16_t raw = (int16_t)(pkt[0] | (pkt[1] << 8));
  uint16_t battMv = len >= 5 ? (uint16_t)(pkt[3] | (pkt[4] << 8)) : 0;
  int batt = len >= 5 ? battPercent(battMv, BATT_SENSOR_MIN_MV, BATT_SENSOR_MAX_MV) : 0;
  Serial.printf("[BLE] len=%u:", (unsigned)len);
  for (size_t i = 0; i < len; i++) Serial.printf(" %02X", pkt[i]);
  Serial.printf(" | T=%.2f H=%u mV=%u batt=%d%%\n",
                raw / 100.0, (unsigned)pkt[2], (unsigned)battMv, batt);
}

// Async callbacks only set flags; the main loop does the rest.
// Асинхронные колбэки только выставляют флаги, остальное делает loop().
class ClientCallbacks : public NimBLEClientCallbacks {
  void onConnect(NimBLEClient *) override {
    gConnecting = false;
    if (gState == ST_SCANNING || gState == ST_SELECT || !gAttempting) {
      // удержание во время подключения или соединение вне попытки обновления: отбрасываем
      // long hold during connecting or a link outside an update attempt: drop it
      gDropLink = true;
      return;
    }
    gConnectPending = true;
    Serial.println("[BLE] connected");
  }
  void onConnectFail(NimBLEClient *, int reason) override {
    gConnecting = false;
    if (gState == ST_SCANNING || gState == ST_SELECT) return;
    Serial.printf("[BLE] connect failed: %d\n", reason);
    gNextTry = millis() + RECONNECT_MS;
  }
  void onDisconnect(NimBLEClient *, int) override {
    gConnecting = false;
    gConnectPending = false;
    gSubscribed = false;
    Serial.println("[BLE] disconnected");
  }
};
static ClientCallbacks gClientCallbacks;

// запускаем подключение без блокировки экрана / Start connecting without blocking the UI
static bool connectSensor(const String &mac) {
  if (!mac.length()) return false;
  if (!gClient) {
    gClient = NimBLEDevice::createClient();
    gClient->setConnectTimeout(10000);
    gClient->setClientCallbacks(&gClientCallbacks, false);
  }
  if (gClient->isConnected() || gConnecting) return true;
  gConnecting = true;
  // asyncConnect = true: returns at once, onConnect/onConnectFail fire later
  if (!gClient->connect(NimBLEAddress(mac.c_str(), BLE_ADDR_PUBLIC),
                        true, true)) {
    gConnecting = false;
    return false;
  }
  return true;
}

// после соединения подписываемся / Discover services and subscribe after the link is up
static bool subscribeSensor() {
  if (!gClient || !gClient->isConnected()) return false;
  NimBLERemoteCharacteristic *dataChar = nullptr;
  for (NimBLERemoteService *svc : gClient->getServices(true)) {
    for (NimBLERemoteCharacteristic *c : svc->getCharacteristics(true)) {
      if (c->getUUID().toString() == DATA_CHAR) dataChar = c;
    }
  }
  Serial.printf("[BLE] data char: %s, notify: %d\n", dataChar ? "found" : "not found",
                dataChar ? (int)dataChar->canNotify() : 0);
  if (!dataChar || !dataChar->canNotify()) {
    gClient->disconnect();
    return false;
  }
  gSubscribed = dataChar->subscribe(true, onData);
  Serial.printf("[BLE] subscribe: %s\n", gSubscribed ? "ok" : "failed");
  return gSubscribed;
}

static void startScan() {
  gAutoConnect = false;   // only the boot scan with no saved MAC uses auto-connect
  gTargetMac = "";
  gAttempting = false;
  gFailed = false;
  if (gScan && gScan->isScanning()) gScan->stop();
  portENTER_CRITICAL(&gDevMux);
  gDevCount = 0;
  gSelected = 0;
  portEXIT_CRITICAL(&gDevMux);
  gHaveData = false;
  gConnecting = false;
  gConnectPending = false;
  gSubscribed = false;
  if (gClient && gClient->isConnected()) gClient->disconnect();

  if (!gScan) {
    gScan = NimBLEDevice::getScan();   // в NimBLE 2.x один скангер (createScan() нет) / NimBLE 2.x has one scanner (no createScan())
    gScan->setActiveScan(true);
    gScan->setInterval(100);
    gScan->setWindow(100);
    gScan->setScanCallbacks(&gScanCallbacks, false);
  }
  gScan->clearResults();
  gScan->start(SCAN_MS, false, true);  // длительность в NimBLE — миллисекунды / NimBLE duration is in milliseconds
  gState = ST_SCANNING;
  gStateStart = millis();
}

static void startConnect(const String &mac) {
  gAutoConnect = false;   // a connection is being made, no auto-select needed
  gTargetMac = mac;
  if (gClient && gClient->isConnected()) gClient->disconnect();
  gConnecting = false;
  gConnectPending = false;
  gSubscribed = false;
  gState = ST_WAITING;
  gStateStart = millis();
  gAttempting = false;
  gFailed = false;
  gNextTry = 0;
  gHaveData = false;
}

// Периодическое обновление: подключиться, получить пакет, отключиться.
// Periodic update: connect, get one packet, disconnect.
static void serviceUpdate(uint32_t now) {
  if (gAttempting) {
    // Знаковое сравнение корректно и после переполнения millis().
    // Signed comparison stays correct across the millis() rollover.
    if (gHaveData && (int32_t)(gLastRx - gAttemptStart) >= 0) {
      gAttempting = false;
      gFailed = false;
      gNextTry = now + UPDATE_MS;
      gDropLink = true;
      gState = ST_MAIN;
      Serial.println("[BLE] update ok");
    } else if (now - gAttemptStart >= ATTEMPT_MS) {
      // Если колбэк подключения/разрыва не пришёл, не даём gConnecting залипнуть.
      // If no connect/disconnect callback arrived, do not let gConnecting hang.
      gConnecting = false;
      gAttempting = false;
      gFailed = true;
      gNextTry = now + RECONNECT_MS;
      gDropLink = true;
      Serial.println("[BLE] update failed, retrying");
    }
    else if (!gConnecting && !gSubscribed && now >= gNextTry) {
      gNextTry = now + RECONNECT_MS;
      connectSensor(gTargetMac);
    }
  } else if (now >= gNextTry) {
    gAttempting = true;
    gAttemptStart = now;
    connectSensor(gTargetMac);
  }
}

// ===========================================================================
// Кнопка BOOT / BOOT button
// ===========================================================================
static void onShortPress() {
  if (gState == ST_SCANNING || gState == ST_SELECT) {
    Serial.println("[BTN] short press: next sensor");
    gAutoConnect = false;   // пользователь выбирает сам / the user is choosing manually
    portENTER_CRITICAL(&gDevMux);
    if (gDevCount > 0) gSelected = (gSelected + 1) % gDevCount;
    portEXIT_CRITICAL(&gDevMux);
  } else {
    // Экран температуры и ожидание данных: только обновление. Тему меняет дабл клик.
    // Temperature screen and waiting for data: update only. The theme is changed by a double click.
    Serial.println("[BTN] short press: update");
    if (!gAttempting) {
      gNextTry = 0;         // обновить данные вне очереди / update immediately
    }                       // gFailed сбросит только успешный пакет / only a fresh packet clears gFailed
  }
}

static void onDoublePress() {
  Serial.println("[BTN] double press: theme");
  setTheme(!gInverted);   // инверсия до перезагрузки / inversion lasts until reboot
}

static void onLongPress() {
  Serial.println("[BTN] long press");
  gAutoConnect = false;   // any explicit action cancels auto-connect
  if (gState == ST_SCANNING || gState == ST_SELECT) {
    // Connect to a device already in the list; never restart scanning here.
    // Подключаемся к уже найденному устройству; поиск здесь не перезапускаем.
    String mac = selectedMac();
    if (!mac.length()) {
      // Список пуст: перезапускаем поиск, иначе экран выбора остаётся в тупике.
      // Empty list: restart scanning, otherwise the selection screen dead-ends.
      startScan();
      return;
    }
    if (gScan && gScan->isScanning()) gScan->stop();
    saveMac(mac);
    startConnect(mac);
  } else {
    // Главный экран, подключение и ожидание данных: приоритет у удержания.
    // Main screen, connecting and waiting: the long hold always wins.
    clearMac();   // удаляем сохранённый датчик / forget the saved sensor
    startScan();  // и запускаем поиск снова / and start scanning again
    // startScan() сбрасывает флаг; после ручного перезапуска поиска он нужен снова
    // startScan() clears the flag; re-arm auto-connect after a manual rescan
    gAutoConnect = true;
    Serial.println("[BTN] auto-connect armed");
  }
}

// Очередь фронтов кнопки из прерывания: нажатия не теряются, пока loop занят BLE.
// ISR edge queue: button presses are not lost while loop is busy with BLE.
#define BTN_QUEUE_LEN   16
#define BTN_DEBOUNCE_MS 20

struct BtnEdge {
  uint32_t ms;
  bool low;
};
static volatile BtnEdge gBtnEdges[BTN_QUEUE_LEN];
static volatile uint8_t gBtnHead = 0;
static volatile uint8_t gBtnTail = 0;

static void buttonIsr() {
  uint8_t next = (gBtnHead + 1u) & (BTN_QUEUE_LEN - 1);
  if (next == gBtnTail) return;  // очередь полна / queue full
  gBtnEdges[gBtnHead].ms = millis();
  gBtnEdges[gBtnHead].low = (digitalRead(BTN_PIN) == LOW);
  gBtnHead = next;
}

// Три жеста: короткое, удержание, дабл клик. / Three gestures: short, long, double.
// Короткое ждёт DOUBLE_MS, чтобы успеть различить его со вторым кликом.
// A short press waits DOUBLE_MS so it can be told apart from a double click.
static void handleButton() {
  static bool initialized = false;
  static bool levelLow = false;      // устоявшийся уровень / debounced level
  static uint32_t lastEdgeMs = 0;
  if (!initialized) {
    levelLow = (digitalRead(BTN_PIN) == LOW);
    lastEdgeMs = millis() - BTN_DEBOUNCE_MS;
    initialized = true;
  }
  static bool pressed = false;
  static uint32_t pressStart = 0;
  static bool longFired = false;
  static bool pendingShort = false;  // ждём окно дабл клика / awaiting double-click window
  static uint32_t pendingMs = 0;     // время отпускания первого клика / first release time
  static bool doubleCandidate = false;

  uint8_t tail = gBtnTail;
  while (tail != gBtnHead) {
    // volatile-структуру нельзя скопировать целиком: читаем поля по отдельности.
    // A volatile struct cannot be copied as a whole: read its fields separately.
    uint32_t ms = gBtnEdges[tail].ms;
    bool low = gBtnEdges[tail].low;
    tail = (tail + 1u) & (BTN_QUEUE_LEN - 1);

    if (low == levelLow) continue;                            // повтор уровня / repeated level
    if ((uint32_t)(ms - lastEdgeMs) < BTN_DEBOUNCE_MS) continue;  // дребезг / bounce

    levelLow = low;
    lastEdgeMs = ms;

    if (low) {
      // Второй клик пришёл в окне первого — короткое действие отменяется.
      // Second click inside the window cancels the pending short action.
      if (pendingShort && (uint32_t)(ms - pendingMs) <= DOUBLE_MS) {
        doubleCandidate = true;
      }
      pressed = true;
      pressStart = ms;
      longFired = false;
    } else {
      if (!pressed) continue;
      uint32_t dur = ms - pressStart;
      pressed = false;

      if (longFired || dur >= LONG_MS) {
        pendingShort = false;
        doubleCandidate = false;
        if (!longFired) {
          longFired = true;
          onLongPress();
        }
        continue;
      }
      if (doubleCandidate) {
        doubleCandidate = false;
        pendingShort = false;
        onDoublePress();
        continue;
      }
      if (dur < SHORT_MS) {
        pendingShort = true;
        pendingMs = ms;
      } else {
        pendingShort = false;  // среднее нажатие игнорируется / mid-length press is ignored
      }
    }
  }
  gBtnTail = tail;  // все фронты прочитаны / all edges consumed

  // Удержание могло закончиться, пока loop был занят BLE.
  // Long hold may expire while loop is busy with BLE.
  if (pressed && !longFired && (uint32_t)(millis() - pressStart) >= LONG_MS) {
    longFired = true;
    onLongPress();
    pendingShort = false;
    doubleCandidate = false;
  }

  // Окно дабл клика прошло — выполняем короткое действие.
  // Double-click window has passed - run the short action.
  if (pendingShort && (uint32_t)(millis() - pendingMs) >= DOUBLE_MS) {
    pendingShort = false;
    onShortPress();
  }
}

// ===========================================================================
// Основной цикл / Setup / Loop / Инициализация
// ===========================================================================
void setup() {
  Serial.begin(115200);

  pinMode(BTN_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN_PIN), buttonIsr, CHANGE);
#if BATT_SOURCE == 1 && BATT_PIN >= 0
  analogReadResolution(12);
#endif

  lcd.init();
  lcd.setRotation(TFT_ROTATION);
  lcd.setBrightness(TFT_BRIGHTNESS);
  // Спрайт с палитрой: 76,8 КБ вместо 153,6 КБ. / 8-bit palette sprite: 76.8 KB instead of 153.6 KB.
  // In palette mode setColor() uses the LOW BYTE of the RGB565 value as the
  // palette index, so the four colors used by the UI are mapped to those indices.
  canvas.setColorDepth(lgfx::color_depth_t::palette_8bit);
  canvas.setPsram(psramFound());   // используем PSRAM, если она есть / use PSRAM when the chip has it
  canvas.createSprite(320, 240);   // создаёт палитру по умолчанию / creates a default grayscale palette
  canvas.setPaletteColor(0xFF, TFT_WHITE);
  canvas.setPaletteColor(0x00, TFT_BLACK);
  canvas.setPaletteColor(0xD3, 0x9CD3);   // серый светлой темы / faded gray, light theme
  canvas.setPaletteColor(0x10, 0x8410);   // серый тёмной темы / faded gray, dark theme
  canvas.setTextDatum(textdatum_t::top_left);

  // Заставка при включении: 2 с, чёрные буквы на белом фоне, как на градуснике
  // Startup splash for 2 s: black letters on white, like the original thermometer
  canvas.fillScreen(TFT_WHITE);
  canvas.setTextColor(TFT_BLACK);
  canvas.setTextSize(1);
  canvas.setFont(&lgfx::fonts::FreeSansBold24pt7b);
  // если имя датчика не помещается, уменьшаем шрифт / shrink the font if the name does not fit
  if (canvas.textWidth(SENSOR_NAME) > 296) {
    canvas.setFont(&lgfx::fonts::FreeSansBold18pt7b);
  }
  canvas.setTextDatum(textdatum_t::baseline_center);
  canvas.drawString("Xiaomi", 160, 100);
  canvas.drawString(SENSOR_NAME, 160, 142);
  canvas.pushSprite(0, 0);
  delay(2000);
  canvas.setTextDatum(textdatum_t::top_left);


  NimBLEDevice::init("");
#if SAVE_SENSOR
  gPrefs.begin("mitemp", false);
  gSavedMac = gPrefs.isKey("mac") ? gPrefs.getString("mac", "") : "";
  Serial.printf("Sensor memory: ON, saved MAC: %s\n",
                gSavedMac.length() ? gSavedMac.c_str() : "(none)");

  if (gSavedMac.length()) {
    startConnect(gSavedMac);       // сразу подключаемся к сохранённому датчику / connect to the saved sensor immediately
  } else {
    startScan();
    gAutoConnect = true;   // connect to the first found sensor after SELECT_MS
    Serial.println("[BTN] auto-connect armed");
  }
#else
  gSavedMac = "";
  Serial.println("Sensor memory: OFF, scan on every boot");
  startScan();
  gAutoConnect = true;   // connect to the first found sensor after SELECT_MS
  Serial.println("[BTN] auto-connect armed");
#endif
}

void loop() {
  handleButton();
  uint32_t now = millis();

  if (gDropLink) {
    // удержание во время подключения прервало сканирование: закрываем поздний линк
    // long hold during connecting cancelled the link: close it now that scanning is active
    gDropLink = false;
    if (gClient && gClient->isConnected()) gClient->disconnect();
  }
  if (gSubscribed && gClient && !gClient->isConnected()) gSubscribed = false;
  if (gConnectPending) {
    gConnectPending = false;
    // Пакет может прийти прямо во время subscribe(): не теряем его, считая «до попытки».
    // A packet may arrive inside subscribe(): do not discard it as "before the attempt".
    uint32_t rxMark = millis();
    if (subscribeSensor()) gAttemptStart = rxMark;
    handleButton();  // обработать нажатия, пришедшие во время подписки / process presses during subscription
    now = millis();
  }

  if (gState == ST_SCANNING) {
    if (now - gStateStart >= SCAN_MS) {
      if (gScan && gScan->isScanning()) gScan->stop();
      int savedIdx = findSavedInList();
      gSelected = savedIdx >= 0 ? savedIdx : 0;
      gState = ST_SELECT;
      gStateStart = millis();
      Serial.println("[BLE] scan finished, select list: 30 s to auto-connect");
    }
  } else if (gState == ST_SELECT) {
    if (gAutoConnect && now - gStateStart >= SELECT_MS) {
      String mac = selectedMac();
      if (mac.length()) {
        gAutoConnect = false;
        Serial.printf("[BTN] auto-connect to %s\n", mac.c_str());
        saveMac(mac);
        startConnect(mac);
      } else {
        // Нет ни одного датчика — ищем снова, иначе счётчик просто застынет на 0 s.
        // No sensors found: scan again instead of leaving the countdown stuck at 0 s.
        startScan();
        gAutoConnect = true;
        Serial.println("[BLE] empty list, rescanning");
      }
    }
  } else if (gState == ST_WAITING || gState == ST_MAIN) {
    serviceUpdate(millis());
  }

  static uint32_t lastDraw = 0;
  if (now - lastDraw >= 300) {
    lastDraw = now;
    if (gState == ST_SCANNING) {
      drawList("Scanning...");
    } else if (gState == ST_SELECT) {
      drawList("Select sensor:");
    } else {
      drawMainScreen();
    }
    canvas.pushSprite(0, 0);
  }

  static uint32_t lastPktLog = 0;
  if (now - lastPktLog >= 3000) {
    lastPktLog = now;
    logPacket();
  }

  delay(10);
}

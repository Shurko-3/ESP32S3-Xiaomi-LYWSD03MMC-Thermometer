# Xiaomi LYWSD03MMC Thermometer on ESP32-S3

[RU] Термометр Xiaomi LYWSD03MMC на ESP32-S3 + дисплей ST7789 240×320 (SPI)  
[EN] Xiaomi LYWSD03MMC thermometer on ESP32-S3 + ST7789 240×320 SPI display

[RU] Прошивка находит рядом градусники Xiaomi LYWSD03MMC, подключается к одному из них и
периодически читает температуру, влажность и напряжение батареи. Показания выводятся на
экран ST7789 — без телефона и облачных сервисов. Проверено с заводской прошивкой Xiaomi:
программа читает 5-байтовый BLE-пакет (температура, влажность, mV батареи). Датчик может
одновременно работать и с родным шлюзом Xiaomi.

[EN] The firmware finds nearby Xiaomi LYWSD03MMC thermometers, connects to one of them and
periodically reads temperature, humidity and battery voltage. Everything is shown on the
ST7789 display — no phone and no cloud needed. Tested with the stock Xiaomi firmware:
the program reads a 5-byte BLE packet (temperature, humidity, battery mV). The sensor can
also keep working with the native Xiaomi gateway at the same time.

## [RU] Фотографии устройства / [EN] Device photos

[RU] Реальные фотографии собранного устройства. /
[EN] Real photos of the assembled device.

![Фото 1 / Photo 1](docs/5217828109057468031.jpg)

*[RU] Фото 1 (основное). / [EN] Photo 1 (main).*

![Фото 2 / Photo 2](docs/5217828109057468032.jpg)

*[RU] Фото 2. / [EN] Photo 2.*

![Фото 3 / Photo 3](docs/5217828109057468033.jpg)

*[RU] Фото 3. / [EN] Photo 3.*

![Фото 4 / Photo 4](docs/5213052552100914049.jpg)

*[RU] Фото 4. / [EN] Photo 4.*

## [RU] Что умеет

- **Показывать заставку при включении.** Две секунды на экране крупные чёрные буквы
  `Xiaomi` и `LYWSD03MMC` на белом фоне — как на самом градуснике.
- **Сканировать датчики.** За 30 секунд находит до 12 градусников с точным именем
  `LYWSD03MMC` и показывает список: имя слева, MAC-адрес справа, с гарантированным зазором.
- **Подключаться самому.** После 30-секундного поиска список ещё 30 секунд ждёт выбора.
  В верхней строке справа идёт подсказка `autoconnect` с обратным отсчётом. Без короткого
  нажатия или удержания ESP32 подключается к первому датчику в списке; при `SAVE_SENSOR 1`
  его MAC сохраняется. Короткое нажатие или удержание в списке отменяет автоподключение;
  дабл клик только меняет тему и его не отменяет. Ручной перезапуск поиска с главного экрана
  взводит автоподключение снова.
- **Запоминать последний градусник.** При `SAVE_SENSOR 1` выбранный MAC сохраняется в NVS
  (Flash), и следующее включение происходит без сканирования. При `SAVE_SENSOR 0` память
  выключена: каждый запуск начинается с поиска.
- **Управляться одной кнопкой.** Короткое нажатие в списке перебирает датчики, а на экране
  температуры запускает внеочередное обновление, если оно уже не идёт. Долгое нажатие в списке
  подключает выбранный датчик; вне списка — забывает сохранённый датчик (если память включена)
  и запускает поиск заново. Дабл клик в любом режиме переключает тему.
- **Показывать главный экран.** Крупная температура сегментными цифрами, смайлик комфорта,
  влажность и `%`, значки Bluetooth и батареи. До первого пакета вместо температуры
  показывается `--.-`, вместо влажности — `--`. Экран «Connecting...» не показывается.
- **Показывать заряд батареи.** Иконка в правом верхнем углу берёт данные либо из BLE-пакета
  градусника (CR2032: 3000 мВ — 100%, 2500 мВ — 0%), либо с ADC платы ESP32 (линейная шкала
  `BATT_ADC_MIN_MV` / `BATT_ADC_MAX_MV`, делитель `BATT_ADC_DIVIDER`). Источник выбирается
  константой `BATT_SOURCE`; по умолчанию используется батарея датчика. Напряжение датчика
  в мВ выводится в Serial в строке BLE-пакета независимо от `BATT_SOURCE`.
- **Показывать комфорт смайликом.** Весёлый смайлик — при температуре 19–27 °C и влажности
  20–85%; в остальных случаях нейтральный. Если данные устарели или обновление не удалось,
  выражение не меняется — гаснет только цвет показаний.
- **Обновлять данные по таймеру.** ESP32 подключается к датчику раз в `UPDATE_INTERVAL_MIN`
  минут (1–30, по умолчанию 2), получает свежий пакет и отключается, чтобы датчик меньше
  тратил батарею. Между обновлениями соединения нет.
- **Показывать состояние связи цветом.** Значок Bluetooth: основной цвет — идёт обновление,
  серый — данные актуальны и соединения сейчас нет, мигает — последняя попытка не удалась.
  При неудаче показания становятся серыми; после 30-секундного таймаута попытка повторяется
  через 5 секунд.
- **Рассказывать о своём состоянии.** В Serial не чаще раза в 3 секунды печатается новый
  сырой BLE-пакет, а нажатия кнопок и ключевые события — отдельными сообщениями.

### [RU] Как это работает

1. При включении сначала показывается 2-секундная заставка, затем программа проверяет,
   сохранён ли MAC датчика.
2. Если датчик известен — сразу подключается к нему и ждёт первый пакет с температурой.
3. Если сохранённого датчика нет — 30 секунд ищет градусники и показывает найденные.
4. Дальше можно выбрать датчик кнопкой или просто подождать 30 секунд: программа подключится
   к первому в списке и, если память включена, запомнит его.
5. На главном экране — крупная температура, смайлик комфорта, влажность, значки Bluetooth
   и батареи. Показания обновляются по таймеру, а значок Bluetooth показывает состояние связи.
6. Каждый цикл обновления: подключение, ожидание первого пакета не дольше 30 секунд после
   подписки, отключение. Если попытка не удалась, после 30-секундного таймаута она
   повторяется через 5 секунд, пока данные не обновятся. Новый поиск — долгим нажатием
   в любой момент: на главном экране,
   при подключении или в ожидании данных.

### [RU] Файлы проекта

- `esp32s3-xiaomi-thermometer.ino` — основная прошивка: BLE, кнопка, экран и логика обновления.
- `lgfx_config.h` — конфигурация дисплея LovyanGFX; пины и параметры задаются в блоке
  `USER SETTINGS` скетча.
- `README.md` — это описание.
- `LICENSE` — лицензия MIT, `Copyright (c) 2026 Shurko-3`.
- `.gitignore` — исключает сборку Arduino и временные файлы редакторов.
- `docs/*.jpg` — реальные фотографии устройства, прошивкой не используются.

### [RU] Железо

| Деталь | Примечание |
|---|---|
| ESP32-S3 | Любая плата ESP32-S3, Flash от 4 МБ (проверено); PSRAM не обязательна |
| LYWSD03MMC | Заводская прошивка Xiaomi; 5-байтовый BLE-пакет (температура, влажность, mV батареи) |
| ST7789 | 240×320, 4-проводной SPI (в прошивке альбомная 320×240, `TFT_ROTATION 1`) |
| Кнопка BOOT | Встроенная кнопка GPIO0 или внешняя кнопка GPIO0 → GND |
| Иконка батареи | Источник выбирается: BLE-пакет датчика, ADC ESP32 или скрыта |

Подключение по умолчанию меняется в блоке `USER SETTINGS` в начале `.ino`:

| Пин экрана | Сигнал | ESP32-S3 GPIO |
|---|---|---|
| CLK / SCK | `RG_GPIO_LCD_CLK` | 17 |
| MOSI / SDA | `RG_GPIO_LCD_MOSI` | 16 |
| CS | `RG_GPIO_LCD_CS` | 42 |
| DC / A0 | `RG_GPIO_LCD_DC` | 15 |
| RESET | `RG_GPIO_LCD_RST` | 41 (`-1`, если не подключён) |
| Подсветка | `RG_GPIO_LCD_BCKL` | 18 (`-1`, если не подключена) |

3,3 В и GND как обычно. **Не** используй для экрана GPIO0, 3, 45 и 46 — это strapping-пины.

### [RU] Настройки прошивки

| Константа | По умолчанию | Назначение |
|---|---|---|
| `TFT_ROTATION` | `1` | Альбомная ориентация 320×240 |
| `TFT_BRIGHTNESS` | `255` | Яркость подсветки, 0..255 |
| `TFT_INVERT` / `TFT_RGB_ORDER` / `TFT_BL_INVERTED` | `false` | Коррекция экрана и подсветки |
| `BATT_SOURCE` | `2` | `0` — скрыта, `1` — ADC ESP32, `2` — батарея датчика |
| `BATT_PIN` | `-1` | ADC-пин для `BATT_SOURCE 1` |
| `SAVE_SENSOR` | `1` | Сохранять MAC выбранного датчика в NVS |
| `UPDATE_INTERVAL_MIN` | `2` | Период обновления, 1–30 минут |
| `BTN_PIN` | `0` | Кнопка BOOT, активна LOW |

### [RU] Библиотеки и настройки платы

Установить через **Инструменты → Менеджер библиотек**:

- **LovyanGFX** от lovyan03 — версия 1.2+ (проверено с 1.3.1)
- **NimBLE-Arduino** от h2zero — версия **2.x** (проверено с 2.6.0; нужна именно 2.x)

`Arduino.h` и `Preferences.h` входят в ядро ESP32 для Arduino.

Настройки платы в Arduino IDE:

- Плата: **ESP32S3 Dev Module**
- USB CDC On Boot: **Disabled**
- Частота CPU: **240 МГц**
- Режим Flash: **QIO**, размер Flash: **4 МБ или больше**
- Разметка: любая подходящая для размера Flash (например, Default для 4 МБ)
- PSRAM: **OPI PSRAM** или **Disabled** — работают оба варианта
- Скорость загрузки: **115200**

Открой `esp32s3-xiaomi-thermometer.ino`, отредактируй блок **USER SETTINGS**, затем
скомпилируй и залей прошивку.

### [RU] Источник заряда батареи

- `0` — иконка скрыта.
- `1` — встроенная батарея платы через ADC ESP32 на пине `BATT_PIN`. Напряжение считается как
  `vbat = raw * BATT_ADC_VREF * BATT_ADC_DIVIDER * 1000 / 4095` (мВ). Проценты линейно между
  `BATT_ADC_MIN_MV` (0%) и `BATT_ADC_MAX_MV` (100%). По умолчанию: 3250 мВ и 4050 мВ,
  делитель 2:1 (`BATT_ADC_DIVIDER 2.0f`), опорное напряжение 3.3 В (`BATT_ADC_VREF 3.3f`).
  Иконка показывается, пока `BATT_PIN >= 0`.
- `2` — процент заряда рассчитывается из байтов 3–4 (мВ) BLE-пакета LYWSD03MMC по шкале
  CR2032: 3000 мВ → 100%, 2500 мВ → 0% (по умолчанию). Оба порога меняются константами
  `BATT_SENSOR_MAX_MV` / `BATT_SENSOR_MIN_MV`. Иконка показывается, только пока данные
  от датчика свежие (`UPDATE_INTERVAL_MIN` + 60 с).

### [RU] Память выбранного датчика

- `1` — **включено** (по умолчанию). Выбранный датчик сохраняется в NVS (Flash), при включении
  питания подключение к нему происходит сразу. Долгое нажатие на главном экране, при
  подключении или в ожидании данных «забывает» датчик и запускает поиск заново.
- `0` — **выключено**. Ничего во Flash не пишется: при каждом запуске идёт 30-секундное
  сканирование. Если за 30 с после поиска датчик не выбран вручную, подключается первый
  в списке.

В Serial при старте видно `Sensor memory: ON, saved MAC: ...` или
`Sensor memory: OFF, scan on every boot`.

### [RU] Интервал обновления и индикация

`UPDATE_INTERVAL_MIN` задаёт, как часто ESP32 подключается к датчику за свежими данными.

- Допустимо от `1` до `30` минут; значение вне диапазона обрезается. По умолчанию `2`.
- Каждый цикл: подключение, ожидание первого пакета не дольше 30 секунд после подписки,
  отключение. Между обновлениями соединения нет, поэтому датчик тратит меньше батареи.
- Если попытка не удалась, после 30-секундного таймаута она повторяется через 5 секунд,
  пока данные не обновятся.
- Данные считаются актуальными в течение `UPDATE_INTERVAL_MIN` + 60 секунд после последнего
  пакета. Позже показания приглушаются.

| Цвет значка Bluetooth | Значение |
|---|---|
| Основной цвет (чёрный в светлой теме, белый в тёмной) | Идёт обновление: подключение или ожидание пакета |
| Серый | Данные актуальны, соединения сейчас нет |
| Мигает | Последнее обновление не удалось, датчика, вероятно, нет рядом |

При неудачном обновлении показания становятся серыми. Прочерки `--.-` и `--` означают,
что данных от датчика ещё не было.

### [RU] Управление

- **Сканирование:** 30 с поиска, затем ещё 30 с ожидания выбора; имя слева, MAC справа.
- **Короткое нажатие BOOT:** в списке — выбрать следующий датчик; на экране температуры —
  запустить обновление вне очереди. Если обновление уже идёт, оно не прерывается. Короткое
  действие выполняется через 300 мс, чтобы отличить его от дабл клика.
- **Нажатие 700–1500 мс** игнорируется.
- **Дабл клик BOOT:** в любом режиме только переключает тему. Инверсия цветов не сохраняется
  после перезагрузки.
- **Автоподключение:** если MAC не сохранён (или `SAVE_SENSOR 0`), после поиска скетч ждёт
  выбора ещё 30 секунд. Без короткого нажатия или удержания подключается первый датчик
  в списке; дабл клик только меняет тему и автоподключение не отменяет. Итого от запуска
  поиска до подключения проходит до ~62 с (2 с заставки + 30 с поиска + 30 с ожидания).
  Если за это время датчиков не найдено, поиск начинается заново.
- **Удержание BOOT (>1,5 с):** в списке — подключиться к найденному датчику, даже если поиск
  ещё идёт и список уже не пуст; при пустом списке поиск начинается заново, а автоподключение
  отменяется. На главном экране, при подключении и в ожидании данных удержание
  удаляет сохранённый датчик и запускает поиск заново. После такого перезапуска
  автоподключение взводится снова.
- **Подключение:** BLE-подключение асинхронное, поэтому экран не зависает. Вместо заставки
  «Connecting...» остаётся главный экран, а значок Bluetooth меняет цвет.
- **Serial:** короткое нажатие печатает `[BTN] short press: update` (в списке —
  `[BTN] short press: next sensor`), дабл клик — `[BTN] double press: theme`,
  удержание — `[BTN] long press`. Также видны `[BTN] auto-connect armed`,
  `[BLE] update ok` и `[BLE] update failed, retrying`.

### [RU] Serial и память

Когда приходит новый BLE-пакет, скетч выводит его в Serial со скоростью 115200
не чаще одного раза в 3 с:

```
[BLE] len=5: 55 09 3C 86 0B | T=23.89 H=60 mV=2950 batt=90%
```

Формат: температура — 2 байта со знаком, делится на 100; влажность — 1 байт;
напряжение батареи датчика — 2 байта в мВ.

На главном экране десятые получаются усечением сотых (`raw / 10`), как у родного
градусника: `23.89` → `23.8`. В Serial остаётся точное значение с сотыми.

Экран целиком рисуется в спрайте **8 бит на пиксель с палитрой**: 320×240 = **76,8 КБ**
вместо 153,6 КБ у обычного 16-битного буфера. Экономия — около **77 КБ внутренней RAM**.
В интерфейсе используется всего четыре цвета. Если PSRAM есть, спрайт автоматически
размещается в ней (`setPsram(psramFound())`); если её нет — работает из внутренней RAM.
**PSRAM не обязательна.**

### [RU] Устранение неполадок

| Проблема | Решение |
|---|---|
| Пустой экран | Проверь пины CS/DC/RST, попробуй `TFT_ROTATION` 0..3 |
| Поменялись красный и синий | Поставь `TFT_RGB_ORDER true` |
| Цвета как негатив | Поставь `TFT_INVERT true` |
| Подсветка не горит | Поменяй `TFT_BL_INVERTED` на `true` (сейчас `false`) или проверь пин BLK |
| Кнопка не работает | GPIO0 должен соединяться с GND через кнопку BOOT |
| Мигает Bluetooth-иконка | Последнее обновление не удалось: датчик далеко или выключен. Подойди ближе к датчику. Долгое нажатие в любой момент, кроме списка, запускает новый поиск |

---

## [EN] Features

- **Startup splash.** For two seconds the display shows large black `Xiaomi` and
  `LYWSD03MMC` letters on white, just like the original thermometer.
- **Scan for sensors.** Finds up to 12 thermometers with the exact name `LYWSD03MMC`
  within 30 seconds and lists them: name on the left, MAC address on the right,
  with a guaranteed gap.
- **Connect without any input.** After the 30-second scan, the list waits another
  30 seconds for a choice. The top line shows `autoconnect` with a countdown. If no
  short press or hold, the ESP32 connects to the first sensor in the list; with
  `SAVE_SENSOR 1` its MAC is saved. A short press or hold in the list cancels auto-connect;
  a double click only changes the theme and does not cancel it. A manual rescan from the main
  screen arms auto-connect again.
- **Remember the last thermometer.** With `SAVE_SENSOR 1` the chosen MAC is saved in
  NVS (flash), so the next power-up connects immediately without scanning. With
  `SAVE_SENSOR 0` nothing is stored and every boot starts with a scan.
- **One-button control.** A short press in the list cycles through found sensors; on the
  temperature screen it triggers an immediate update unless one is already running. A long
  hold in the list connects to the selected sensor; outside the list it forgets the saved
  sensor (if memory is enabled) and restarts scanning. A double click in any mode toggles
  the theme.
- **Main screen.** Large 7-segment temperature, comfort smiley, humidity and `%`,
  Bluetooth and battery icons. Until the first packet the temperature reads `--.-`
  and humidity reads `--`. There is no "Connecting..." screen.
- **Battery icon.** The icon in the top-right corner reads either the thermometer's
  BLE packet (CR2032 scale: 3000 mV — 100%, 2500 mV — 0%) or the ESP32 ADC on the
  board's own battery (linear scale `BATT_ADC_MIN_MV` / `BATT_ADC_MAX_MV`, divider
  `BATT_ADC_DIVIDER`). Select the source with `BATT_SOURCE`; the sensor battery is
  used by default. The sensor voltage in mV is printed in the BLE packet line regardless
  of `BATT_SOURCE`.
- **Comfort smiley.** Happy at 19–27 °C and 20–85% humidity; neutral otherwise. If
  data is stale or an update fails, the expression stays and only the color is dimmed.
- **Periodic updates.** The ESP32 connects to the sensor every `UPDATE_INTERVAL_MIN`
  minutes (1–30, default 2), takes one fresh packet and disconnects, so the sensor's
  battery lasts longer. There is no link between updates.
- **Link state by color.** The Bluetooth icon uses the main color while an update
  runs, grey when data is current and no link is up, and blinks when the last attempt
  failed. On failure the readings turn grey; after a 30-second timeout the attempt is
  repeated in 5 seconds.
- **State reports.** Serial prints a new raw BLE packet at most once every 3 seconds,
  while button presses and key events are printed as separate messages.

### [EN] How it works

1. On power-up the sketch shows a 2-second splash, then checks whether a sensor MAC was saved.
2. If the sensor is known, it connects immediately and waits for the first temperature packet.
3. If there is no saved sensor, it scans for 30 seconds and lists the thermometers it finds.
4. You can then pick a sensor with the button, or simply wait 30 seconds: the sketch connects
   to the first one in the list and, if memory is enabled, saves its MAC.
5. The main screen shows a large temperature, a comfort smiley, humidity, and the Bluetooth
   and battery icons. Readings are refreshed on a timer; the Bluetooth icon shows the link state.
6. Each update: connect, wait up to 30 seconds for the first packet after subscribing,
   disconnect. If an attempt fails, it is retried in 5 seconds after the 30-second timeout
   until data is updated. A long hold starts a new scan at any time, also while connecting
   or waiting for data.

### [EN] Project files

- `esp32s3-xiaomi-thermometer.ino` — the main firmware: BLE, button, display and update logic.
- `lgfx_config.h` — LovyanGFX display configuration; pins and options are set in the
  sketch's `USER SETTINGS` block.
- `README.md` — this description.
- `LICENSE` — MIT license, `Copyright (c) 2026 Shurko-3`.
- `.gitignore` — excludes Arduino build output and editor temporaries.
- `docs/*.jpg` — real photos of the device; they are not used by the firmware.

### [EN] Hardware

| Part | Notes |
|---|---|
| ESP32-S3 | Any ESP32-S3 board; at least 4 MB flash (tested); PSRAM is optional |
| LYWSD03MMC | Stock Xiaomi firmware; 5-byte BLE packet (temperature, humidity, battery mV) |
| ST7789 | 240×320, 4-wire SPI (firmware uses landscape 320×240, `TFT_ROTATION 1`) |
| BOOT button | Onboard GPIO0 button, or external push button GPIO0 → GND |
| Battery icon | Source is selectable: BLE sensor packet, ESP32 ADC, or hidden |

Default wiring is changed in the `USER SETTINGS` block at the top of the `.ino`:

| Display pin | Signal name | ESP32-S3 GPIO |
|---|---|---|
| CLK / SCK | `RG_GPIO_LCD_CLK` | 17 |
| MOSI / SDA | `RG_GPIO_LCD_MOSI` | 16 |
| CS | `RG_GPIO_LCD_CS` | 42 |
| DC / A0 | `RG_GPIO_LCD_DC` | 15 |
| RESET | `RG_GPIO_LCD_RST` | 41 (`-1` if not connected) |
| Backlight | `RG_GPIO_LCD_BCKL` | 18 (`-1` if not connected) |

Use 3.3 V and GND as usual. Do **not** use GPIO0, 3, 45 or 46 for the display — they are
strapping pins.

### [EN] Firmware settings

| Constant | Default | Meaning |
|---|---|---|
| `TFT_ROTATION` | `1` | Landscape 320×240 |
| `TFT_BRIGHTNESS` | `255` | Backlight brightness, 0..255 |
| `TFT_INVERT` / `TFT_RGB_ORDER` / `TFT_BL_INVERTED` | `false` | Display and backlight correction |
| `BATT_SOURCE` | `2` | `0` — hidden, `1` — ESP32 ADC, `2` — sensor battery |
| `BATT_PIN` | `-1` | ADC pin for `BATT_SOURCE 1` |
| `SAVE_SENSOR` | `1` | Save the chosen sensor MAC in NVS |
| `UPDATE_INTERVAL_MIN` | `2` | Update period, 1–30 minutes |
| `BTN_PIN` | `0` | BOOT button, active LOW |

### [EN] Libraries and board settings

Install via **Tools → Manage Libraries**:

- **LovyanGFX** by lovyan03 — version 1.2+ (tested with 1.3.1)
- **NimBLE-Arduino** by h2zero — version **2.x** (tested with 2.6.0; 2.x is required)

`Arduino.h` and `Preferences.h` come with the ESP32 Arduino core.

Arduino IDE board settings:

- Board: **ESP32S3 Dev Module**
- USB CDC On Boot: **Disabled**
- CPU Frequency: **240 MHz**
- Flash Mode: **QIO**, Flash Size: **4 MB or more**
- Partition Scheme: any suitable for the flash size (e.g. Default for 4 MB)
- PSRAM: **OPI PSRAM** or **Disabled** — both work
- Upload Speed: **115200**

Open `esp32s3-xiaomi-thermometer.ino`, edit the **USER SETTINGS** block, then compile and
upload.

### [EN] Battery icon source

- `0` — hidden.
- `1` — the board's own battery via ESP32 ADC on `BATT_PIN`. Voltage is calculated as
  `vbat = raw * BATT_ADC_VREF * BATT_ADC_DIVIDER * 1000 / 4095` (mV). The percentage is linear
  between `BATT_ADC_MIN_MV` (0%) and `BATT_ADC_MAX_MV` (100%). Defaults: 3250 mV and 4050 mV,
  2:1 divider (`BATT_ADC_DIVIDER 2.0f`), 3.3 V reference (`BATT_ADC_VREF 3.3f`). The icon is
  shown whenever `BATT_PIN >= 0`.
- `2` — battery level calculated from bytes 3–4 (mV) of the LYWSD03MMC BLE packet using the
  CR2032 scale: 3000 mV → 100%, 2500 mV → 0% (default). Both thresholds are configurable via
  `BATT_SENSOR_MAX_MV` / `BATT_SENSOR_MIN_MV`. The icon only appears while sensor data is
  fresh (`UPDATE_INTERVAL_MIN` + 60 s).

### [EN] Sensor memory

- `1` — **enabled** (default). The chosen sensor is saved in NVS (flash) and connected to
  immediately on the next power-up. A long hold on the main screen, while connecting or
  waiting for data, forgets it and restarts scanning.
- `0` — **disabled**. Nothing is written to flash: every boot runs a 30-second scan. If no
  sensor is picked manually within 30 s after the scan, the first one in the list is connected.

Serial prints `Sensor memory: ON, saved MAC: ...` or
`Sensor memory: OFF, scan on every boot` at startup.

### [EN] Update interval and indications

`UPDATE_INTERVAL_MIN` sets how often the ESP32 connects to the sensor for fresh data.

- Allowed range: `1` to `30` minutes; values outside it are clamped. Default `2`.
- Each cycle: connect, wait for the first packet at most 30 seconds after subscribing,
  disconnect. There is no connection between updates, so the sensor uses less battery.
- If an attempt fails, it is retried in 5 seconds after the 30-second timeout until
  data is updated.
- Data counts as current for `UPDATE_INTERVAL_MIN` + 60 seconds after the last packet.
  After that the readings are dimmed.

| Bluetooth icon | Meaning |
|---|---|
| Main color (black in the light theme, white in the dark theme) | An update is running: connecting or waiting for a packet |
| Grey | Data is current, no link right now |
| Blinking | The last update failed, the sensor is probably out of range |

Readings turn grey after a failed update. The dashes `--.-` and `--` mean that no packet
from the sensor has been received yet.

### [EN] Controls

- **Scanning:** scans BLE for 30 s, then waits another 30 s for a selection; name on the
  left, MAC on the right.
- **Short BOOT press:** in the list, selects the next sensor; on the temperature screen,
  triggers an immediate update. An update already in progress is not interrupted. The short
  action is delayed by 300 ms to tell it apart from a double click.
- **A 700–1500 ms press** is ignored.
- **Double BOOT click:** toggles the theme in any mode. The inversion is not stored after
  reboot.
- **Auto-connect:** if no MAC is saved (or `SAVE_SENSOR 0`), after the scan the sketch waits
  another 30 seconds. Without a short press or hold, it connects to the first device in the
  list; a double click only toggles the theme and does not cancel auto-connect. It can take
  up to ~62 s from the start of the scan (2 s splash + 30 s scan + 30 s wait). If no sensor
  is found, scanning starts again.
- **Long BOOT hold (>1.5 s):** in the list, connects to an already found sensor, even while
  scanning if the list is not empty; an empty list restarts scanning, but auto-connect
  is still cancelled. On the main screen, while connecting or waiting for data, the hold
  forgets the saved sensor and starts scanning again. Auto-connect is armed again after such
  a restart.
- **Connecting:** the BLE connection is asynchronous, so the UI does not freeze. Instead of
  a "Connecting..." screen the main screen stays visible and the Bluetooth icon changes color.
- **Serial:** a short press prints `[BTN] short press: update` (in the list,
  `[BTN] short press: next sensor`), a double click prints `[BTN] double press: theme`,
  and a long hold prints `[BTN] long press`. You will also see `[BTN] auto-connect armed`,
  `[BLE] update ok` and `[BLE] update failed, retrying`.

### [EN] Serial and memory

When a new BLE packet arrives, the sketch prints it to Serial at 115200 at most once
every 3 s:

```
[BLE] len=5: 55 09 3C 86 0B | T=23.89 H=60 mV=2950 batt=90%
```

Format: temperature is a signed 2-byte value divided by 100; humidity is 1 byte;
sensor battery voltage is 2 bytes in millivolts.

On the main screen the tenths are produced by truncating the hundredths (`raw / 10`),
like on the stock thermometer: `23.89` → `23.8`. Serial keeps the exact value.

The whole screen is drawn in an **8-bit palette sprite**: 320×240 = **76.8 KB** instead of
153.6 KB for a regular 16-bit frame buffer — about **77 KB of internal RAM saved**. Only
four colors are used. If PSRAM is present, the sprite is placed there automatically
(`setPsram(psramFound())`); if not, it works fine from internal RAM. **PSRAM is optional.**

### [EN] Troubleshooting

| Problem | Fix |
|---|---|
| Blank screen | Check CS/DC/RST pins, try `TFT_ROTATION` 0..3 |
| Red/blue swapped | Set `TFT_RGB_ORDER true` |
| Colors look negative | Set `TFT_INVERT true` |
| Backlight stays dark | Toggle `TFT_BL_INVERTED` (currently `false`) or check the BLK pin |
| Button does nothing | GPIO0 must be connected to GND through the BOOT button |
| Bluetooth icon blinking | The last update failed: the sensor is out of range or switched off. Move closer to the sensor. A long hold anywhere except the list starts a new scan |

---

## License / Лицензия

MIT License. Copyright (c) 2026 Shurko-3. See `LICENSE`.

---

Код написан с помощью AI, в нём могут быть баги и ошибки. Используйте на свой страх и риск ))

Code written with the help of AI. It may contain bugs and errors. Use at your own risk ))

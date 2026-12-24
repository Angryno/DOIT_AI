# DOIT AI-01-Kit LCD (ESP32-C3 + JD9853 296×240 + VB6824) — Custom Open Firmware

**English** | **[Русский](#русский)**

---

## English

Open-source firmware build for the **DOIT AI-01-Kit LCD** voice assistant robot (based on **XiaoZhi AI**, **ESP32-C3**, **Jadard JD9853** 296×240 SPI display, and **VB6824** offline wake-word audio codec).

### Gallery

<p align="center">
  <img src="images/front_side.JPG" width="220" alt="Front Side" />
  <img src="images/robot-ui.JPG" width="220" alt="Display UI" />
  <img src="images/back_side.JPG" width="220" alt="Back Side" />
  <img src="images/robot-pcb.JPG" width="220" alt="Internal PCB" />
</p>

### Key Improvements in This Fork

* **Full JD9853 Display Support (`296×240`, landscape):** Reverse-engineered factory initialization registers, exact pinout (`DC = GPIO 0`, `CS = GPIO 11`, `BL = GPIO 5`), and hardware X-offset (`24 px`).
* **Rounded Bezel UI Calibration:** Status bar horizontal padding (`30 px`) adjusted so the Wi-Fi icon and battery indicator fit cleanly inside the rounded enclosure window.
* **Enhanced UI & Typography:** 1.5× scaled central emoji (`384` scale factor), `font_puhui_16_4` font, and automatic substitution of unsupported punctuation characters (`—`, `–`, `«`, `»`, `…`) so Cyrillic and Latin subtitles render without missing-glyph boxes.
* **Battery Percentage & Charging Icon:** Real-time battery percentage (`%`) displayed next to the battery icon with automatic charging indicator (`⚡`) via `GPIO 7` / `GPIO 4` ADC voltage divider.
* **Smooth Audio on Single-Core ESP32-C3:** Optimized LVGL refresh timer (`100 ms`) to eliminate audio stuttering during simultaneous speech synthesis and animation rendering.
* **Dual-Language Prebuilt Binaries:** Automated GitHub Actions workflow builds both **English (`EN`)** and **Chinese (`ZH`)** UI firmware images.
* **Full Unlock from Samewayai Cloud:** Replaces the locked factory firmware tied to the proprietary **Samewayai** backend with open **[XiaoZhi AI](https://xiaozhi.me)** support, custom self-hosted OTA servers, multilingual AI (Russian, English, Chinese, etc.), and **Home Assistant (MCP)** integration.

### Hardware Pinout (`doit-ai-01-kit-lcd`)

| Component | Signal | GPIO | Notes |
| :--- | :--- | :---: | :--- |
| **Display (JD9853)** | `MOSI` (SDA) | `GPIO 1` | SPI2 Host |
| **Display (JD9853)** | `CLK` (SCL) | `GPIO 3` | SPI2 Host (`40 MHz`) |
| **Display (JD9853)** | `CS` | `GPIO 11` | Chip Select |
| **Display (JD9853)** | `DC` | `GPIO 0` | Data / Command |
| **Display (JD9853)** | `RST` | `GPIO 2` | Hardware Reset |
| **Display (JD9853)** | `BL` | `GPIO 5` | PWM Backlight |
| **Audio Codec (VB6824)** | `TX` | `GPIO 21` | UART Audio / Wake-Word |
| **Audio Codec (VB6824)** | `RX` | `GPIO 20` | UART Audio / Wake-Word |
| **Buttons** | `BOOT / Action` | `GPIO 6` | Click: Chat / 3x: Reset Wi-Fi |
| **Buttons** | `Volume Up` | `GPIO 8` | Click: +10% / Hold: 100% |
| **Buttons** | `Volume Down` | `GPIO 9` | Click: -10% / Hold: Mute |
| **Power / Battery** | `ADC Divider` | `GPIO 7` (`GPIO 4`) | `ADC1_CH6` / `ADC1_CH4` |

### Quick Flash via Browser (No Tools Required)

1. Download the precompiled binary from the **[Releases](https://github.com)** page:
   * `merged-binary-EN.bin` — English UI & voice prompts *(recommended)*
   * `merged-binary-ZH.bin` — Chinese UI & voice prompts
2. Connect the robot to your computer via USB-C cable.
3. Open **[ESPHome Web](https://esphome.io)** in Google Chrome or Microsoft Edge.
4. Click **Connect**, select the serial port (`USB JTAG/serial debug unit`), click **Install**, choose the downloaded `.bin` file, and wait until flashing completes.

### Wi-Fi & Cloud Setup (`xiaozhi.me` / Home Assistant)

1. After rebooting, connect your phone or PC to the robot's Wi-Fi hotspot: **`Xiaozhi-CAED`**.
2. Open **`http://192.168.4.1`** in your browser, select your home Wi-Fi network, enter the password, and click **Connect** *(leave the OTA URL field empty)*.
3. Once connected, the screen will display a **6-digit activation code**.
4. Log in to **[xiaozhi.me](https://xiaozhi.me)**, click **Add Device**, enter the 6-digit code, select your preferred assistant language (English, Russian, Chinese, etc.), and optionally link **Home Assistant** via MCP.
5. **Voice Wake-Word:** Say *"Ni hao Xiaotu"* (`你好小兔`) or press the main button (`GPIO 6`) to start a conversation.

> **Note for Other Boards:** The hardware drivers (`esp_lcd_jd9853`) are isolated inside `main/boards/doit-ai-01-kit-lcd/`. Shared UI tweaks (`30 px` status bar padding and `1.5×` emoji scale) are located in `main/display/lcd_display.cc`.

---

## Русский

Открытая кастомная прошивка для голосового AI-робота **DOIT AI-01-Kit LCD** (на базе **XiaoZhi AI**, микроконтроллера **ESP32-C3**, SPI-дисплея **Jadard JD9853** 296×240 и аппаратного голосового кодека **VB6824**).

### Фотографии устройства

<p align="center">
  <img src="images/front_side.JPG" width="220" alt="Вид спереди" />
  <img src="images/robot-ui.JPG" width="220" alt="Интерфейс экрана" />
  <img src="images/back_side.JPG" width="220" alt="Вид сзади" />
  <img src="images/robot-pcb.JPG" width="220" alt="Плата внутри" />
</p>

### Что доработано в этой версии

* **Полная поддержка дисплея JD9853 (`296×240`, альбомная ориентация):** извлечены оригинальные заводские регистры инициализации матрицы, восстановлена точная распиновка (`DC = GPIO 0`, `CS = GPIO 11`, `BL = GPIO 5`) и аппаратный сдвиг экрана по X (`24 px`).
* **Адаптация под скруглённую рамку корпуса:** добавлены боковые отступы статус-бара (`30 px`), благодаря чему иконка Wi-Fi слева и индикатор батареи справа полностью видны и не перекрываются бортиками корпуса.
* **Крупный смайлик и чистая типографика:** центральный смайлик увеличен в **1.5 раза** (`384`), подключён полный шрифт `font_puhui_16_4` и добавлена автоматическая замена редких символов (`—`, `–`, `«`, `»`, `…`), чтобы русские и английские субтитры отображались без пустых квадратиков.
* **Процент заряда батареи и молния зарядки:** в правом верхнем углу отображаются точные проценты заряда (`%`) рядом с иконкой аккумулятора и символом зарядки (`⚡`) по данным АЦП (`GPIO 7` / `GPIO 4`).
* **Плавный звук без заиканий:** оптимизирован период обновления LVGL (`100 мс`), что полностью убирает заикания голоса на одноядерном ESP32-C3 при одновременной отрисовке анимации и субтитров.
* **Готовые сборки на двух языках:** GitHub Actions автоматически собирает прошивки с **английским (`EN`)** и **китайским (`ZH`)** интерфейсом экрана.
* **Полная отвязка от облака Samewayai:** Заменяет закрытую заводскую прошивку, привязанную к коммерческой платформе **Samewayai**, на открытую экосистему **[XiaoZhi AI](https://xiaozhi.me)** с поддержкой собственного сервера (OTA URL), русского языка и интеграцией с **Home Assistant (MCP)**.

### Распиновка платы (`doit-ai-01-kit-lcd`)

| Узел | Сигнал | Пин ESP32-C3 | Примечание |
| :--- | :--- | :---: | :--- |
| **Дисплей (JD9853)** | `MOSI` (SDA) | `GPIO 1` | Шина SPI2 |
| **Дисплей (JD9853)** | `CLK` (SCL) | `GPIO 3` | Шина SPI2 (`40 МГц`) |
| **Дисплей (JD9853)** | `CS` | `GPIO 11` | Выбор чипа |
| **Дисплей (JD9853)** | `DC` | `GPIO 0` | Данные / Команда |
| **Дисплей (JD9853)** | `RST` | `GPIO 2` | Аппаратный сброс |
| **Дисплей (JD9853)** | `BL` | `GPIO 5` | ШИМ-подсветка |
| **Аудиокодек (VB6824)** | `TX` | `GPIO 21` | UART аудио и активация голосом |
| **Аудиокодек (VB6824)** | `RX` | `GPIO 20` | UART аудио и активация голосом |
| **Кнопки** | `BOOT / Действие` | `GPIO 6` | Нажатие: диалог / 3×: сброс Wi-Fi |
| **Кнопки** | `Громкость +` | `GPIO 8` | Нажатие: +10% / Удержание: 100% |
| **Кнопки** | `Громкость -` | `GPIO 9` | Нажатие: -10% / Удержание: без звука |
| **Питание / Батарея** | `Делитель АЦП` | `GPIO 7` (`GPIO 4`) | `ADC1_CH6` / `ADC1_CH4` |

### Быстрая прошивка через браузер (без установки программ)

1. Скачайте готовый файл прошивки со страницы **[Releases](https://github.com)**:
   * `merged-binary-EN.bin` — интерфейс экрана и системные подсказки на английском *(рекомендуется)*
   * `merged-binary-ZH.bin` — интерфейс экрана на китайском
2. Подключите робота к компьютеру кабелем USB-C.
3. Откройте **[ESPHome Web](https://esphome.io)** в браузере Google Chrome или Microsoft Edge.
4. Нажмите **Connect**, выберите COM-порт устройства (`USB JTAG/serial debug unit`), нажмите **Install**, укажите скачанный `.bin` файл и дождитесь окончания прошивки.

### Подключение к Wi-Fi, `xiaozhi.me` и Home Assistant

1. После перезагрузки подключитесь с телефона или компьютера к Wi-Fi сети робота: **`Xiaozhi-CAED`**.
2. Откройте в браузере **`http://192.168.4.1`**, выберите свою домашнюю сеть Wi-Fi, введите пароль и нажмите **Connect** *(поле OTA URL оставьте пустым)*.
3. После подключения к сети на экране появится **6-значный код активации**.
4. Зайдите в личный кабинет **[xiaozhi.me](https://xiaozhi.me)**, нажмите **Добавить устройство**, введите 6-значный код, выберите **русский язык** общения и при необходимости подключите **Home Assistant** через раздел MCP.
5. **Голосовая активация:** скажите *«Ни хао Сяоту»* (`你好小兔`) или нажмите основную кнопку (`GPIO 6`), чтобы начать диалог.

> **Примечание для владельцев других плат:** драйвер дисплея (`esp_lcd_jd9853`) полностью изолирован в папке `main/boards/doit-ai-01-kit-lcd/`. Общие настройки интерфейса (отступы статус-бара `30 px` и масштаб смайлика `1.5×`) находятся в `main/display/lcd_display.cc`.
---

### Credits / Благодарности
* Based on **[XiaoZhi ESP32](https://github.com)** and **[SmartArduino/DOIT_AI](https://github.com)**.
* Hardware reverse-engineering, display calibration, UI & battery adaptation by **[@Angryno](https://github.com)** with AI assistance from **Google Gemini**.


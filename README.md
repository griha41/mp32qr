# mp32qr Version: 2.1

Lightweight, zero-bloat C++17 CLI utility to convert **NUX Mighty Plug Pro (MP-3)** and **Mighty Space** preset files (`.mppropatch` / `.mspropatch` / `.mspatch`) into crisp `512x512` PNG QR codes compatible with **MightyAmp** and **Mightier Amp** (Android / iOS).

## Features

- **Zero external QR/image libraries:** Built-in ISO/IEC 18004 QR encoder and PNG writer (only depends on `zlib`).
- **Smart PWD scanner:** Run `mp32qr` with no arguments to automatically scan the current directory (including subdirectories), list all found patches with indices, and convert a single file by index (`0`, `1`, ...) or everything at once (`all`).
- **CLI & Drag-and-Drop:** Pass file or folder paths directly via command line arguments (`mp32qr preset.mppropatch` / `mp32qr ./presets`) or drag-and-drop files/folders onto `mp32qr.exe` in Windows Explorer.
- **High-contrast `512x512` output:** Crisp scaling with a compact quiet zone for instant mobile camera scanning.
- **Cross-platform:** Native builds for GNU/Linux (with `/usr/bin` install/uninstall support) and Windows (full UTF-8/Cyrillic path support, automatic `zlib` fetch via CMake).

## Build & Install

### GNU/Linux
Requires `cmake`, `clang++` or `g++`, and `zlib1g-dev`:
```bash
chmod +x build.sh
./build.sh
```
The build script compiles and strips the binary, then prompts to install it directly into `/usr/bin/mp32qr`.

Manual CMake build & install:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
strip -s build/mp32qr
sudo cmake --install build                   # installs to /usr/bin/mp32qr
sudo cmake --build build --target uninstall  # removes from /usr/bin
```

### Windows
`zlib` is downloaded and statically linked automatically by CMake (no `git` required):
```bat
build.cmd
```
*(Or manually via Developer Command Prompt / MinGW using `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release -j`).*

## Usage

**1. Interactive PWD mode (run inside any folder with presets):**
```bash
mp32qr
```
Scans the current folder and subfolders, prints a numbered list (`0: Folder1/preset.mppropatch`, `1: ...`), and lets you:
- Enter a number (`0`, `1`, ...) to convert a single preset.
- Type `all` (`*`) to batch-convert the entire current directory into `qr_png/` (preserving the original subfolder structure to prevent filename collisions).
- Paste/drag-and-drop any external file or folder path.
- Type `q` / `exit` (or press `Ctrl+C`, plus a few colorful Russian farewell words — see `EXIT_COMMANDS` in `main()`) to quit.

**2. Direct CLI / Drag-and-Drop mode (one-shot):**
```bash
mp32qr MyPreset.mppropatch
mp32qr ./MyPresetsFolder
```
On Windows, simply drag and drop one or multiple `.mppropatch` / `.mspropatch` / `.mspatch` files or folders directly onto `mp32qr.exe`.

## Credits & License

- Payload format (`nux://MightyAmp:`) is based on [Tuntorius](https://github.com/tuntorius/mighty-patch-convert), running completely offline without a web server.
- Licensed under **GNU GPLv3** (see `LICENSE` or [Святой и богоспасаемый GPLv3](https://www.gnu.org/licenses/gpl-3.0.html)).
- **Disclaimer:** The author takes no responsibility for the use of this utility; you use it at your own risk. The source code is open-source, and any use or redistribution must credit and link back to [this original repository](https://github.com/griha41/mp32qr).

---

## По-русски

Лёгкая консольная утилита на C++17 для конвертации пресетов **NUX Mighty Plug Pro (MP-3)** и **Mighty Space** (`.mppropatch` / `.mspropatch` / `.mspatch`) в QR-коды `512x512` PNG для **MightyAmp** и **Mightier Amp** (Android / iOS).

### Фишки

- **Никаких сторонних QR/графических библиотек:** встроенный энкодер QR по стандарту ISO/IEC 18004 и генератор PNG (из зависимостей нужен только `zlib`).
- **Умный сканер текущей папки (`PWD`):** при запуске `mp32qr` без аргументов утилита сама рекурсивно сканирует текущую директорию и подпапки, выводит нумерованный список найденных пресетов и позволяет сконвертировать нужный по номеру (`0`, `1`, ...) или все разом (`all` / `все`).
- **Аргументы командной строки и Drag-and-Drop:** можно сразу передать путь к файлу или папке (`mp32qr preset.mppropatch`, `mp32qr ./presets`) или просто перетащить файлы/папки мышкой прямо на `mp32qr.exe` в Windows.
- **Высококонтрастные QR `512x512`:** чёткий рендер без мыла с компактной рамкой для мгновенного считывания камерой смартфона.
- **Кроссплатформенность:** GNU/Linux (с установкой и удалением в `/usr/bin`) и Windows (полная поддержка кириллицы в путях и автозагрузка `zlib` силами CMake без установленного Git).

### Сборка и установка

#### GNU/Linux
Необходимы `cmake`, `clang++` или `g++`, `zlib1g-dev`:
```bash
chmod +x build.sh
./build.sh
```
Скрипт соберёт бинарник, вырежет отладочные символы (`strip -s`) и предложит установить утилиту в `/usr/bin/mp32qr`.

Ручная сборка и установка через CMake:
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
strip -s build/mp32qr
sudo cmake --install build                   # установка в /usr/bin/mp32qr
sudo cmake --build build --target uninstall  # чистое удаление из /usr/bin
```

#### Windows
`zlib` скачивается и вшивается статически средствами самого CMake (установленный `git` не требуется):
```bat
build.cmd
```
*(Либо вручную через Developer Command Prompt / MinGW: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release -j`).*

### Использование

**1. Интерактивный режим в папке с пресетами:**
```bash
mp32qr
```
Утилита сама просканирует текущую директорию и подпапки, выведет список (`0: Folder1\preset.mppropatch`, `1: ...`) и предложит:
- Ввести номер (`0`, `1`, ...) для конвертации одного конкретного пресета.
- Ввести `all` или `все` для пакетной конвертации всей папки в `qr_png/` (с сохранением исходной структуры подпапок во избежание перезаписи одноимённых файлов).
- Вставить или перетащить в терминал путь к любому другому файлу или папке.
- Для выхода ввести `q` / `exit` (или нажать `Ctrl+C`, а также использовать пару добрых русских слов — см. `EXIT_COMMANDS` в `main()`).

**2. Быстрый запуск с аргументами / Drag-and-Drop:**
```bash
mp32qr MyPreset.mppropatch
mp32qr ./MyPresetsFolder
```
На Windows достаточно перетащить один или несколько файлов/папок мышкой прямо на иконку `mp32qr.exe`.

### Благодарности и лицензия

- Формат payload (`nux://MightyAmp:`) основан на коде [Tuntorius](https://github.com/tuntorius/mighty-patch-convert), но работает полностью локально без веб-сервера.
- Лицензия утилиты — **GNU GPLv3** (ознакомьтесь с файлом `LICENSE` или [Святой и богоспасаемый GPLv3](https://gnu.org)).
- **Отказ от ответственности:** разработчик не несёт ответственности за использование данной утилиты, вы применяете её на свой страх и риск. Исходный код открыт; при его использовании или распространении необходимо указывать ссылку на [данный репозиторий-первоисточник](https://github.com/griha41/mp32qr).

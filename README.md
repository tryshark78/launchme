![GAME STATION](docs/branding/readme-banner.svg)

# GAME STATION · 0.1.1

**[Скачать для Windows x64](https://github.com/tryshark78/launchme/releases/latest)**　/　[Что нового](changelog/gs-0.1.1.md)　/　[Профили](docs/LOCAL_PLAYERS.md)　/　[Звуковые паки](#sound-packs)　/　[Сборка](#building)

Одна библиотека для ПК и телевизора. Выберите профиль, пролистайте игры с геймпада и задержитесь на плитке на две секунды, чтобы увидеть фон и услышать музыку игры.

![Выбор профиля в GAME STATION](docs/screenshots/gs-welcome.png)

## PSfive

**Полностью нативная поддержка темы PS5 (PSfive)** на Windows. Лента игр, экран профилей, эффекты фона и меню отрисовываются на C++20 с помощью Win32, Direct2D и DirectWrite. Для темы не нужен браузер. Wallpaper Engine подключается по желанию.

| Редактор профиля | Экранная клавиатура |
| --- | --- |
| ![Имя и аватар](docs/screenshots/gs-edit-profile.png) | ![Ввод с геймпада](docs/screenshots/gs-player-keyboard.png) |

### Первые пять минут

1. Распакуйте весь архив `launchme-0.1.1-win64.zip` в доступную для записи папку. Запустите `launchme.exe`.
2. Выберите «Добавить». Нажмите A в поле имени, введите ник и подтвердите кнопкой «Готово». Выберите аватар и сохраните профиль.
3. Откройте настройки интерфейса в ТВ-режиме и выберите PSfive. В разделе «Интеграции» укажите папки Eden, DS4Windows, BetterJoy и Wallpaper Engine, если пользуетесь ими.
4. В ряду «Недавние» выберите ракету «Обзор» и нажмите вниз, чтобы перейти к карточкам. Рядом с ней находится «Магазин». Пока это заглушка.
5. В «Звук → Музыка игр» включите музыку при выборе игры. Очистка кэша удаляет автоматически скачанные треки. Личные файлы и музыка, выбранная вручную, сохраняются.

### Настройки с геймпада

Внутри раздела прокручивайте один список. Небольшие заголовки отделяют группы параметров. **LB/RB** или **PgUp/PgDn** переходят между группами. На плитках аудиоустройств эти кнопки регулируют громкость, а в редакторе рядов меняют порядок.

Нажмите **Y** для быстрого доступа к обоям, макету, звуку, геймпадам, очистке кэша и обновлениям. Чтобы искать по названию, нажмите **A** в строке поиска или ещё раз **Y**. На клавиатуре работают **F3** и **Ctrl+F**. Выбор результата открывает нужное место в списке.

<details>
<summary>Посмотреть настройки PSfive</summary>

![Разделы настроек в ТВ-режиме](docs/screenshots/gs-station-settings.png)

![Настройки фона с заголовками подразделов](docs/screenshots/gs-background-settings.png)

</details>

### Обновления

Начиная с 0.1.0 лаунчер проверяет релизы [tryshark78/launchme](https://github.com/tryshark78/launchme/releases). В разделе «Система» можно запустить проверку вручную. Перед установкой сверяется SHA-256 архива.

**Переход с 0.9.21 и более ранних сборок.** Нумерация GAME STATION начата заново. Один раз установите архив вручную в новую папку. Профили и настройки в `%LOCALAPPDATA%\Launchme` сохраняются. Перед переходом сделайте их резервную копию.

## English

GAME STATION is a community fork of [uxandai/launchme](https://github.com/uxandai/launchme). It brings a native PSfive TV interface and a desktop library to Windows 10/11. Version 0.1.0 starts a new release series. Install it manually once to switch to this repository’s update channel.

## Features

- **Two faces**: TV mode for a pad (Mist, XMB, Flix, Metro, PSfive, Snitch and Glassy layouts, a glass bottom bar,
  an in-game overlay) and a desktop window (sidebar, game pane, Glass or Classic style, dark themes).
- **Looks**: ready-made Steam-ish, Xbox-ish, PS5-ish, PS3-ish and Switch-ish looks, your own saved looks, a CRT
  filter, wallpapers and custom interface sound sets (WAV, MP3 or FLAC).
- **One library for every store**: Steam, GOG, Epic, EA, Battle.net, Ubisoft, Amazon, Xbox / Game Pass, itch.io,
  Prism Launcher, a Gacha catalog (HoYoPlay, Kuro, Yostar, Gryphline and more, 22 titles), DRM-free folders and your
  own programs; one tile per game across stores and emulators.
- **Emulation**: EmuDeck / ES-DE ROM folders, about 30 systems, emulators found or picked per game (xbased for
  original Xbox CHD images), BIOS checks.
- **Library** offers Grid, List, Cinematic, Detailed and Coverflow views with variants, filters, smart collections
  and Steam collections. Choose where platforms and collections appear, arrange their tiles, set backgrounds
  and pick collection logos. Restore hidden items in **Settings → Library → Platform and collection visibility**.
- **Game properties**: metadata (descriptions translated into your language, optional), artwork from SteamGridDB
  and others, launch options, scripts, mods (ReShade, RenoDX, OptiScaler, DLSS), saves (Ludusavi), its own soundtrack.
- **Details**: playtime, achievements (Steam, GOG, Epic, RetroAchievements), HowLongToBeat, PCGamingWiki badges.
- **Extras**: built-in **Soundtrack Player** (YouTube OST streaming via `yt-dlp` + offline Steam OSTs, 20-band visualizer, TV mini-player & desktop bar), downloads, install queue and game updates (Epic, GOG, Amazon, Xbox), screenshots, Notification Center, widgets, Glance news, an AI companion
  (Gemini, DeepSeek, Claude, Grok or Ollama), Sunshine / Apollo sync, Steam account switching, plugins
  ([SDK](docs/plugins/README.md)), Aurelia for Steam games without the Steam client ([guide](docs/AURELIA.md)).
- **Light on the PC**: almost no drawing while a game runs; updates itself.

## Controls

| Action | Keyboard or mouse | Controller |
| --- | --- | --- |
| Open a platform or collection menu in TV mode | Right-click or hold Enter | Y or hold A |
| Open a platform or collection menu on the desktop | Right-click the sidebar entry | — |
| Reorder a TV tile after selecting *Move* | ← / →, Enter to save, Esc to cancel | Left / Right, A to save, B to cancel |
| Go back from the first option on a nested settings page | ↑ then Enter, or Esc | Up then A, or B |
| Clear recent TV searches | Select *Clear search history* and confirm with Enter | Select and confirm with A |
| Soundtrack Player playback | Space (play/pause), PgUp / PgDn (prev/next track), Ctrl+F (search) | X (play/pause), LB / RB (prev/next), Y (search) |

## Sound packs

Каталог паков готовится. Пока можно импортировать собственную папку со звуками.

Распакуйте архив и откройте **Настройки → Звук → Звуки интерфейса → Импортировать пак**.
Выберите папку с файлом `focus.wav`. Лаунчер скопирует звуки в профиль и сразу выберет пак.
Название папки станет названием пака. Для повторного импорта используйте новое имя.

Extract the pack and select its folder under **Settings → Sound → Interface sounds → Import sound pack**.
The folder name becomes the set name. The importer accepts WAV, MP3 and FLAC for every entry.

| File | Назначение | Purpose |
| --- | --- | --- |
| `focus.wav` | Навигация, обязательный файл | Navigation, required |
| `open.wav` | Открытие меню | Open menu |
| `back.wav` | Назад | Back |
| `start.wav` | Запуск игры | Start game |
| `notification.wav` | Уведомления | Notifications |
| `background.mp3` | Фоновая музыка меню | Menu music |

Музыка меню звучит в ТВ-режиме. Если включена музыка игр, она имеет приоритет.
Паки можно переключать в том же разделе. Оригинальные звуки PlayStation в релиз не входят.

## Download

Download the portable Windows x64 ZIP from [Releases](https://github.com/tryshark78/launchme/releases/latest).
Extract the whole folder and start `launchme.exe`. Keep the assets and plugin packages beside the executable.
Settings, keys and caches live in `%LOCALAPPDATA%\Launchme`
(Linux: `~/.local/share/launchme`; any folder with `LAUNCHME_CONFIG_DIR`).

## API keys (optional, free)

Nothing is needed to start; paste keys in **Settings → Media & data → Service keys** (or set the variable).

| Service | Key | For |
| --- | --- | --- |
| [SteamGridDB](https://www.steamgriddb.com) (recommended) | Preferences → API | artwork |
| [Steam Web API](https://steamcommunity.com/dev/apikey) | any domain, e.g. `localhost` | friends, uninstalled games, achievements |
| [RAWG](https://rawg.io/apidocs) | *Get API key* | ratings and metadata outside Steam |
| [ScreenScraper](https://www.screenscraper.fr) | account + developer credentials | emulated games |
| [TheGamesDB](https://forums.thegamesdb.net) | public key from the forum | more artwork |
| [DeepL](https://www.deepl.com/pro-api) | API Free | translated game descriptions |

The AI companion needs a model: a free [Gemini key](https://aistudio.google.com/apikey) (**Settings → Assistant**),
DeepSeek, Claude, Grok or a local Ollama. For DeepSeek, select **Settings → Assistant → AI model → DeepSeek**,
choose Flash (default) or V4 Pro, then enter your [DeepSeek key](https://platform.deepseek.com/api_keys)
or set `DEEPSEEK_API_KEY`. Use **Test connection** to check the selected model.
Her pictures and her memory model (about 90 MB) are not in the download:
**Settings → Assistant → Download required files** fetches them from GitHub, and offers updates. All keys are stored encrypted for your Windows user (DPAPI; AES-GCM on Linux).
A key can also come from an environment variable (e.g. `STEAMGRIDDB_API_KEY`), or from a one-line text file
such as `%LOCALAPPDATA%\Launchme\steamgriddb_api_key.txt`, which GAME STATION encrypts in place the first time it reads it.

## Building

Windows 10/11 x64, Visual Studio 2026 with the C++ workload, Git and network on the first configure.

```powershell
.\tools\build.ps1          # Release, runtime in build\vs
.\tools\build.ps1 -Test    # also runs every test
```

Installer: `tools\build-installer.ps1` (Inno Setup 6.6+). Code layout and conventions: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

### Linux (highly experimental, WIP)

The Linux build uses SDL3 and Impeller (Vulkan/OpenGL) and supports Steam (native and Flatpak), Heroic, Lutris and Prism.
The AppImage includes HowLongToBeat and Achievements. Windows games run through
[umu-launcher, Proton or Wine](docs/LINUX_WINE.md). See the [Linux port notes](docs/linux-port.md) for limitations.

```sh
tools/linux/build-impeller.sh   # once
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build/linux
./build/linux/launchme
```

## License

Copyright © 2026 uxandai. [GNU GPL v3 or later](LICENSE) (releases up to 0.3.2: MIT). Third-party notices ship in
`plugin-packages/licenses/` and `assets/companion-embeddings/`; studio logos from HVR88's
[Monochrome Gaming Logos](https://github.com/HVR88/Monochrome-Gaming-Logos), case fronts from Twicethedad's
[Game Cases](https://github.com/Twicethedad/Game-Cases) (MIT). GAME STATION is not affiliated with any store or console
vendor and does not bundle ROMs, BIOS files, emulators, or copyrighted console startup videos (bring your own).
Trademarks belong to their owners. Parts of the PSfive rendering are adapted from
[PS5-GameLauncher](https://github.com/arisqz/PS5-GameLauncher) by Aris (AGPL-3.0-only); see `res/PS5-GameLauncher-NOTICE.txt`.

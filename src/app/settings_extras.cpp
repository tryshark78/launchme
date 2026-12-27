// Settings added in 0.4.9, kept apart from settings.cpp's long chains (MSVC's nesting limit):
// the artwork sources of "Zmień grafikę", the wallpaper, the home's special tiles, PSfive's
// details, the large game menu and Metro's light theme.
#include "launcher.hpp"
#include "integration_folders.hpp"
#include "../store/music_cleanup.hpp"
#include "../library/steam.hpp"
#include "../platform/file_dialog.hpp"
#include "../artwork/wallpaper_sources.hpp"
#include "../ui/quick_menu.hpp"
#include "../artwork/artwork_sources.hpp"
#include "../artwork/image_compact.hpp"
#include "../library/emulation_intros.hpp"
#include "../platform/sound_packs.hpp"

using namespace settings_ui;

static std::filesystem::path findEngine(const std::vector<std::filesystem::path>& libraries) {
    for (const auto& lib : libraries) {
        auto candidate = lib / L"steamapps/common/wallpaper_engine/wallpaper64.exe";
        std::error_code ec;
        if (std::filesystem::is_regular_file(candidate, ec)) return candidate.make_preferred();
    }
    return {};
}

// A switch of these settings; false: not one of them.
bool Launcher::settingsExtraToggle(const Row& row) {
    if (row.id == Id::wallpaper_menu_music) {
        settings_.wallpaper_menu_music = !settings_.wallpaper_menu_music;
        settingsChanged();
        audio_.context();
        return true;
    }
    if (row.id == Id::engine_enabled) { settings_.engine_enabled = !settings_.engine_enabled; applyWallpaper(); settingsChanged(); buildSettingsRows(); return true; }
    if (gameModsSettingsToggle(row)) return true; // Uruchamianie → Mody gier (game_mods.cpp).
    if (studioSettingsToggle(row)) return true; // Wydawcy, Developerzy, the Steam rows, the tab icons (studio_libraries.cpp).
    if (row.id == Id::artwork_source) {
        if (row.key.empty()) return true;
        if (!settings_.artwork_sources_off.erase(row.key)) settings_.artwork_sources_off.insert(row.key);
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::wallpaper_snitch || row.id == Id::wallpaper_menus || row.id == Id::wallpaper_artwork || row.id == Id::wallpaper_tiles) {
        auto& flag = row.id == Id::wallpaper_snitch ? settings_.wallpaper_snitch : row.id == Id::wallpaper_menus ? settings_.wallpaper_menus :
                     row.id == Id::wallpaper_artwork ? settings_.wallpaper_artwork : settings_.wallpaper_tiles;
        flag = !flag;
        settingsChanged(); audio_.context(); // Visual only: the renderer reads the places.
        return true;
    }
    if (row.id == Id::hud_pin) { // Shown or hidden on the game's screen (src/app/game_overlay.cpp).
        toggleHudPin(row.key);
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::fps_graph || row.id == Id::fps_frametime || row.id == Id::fps_frametime_spike ||
        row.id == Id::fps_limiter || row.id == Id::fps_limit_precise || row.id == Id::fps_badges ||
        row.id == Id::hud_label_colors || row.id == Id::hud_enabled) {
        auto& flag = row.id == Id::fps_graph ? settings_.fps_graph :
                     row.id == Id::fps_frametime ? settings_.fps_frametime :
                     row.id == Id::fps_frametime_spike ? settings_.fps_frametime_spike :
                     row.id == Id::fps_limiter ? settings_.fps_limiter :
                     row.id == Id::fps_badges ? settings_.fps_badges : row.id == Id::hud_label_colors ? settings_.hud_label_colors :
                     row.id == Id::hud_enabled ? settings_.hud_enabled : settings_.fps_limit_precise;
        flag = !flag;
        next_hud_at_ = 0;
        settingsChanged(); audio_.context(); // The limiter's rows appear and go; the monitor follows the switch.
        return true;
    }
    if (row.id == Id::add_game_tile) {
        settings_.add_game_tile = !settings_.add_game_tile;
        settingsChanged(true); audio_.context(); // The first row changes.
        return true;
    }
    if (row.id == Id::screenshots_tile) {
        settings_.screenshots_tile = !settings_.screenshots_tile;
        settingsChanged(true); audio_.context();
        return true;
    }
    if (row.id == Id::screenshots_bar) {
        settings_.screenshots_bar = !settings_.screenshots_bar;
        if (settings_.screenshots_bar) settings_.quick_bar_mask |= quick_menu::bar_item::screenshots;
        else settings_.quick_bar_mask &= ~quick_menu::bar_item::screenshots;
        quick_selected_ = std::clamp(quick_selected_, 0, quick_menu::count(quick_menu::store_slots, false, settings_.screenshots_bar, quickBarMask()) - 1);
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::music_tile) {
        settings_.music_tile = !settings_.music_tile;
        settingsChanged(true); audio_.context();
        return true;
    }
    if (row.id == Id::music_bar) {
        settings_.music_bar = !settings_.music_bar;
        if (settings_.music_bar) settings_.quick_bar_mask |= quick_menu::bar_item::music;
        else settings_.quick_bar_mask &= ~quick_menu::bar_item::music;
        quick_selected_ = std::clamp(quick_selected_, 0, quick_menu::count(quick_menu::store_slots, false, settings_.screenshots_bar, quickBarMask()) - 1);
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::music_mute_on_game || row.id == Id::music_resume_tv || row.id == Id::music_resume_desktop) {
        auto& flag = row.id == Id::music_mute_on_game ? settings_.music_mute_on_game :
                     row.id == Id::music_resume_tv ? settings_.music_resume_tv : settings_.music_resume_desktop;
        flag = !flag;
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::quick_bar_store || row.id == Id::quick_bar_downloads || row.id == Id::quick_bar_controllers ||
        row.id == Id::quick_bar_audio || row.id == Id::quick_bar_widgets) {
        const uint32_t bit = row.id == Id::quick_bar_store ? quick_menu::bar_item::store :
                             row.id == Id::quick_bar_downloads ? quick_menu::bar_item::downloads :
                             row.id == Id::quick_bar_controllers ? quick_menu::bar_item::controllers :
                             row.id == Id::quick_bar_audio ? quick_menu::bar_item::audio : quick_menu::bar_item::widgets;
        settings_.quick_bar_mask ^= bit;
        quick_selected_ = std::clamp(quick_selected_, 0, quick_menu::count(quick_menu::store_slots, false, settings_.screenshots_bar, quickBarMask()) - 1);
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::screenshots_steam || row.id == Id::screenshots_outside_games) {
        auto& flag = row.id == Id::screenshots_steam ? settings_.screenshots_steam : settings_.screenshots_outside_games;
        flag = !flag;
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::trailer_sound) {
        settings_.trailer_sound = !settings_.trailer_sound;
        stopVideo();
        video_key_.clear();
        tickGameMusic();
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::identify_in_background) {
        settings_.identify_in_background = !settings_.identify_in_background;
        if (settings_.identify_in_background) identifyStoreGames(); // Now, not only at the next start.
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::translate_descriptions) {
        settings_.translate_descriptions = !settings_.translate_descriptions;
        descriptionTranslationReset();
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::game_music) {
        settings_.game_music = !settings_.game_music;
        if (settings_.game_music) {
            audio_.suppressMusic(true);
            audio_.setGameMusicLevel(settings_.game_music_volume);
            if (runtime_started_ && !game_music_resolve_ && gameMusicYtDlpProgram().empty() && !ytdlp_busy_)
                installGameMusicYtDlp(true);
            prefetchGameMusic(true);
        } else {
            cancelGameMusicPrefetch();
            stopGameMusic(false);
            game_music_key_.clear();
            audio_.suppressMusic(false);
        }
        tickGameMusic();
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::game_music_normalize) {
        settings_.game_music_normalize = !settings_.game_music_normalize;
        // The track playing now loads again, at its new level.
        if (game_music_key_.size() && !music_preview_) { stopGameMusic(false); tickGameMusic(); }
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::psfive_details) {
        settings_.psfive_details = !settings_.psfive_details;
        psfiveCloseDetails(false);
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::metro_light || row.id == Id::menu_dialog || row.id == Id::snitch_colour_icons ||
        row.id == Id::glassy_large_tiles || row.id == Id::glassy_title || row.id == Id::glassy_list_meta ||
        row.id == Id::glassy_visualizer || row.id == Id::glassy_video || row.id == Id::glassy_clock ||
        row.id == Id::qe_categories || row.id == Id::retro_pixel_art) {
        auto& flag = row.id == Id::metro_light ? settings_.metro_light :
                     row.id == Id::retro_pixel_art ? settings_.retro_pixel_art :
                     row.id == Id::snitch_colour_icons ? settings_.snitch_colour_icons :
                     row.id == Id::glassy_large_tiles ? settings_.glassy_large_tiles :
                     row.id == Id::glassy_title ? settings_.glassy_title :
                     row.id == Id::glassy_list_meta ? settings_.glassy_list_meta :
                     row.id == Id::glassy_visualizer ? settings_.glassy_visualizer :
                     row.id == Id::glassy_video ? settings_.glassy_video :
                     row.id == Id::glassy_clock ? settings_.glassy_clock :
                     row.id == Id::qe_categories ? settings_.qe_categories : settings_.menu_dialog;
        flag = !flag;
        if (row.id == Id::glassy_video && !settings_.glassy_video && glassyActive()) stopVideo();
        settingsChanged(); audio_.context(); // Visual only.
        return true;
    }
    if (row.id == Id::boot_video_random || row.id == Id::emulation_launch_intro || row.id == Id::exit_animation || row.id == Id::wallpaper_upscale) {
        auto& flag = row.id == Id::boot_video_random ? settings_.boot_video_random :
                     row.id == Id::emulation_launch_intro ? settings_.emulation_launch_intro :
                     row.id == Id::wallpaper_upscale ? settings_.wallpaper_upscale : settings_.exit_animation;
        flag = !flag;
        settingsChanged(); audio_.context();
        return true;
    }
    if (row.id == Id::backgrounds_4k) {
        settings_.backgrounds_4k = !settings_.backgrounds_4k;
        setBackgrounds4k(settings_.backgrounds_4k);
        if (settings_.backgrounds_4k) {
            const auto alive = alive_;
            const auto hwnd = hwnd_;
            work_.start([alive, hwnd] {
                SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
                const auto removed = releaseSub4kBackgrounds(userConfigDirectory(), [&] { return alive->load(); });
                SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_END);
                if (!alive->load() || !removed) return;
                auto message = std::make_unique<RemoteMessage>();
                message->run = [](Launcher& app) {
                    for (const auto& game : app.grouped_library_) app.invalidateArtwork(game, CoverMessage::Kind::hero);
                    app.requestVisibleArt();
                };
                if (PostMessageW(hwnd, remote_message, 0, reinterpret_cast<LPARAM>(message.get()))) message.release();
            });
        }
        settingsChanged(); audio_.context();
        return true;
    }
    return false;
}

// A choice picked from these rows' lists; false: not one of them.
bool Launcher::settingsExtraChoose(const Row& row) {
    if (row.id == Id::engine_library) {
        settings_state_.editing = false;
        const std::filesystem::path project = row.choices[settings_state_.choice].key;
        auto exe = settings_.engine_exe;
        std::error_code ec;
        if (exe.filename() != L"wallpaper64.exe" || !std::filesystem::is_regular_file(exe, ec))
            exe = findEngine(steamLibraryFolders(findSteamRoot()));
        bool video = false;
        if (exe.empty() || wallpaper_sources::projectMedia(project, video).empty()) {
            showNotification(NotificationKind::error, L"Wallpaper Engine", tr(L"Compatible file not found"));
            return true;
        }
        settings_.engine_exe = exe;
        settings_.engine_project = project;
        settings_.engine_enabled = true;
        applyWallpaper();
        settingsChanged();
        buildSettingsRows();
        return true;
    }
    if (emulationSettingsChoose(row)) return true; // Gry emulowane (emulation_library.cpp).
    if (gameModsSettingsChoose(row)) return true;  // Uruchamianie → Mody gier (game_mods.cpp).
    if (readyLookChoose(row)) return true;         // Interfejs → Gotowy wygląd (theme_looks.cpp).
    if (row.id == Id::retro_theme) {
        settings_.retro_theme = std::clamp(settings_state_.choice, 0, static_cast<int>(settings_ui::retro_themes.size()) - 1);
        settings_state_.editing = false;
        settingsChanged();
        return true;
    }
    if (row.id == Id::glassy_tint) {
        settings_.glassy_tint = static_cast<AppSettings::GlassyTint>(std::clamp(settings_state_.choice, 0, 2));
        settings_state_.editing = false;
        settingsChanged();
        return true;
    }
    if (row.id == Id::boot_video_fill) {
        settings_.boot_video_fill = settings_state_.choice != 0;
        settings_state_.editing = false;
        settingsChanged();
        return true;
    }
    if (row.id == Id::studio_min_games) { // Najmniej gier of a studio (studio_libraries.cpp).
        settings_.studio_min_games = studio_min_counts[static_cast<size_t>(std::clamp(settings_state_.choice, 0, static_cast<int>(studio_min_counts.size()) - 1))];
        settings_state_.editing = false;
        settingsChanged(true); // The shelves again: their studios with it.
        return true;
    }
    if (row.id == Id::hud_layout || row.id == Id::cpu_temp_source) {
        auto& value = row.id == Id::hud_layout ? settings_.hud_layout : settings_.cpu_temp_source;
        value = std::clamp(settings_state_.choice, 0, 1);
        if (row.id == Id::cpu_temp_source) afterburner_cpu_->store(value == 0);
        settings_state_.editing = false;
        settingsChanged();
        return true;
    }
    if (row.id == Id::fps_limit_mode) {
        settings_.fps_limit_mode = std::clamp(settings_state_.choice, 0, 1);
        settings_state_.editing = false;
        settingsChanged();
        return true;
    }
    if (row.id == Id::fps_limit || row.id == Id::fps_game_limit) { // The limiter's limits (src/platform/frame_limiter.hpp).
        const int limit = _wtoi(row.choices[static_cast<size_t>(settings_state_.choice)].label.c_str()); // "60 FPS"; "Bez limitu" reads 0.
        if (row.id == Id::fps_limit) settings_.fps_limit = limit;
        else if (settings_state_.choice == 0) settings_.fps_game_limits.erase(row.key); // "Jak globalny".
        else settings_.fps_game_limits[row.key] = limit;
        settings_state_.editing = false;
        settingsChanged();
        return true;
    }
    if (row.id == Id::screenshots_jpeg) {
        settings_.screenshots_jpeg = settings_state_.choice != 0;
        settings_state_.editing = false;
        settingsChanged();
        return true;
    }
    if (row.id == Id::screenshot_key) {
        settings_.screenshot_key = static_cast<AppSettings::ScreenshotKey>(
            std::clamp(settings_state_.choice, 0, static_cast<int>(screenshot_keys.size()) - 1));
        settings_.screenshot_custom_vk = 0;
        settings_.screenshot_custom_mods = 0;
        settings_state_.editing = false;
        configureScreenshotHotkey();
        settingsChanged();
        return true;
    }
    if (row.id == Id::screenshot_pad) {
        settings_.screenshot_pad = static_cast<AppSettings::ScreenshotPad>(
            std::clamp(settings_state_.choice, 0, static_cast<int>(screenshot_pads.size()) - 1));
        settings_.screenshot_custom_pad = 0;
        settings_.screenshot_custom_pad_lt = false;
        settings_state_.editing = false;
        configureScreenshotHotkey();
        settingsChanged();
        return true;
    }
    if (row.id != Id::home_tiles) return false;
    settings_.home_tiles = static_cast<AppSettings::HomeTiles>(std::clamp(settings_state_.choice, 0, static_cast<int>(home_tile_places.size()) - 1));
    settings_state_.editing = false;
    settingsChanged(true); // Every layout's first row is built again.
    return true;
}

// The action rows: the wallpaper picker and "Bez tapety"; false: not one of them.
bool Launcher::settingsExtraActivate(const Row& row) {
#ifdef _WIN32
    for (const auto& program : integration_folders::programs) {
        if (row.id != program.id) continue;
        const auto apply = [this, program](const std::filesystem::path& folder) {
            if (!settingsOpen() || folder.empty()) return;
            const auto exe = folder / program.executable;
            std::error_code ec;
            if (!folder.is_absolute() || !std::filesystem::is_regular_file(exe, ec)) {
                showNotification(NotificationKind::error, program.name,
                                 std::wstring(tr(L"Nie znaleziono pliku")) + L": " + program.executable);
                return;
            }
            if (program.id == Id::eden_folder) {
                settings_.emulator_overrides["eden"].program = exe;
                startRomScan();
            } else if (program.id == Id::engine_folder) {
                settings_.engine_exe = exe;
                engine_projects_.clear();
                applyWallpaper();
            } else {
                (program.id == Id::ds4_folder ? settings_.ds4_folder : settings_.betterjoy_folder) = folder;
                syncPadHelpers();
            }
            settingsChanged();
            audio_.context();
        };
        file_browser::Request request;
        request.mode = file_browser::Mode::folder;
        request.title = std::wstring(tr(L"Wybierz folder")) + L" · " + program.executable;
        request.initial = program.folder(settings_);
        std::error_code ec;
        if (!std::filesystem::is_directory(request.initial, ec)) request.initial.clear();
        request.native = [this, initial = request.initial, title = request.title] {
            return pickPath(hwnd_, true, title, {}, {}, false, initial);
        };
        if (pick_path_) apply(pick_path_(hwnd_, true, request.initial));
        else openFileBrowser(std::move(request), apply);
        return true;
    }
#endif
    if (emulationSettingsActivate(row)) return true; // Folder ROM-ów (emulation_library.cpp).
    if (gameModsSettingsActivate(row)) return true;  // Uruchamianie → Mody gier: Pobrane mody (game_mods.cpp).
    // Biblioteka → Co pokazywać → Wykluczone gry (collections.cpp): back to the library, one or all.
    if (row.id == Id::excluded_games) { openSettingsPage(Page::excluded_games); return true; }
    if (row.id == Id::excluded_game || row.id == Id::excluded_restore_all) {
        if (row.id == Id::excluded_game) restoreExcludedGame(row.key);
        else if (!library_state_.excluded_games.empty()) {
            library_state_.excluded_games.clear();
            library_state_dirty_ = true; saveLibraryPreferences();
            refreshRecentGames(); audio_.context();
        }
        if (library_state_.excluded_games.empty() && settings_state_.at(Page::excluded_games)) closeSettingsPage();
        else buildSettingsRows();
        return true;
    }
    if (row.id == Id::theme_studio) { // Interfejs → Dostosuj wygląd; in the desktop window: switch straight into Tryb TV with ThemeStudio open.
        if (desktop_mode_) {
            setDesktopMode(false);
            themeStudio(true);
        } else themeStudio(true);
        return true;
    }
    if (row.id == Id::overlay_studio) { // Kontrolery → Wygląd nakładki: the studio on its Nakładka tab, back here after.
        if (desktop_mode_) setDesktopMode(false);
        themeStudio(true);
        if (themeStudioOpen()) {
            theme_.back_category = settings_state_.category; theme_.back_row = Id::overlay_studio;
            themeSetTab(static_cast<int>(theme_ui::Tab::overlay));
        }
        return true;
    }
    if (row.id == Id::engine_library && !settings_state_.editing) {
        // Refresh on opening, never while dragging a slider or searching settings.
        const auto libraries = steamLibraryFolders(findSteamRoot());
        auto projects = wallpaper_sources::installedProjects(libraries, settings_.engine_exe);
        engine_projects_.clear();
        for (auto& item : projects.assets)
            engine_projects_.push_back({std::move(item.title), 0, false, std::move(item.url), std::move(item.thumbnail)});
        buildSettingsRows();
        if (engine_projects_.empty()) {
            showNotification(NotificationKind::error, L"Wallpaper Engine", tr(L"No installed wallpapers found"));
            return true;
        }
        settings_state_.choice = settings_rows_[settings_state_.row()].choice;
        settings_state_.editing = true;
        audio_.context();
        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    }
    if (row.id == Id::engine_find || row.id == Id::engine_project || row.id == Id::engine_exe) {
        std::filesystem::path path;
        const bool project = row.id == Id::engine_project;
        if (row.id == Id::engine_find) {
            path = findEngine(steamLibraryFolders(findSteamRoot()));
        } else {
            path = pickPath(hwnd_, false, project ? L"project.json" : L"wallpaper64.exe",
                            {project ? L".json" : L".exe"}, project ? L"project.json" : L"wallpaper64.exe", false,
                            project ? settings_.engine_project : settings_.engine_exe);
            if (path.empty()) return true;
        }
        bool video = false;
        if (project ? wallpaper_sources::projectMedia(path, video).empty() : path.filename() != L"wallpaper64.exe")
            showNotification(NotificationKind::error, L"Wallpaper Engine", tr(L"Compatible file not found"));
        else {
            (project ? settings_.engine_project : settings_.engine_exe) = path;
            applyWallpaper(); settingsChanged(); buildSettingsRows();
        }
        return true;
    }
    if (row.id == Id::wallpaper_pick) { openWallpaperBrowser(); return true; }
    if (row.id == Id::wallpaper_clear) {
        settings_.wallpaper = AppSettings::WallpaperKind::none;
        settings_.wallpaper_file.clear();
        settings_.wallpaper_id = 0;
        applyWallpaper();
        settingsChanged(); audio_.context();
        settings_state_.selected[settings_state_.category] = std::max(0, settings_state_.row() - 1); // Its row is gone.
        return true;
    }
    if (row.id == Id::boot_video_pick) { openBootVideoBrowser(); return true; }
    if (row.id == Id::boot_video_clear) {
        clearBootVideo();
        settings_state_.selected[settings_state_.category] = std::max(0, settings_state_.row() - 1);
        return true;
    }
    if (row.id == Id::boot_video_preview) { previewBootVideo(); return true; }
    if (row.id == Id::emulation_intros_folder) {
        const auto folder = emulation_intros::ensureUserDirectoryWithGuide(userConfigDirectory());
        if (execute_(hwnd_, GameAction{folder.wstring(), {}, {}, ActionKind::open_client}) <= 32)
            showNotification(NotificationKind::error, tr(L"Nie można otworzyć folderu"), folder.wstring(), 0, {NoticeTarget::Action::temporary});
        else
            audio_.context();
        return true;
    }
    if (row.id == Id::ui_pack_import) {
        file_browser::Request request;
        request.mode = file_browser::Mode::folder;
        request.title = tr(L"Importuj zestaw");
        request.native = [this] {
            return pickPath(hwnd_, true, tr(L"Importuj zestaw"), {}, {}, false, {});
        };
        openFileBrowser(std::move(request), [this](const std::filesystem::path& picked) {
            if (!settingsOpen() || picked.empty()) return;
            const auto pack = sound_packs::install(picked, sound_packs::root(userConfigDirectory()));
            if (!pack) {
                showNotification(NotificationKind::error, tr(L"Importuj zestaw"),
                                 tr(L"Sprawdź plik focus i nazwę folderu. Zestawy nie są nadpisywane."));
                return;
            }
            if (sound_packs::selectMusic(sound_packs::root(userConfigDirectory()), settings_.ui_sound_pack, pack->name, settings_.music_path))
                requestMusic();
            settings_.ui_sound_pack = pack->name;
            settings_.ui_sound = 0;
            applyUiSounds();
            requestSound(SoundCue::navigation, settings_.ui_sound, true);
            requestSound(SoundCue::toast, settings_.toast_sound, false);
            settingsChanged();
        });
        return true;
    }
    if (row.id == Id::ui_sound_packs) { // How a set's folder looks; its button opens <config>/sounds (made with a README).
        const auto sounds = sound_packs::root(userConfigDirectory());
        sound_packs::prepare(sounds);
        openInfoSheet(tr(L"Własne zestawy dźwięków"), tr(L"Jak przygotować folder z dźwiękami"), sound_packs::guide(sounds), tr(L"Otwórz folder"),
                      [this, sounds] {
                          if (execute_(hwnd_, GameAction{sounds.wstring(), {}, {}, ActionKind::open_client}) <= 32)
                              showNotification(NotificationKind::error, tr(L"Nie można otworzyć folderu"), sounds.wstring(), 0, {NoticeTarget::Action::temporary});
                      });
        return true;
    }
    if (row.id == Id::screenshots_open) { openScreenshots(); return true; }
    if (row.id == Id::game_music_clear) {
        cancelGameMusicPrefetch();
        stopGameMusic(true);
        work_.start([alive=alive_,hwnd=hwnd_,folder=game_music::musicFolder(userConfigDirectory())] {
            auto result = game_music::clearAutomaticTracks(folder);
            if (!alive->load()) return;
            auto msg = std::make_unique<RemoteMessage>();
            msg->run = [result](Launcher& app) {
                const bool ru=i18n::language()==i18n::Language::ru;
                app.showNotification(result.failed ? NotificationKind::error : NotificationKind::download,
                    ru ? L"Кэш музыки игр" : L"Game music cache",
                    std::wstring(ru ? L"Удалено треков: " : L"Removed tracks: ") + std::to_wstring(result.removed) +
                    (result.failed ? (ru ? L". Некоторые файлы недоступны" : L". Some files unavailable") : L""));
                if (app.settingsOpen()) app.buildSettingsRows();
                InvalidateRect(app.hwnd_,nullptr,FALSE);
            };
            if (PostMessageW(hwnd, remote_message, 0, reinterpret_cast<LPARAM>(msg.get()))) msg.release();
        });
        return true;
    }
    if (row.id == Id::game_music_ytdlp) {
        if (!ytdlp_busy_) installGameMusicYtDlp(false);
        audio_.context();
        return true;
    }
    if (row.id == Id::screenshots_folder_reset) {
        settings_.screenshots_folder.clear();
        settingsChanged(); audio_.context();
        settings_state_.selected[settings_state_.category] = std::max(0, settings_state_.row() - 1);
        return true;
    }
    if (row.id == Id::screenshots_folder) {
        const auto apply = [this](const std::filesystem::path& picked) {
            if (!settingsOpen() || picked.empty()) return;
            settings_.screenshots_folder = picked;
            settingsChanged(); audio_.context();
        };
        file_browser::Request request;
        request.mode = file_browser::Mode::folder;
        request.title = tr(L"Wybierz folder zrzutów ekranu");
        request.initial = screenshots::effectiveFolder(settings_.screenshots_folder);
        request.native = [this, initial = request.initial] {
            return pickPath(hwnd_, true, tr(L"Wybierz folder zrzutów ekranu"), {}, {}, false, initial);
        };
        openFileBrowser(std::move(request), apply);
        return true;
    }
    if (row.id == Id::screenshot_key_custom) {
        screenshots_.record_mode = screenshots_.record_mode == ScreenshotsState::RecordMode::keyboard
                                       ? ScreenshotsState::RecordMode::none
                                       : ScreenshotsState::RecordMode::keyboard;
        updateScreenshotHotkey();
        buildSettingsRows();
        audio_.context();
        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    }
    if (row.id == Id::screenshot_pad_custom) {
        screenshots_.record_mode = screenshots_.record_mode == ScreenshotsState::RecordMode::pad
                                       ? ScreenshotsState::RecordMode::none
                                       : ScreenshotsState::RecordMode::pad;
        screenshots_.pad_record_started = 0;
        screenshots_.pad_record_buttons = 0;
        screenshots_.pad_record_lt = false;
        buildSettingsRows();
        audio_.context();
        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    }
    return false;
}

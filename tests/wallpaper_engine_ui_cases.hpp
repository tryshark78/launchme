// Interfejs → Tapeta → Animowane: "Wallpaper Engine (Video)" is the third source; its gallery lists
// the subscribed videos (wallpaper_engine_tests.cpp covers the scan) with their preview pictures, and
// the focused one's moving preview is the file itself. LAUNCHME_UI_WALLPAPER_ENGINE_LIBRARY=<Steam
// library folder> lists that library's real items for the captures (wallpaper-engine*.png) instead
// of the two made up here.
#include "../src/artwork/wallpaper_sources.hpp"

int LauncherUiTest::wallpaperEngine(HWND window) {
    Launcher app; app.hwnd_ = window; app.execute_ = fakeExecute;
    app.foreground_ = [](HWND) { return true; };
    if (!app.renderer_.initialize(window)) return 4400;
    const auto capture = [&](const wchar_t* name) {
        wchar_t folder[4096]{};
        if (!GetEnvironmentVariableW(L"LAUNCHME_UI_CAPTURE_DIR", folder, 4096)) return true;
        return app.renderer_.captureForTest(std::filesystem::path(folder) / name, [&] { app.paint(); });
    };
    if (wchar_t project[4096]{}; GetEnvironmentVariableW(L"LAUNCHME_TEST_ENGINE_PROJECT", project, 4096)) {
        i18n::setLanguage(i18n::Language::ru);
        SetEnvironmentVariableW(L"STEAM_DIR", nullptr);
        app.openSettings();
        if (!revealClassicSetting(app, settings_ui::Id::engine_find)) return 4470;
        app.settingsActivate();
        if (app.settings_.engine_exe.empty()) return 4471;
        if (!revealClassicSetting(app, settings_ui::Id::engine_library)) return 4472;
        app.settingsActivate();
        if (!app.settingsPicking() || app.engine_projects_.empty()) return 4485;
        int target = -1;
        for (int i = 0; i < static_cast<int>(app.engine_projects_.size()); ++i)
            if (!_wcsicmp(app.engine_projects_[i].key.c_str(), project)) target = i;
        if (target < 0) return 4486;
        app.settingsAdjust(target - app.settings_state_.choice);
        if(app.settings_state_.choice!=target) return 4495;
        if (GetEnvironmentVariableW(L"LAUNCHME_TEST_ENGINE_SWITCH",nullptr,0)) {
            app.settings_.home_layout = AppSettings::HomeLayout::psfive;
            app.settings_.screen_transitions = false;
            app.settings_.wallpaper_menu_music = false;
            app.settingsActivate();
            if (app.engine_media_.empty() || app.settingsPicking()) return 4492;
            app.player_picker_=true;
            bool redraw=false;
            app.tickWallpaper(redraw);
            if (app.wallpaper_audio_ || app.engine_capture_ || app.wallpaper_background_.player.active()) return 4493;
            app.player_picker_=false;
            for (int i=0;i<15;++i) { app.paint(); Sleep(20); }
            app.tickWallpaper(redraw);
            if (app.engine_capture_ || app.wallpaper_audio_ || !capture(L"engine-applied.png")) return 4494;
            return 0;
        }
        if (GetEnvironmentVariableW(L"LAUNCHME_TEST_ENGINE_PREVIEW_ONLY",nullptr,0)) {
            if (app.engine_projects_[target].thumbnail.empty()) return 4490;
            app.settings_.screen_transitions=false;
            for (int pass=0; pass<2; ++pass) {
                app.desktop_mode_=pass==1;
                for (int n=0;n<16;++n) { app.paint(); Sleep(25); }
                if (!capture(pass ? L"engine-desktop.png" : L"engine-library.png")) return 4491;
                const auto view = app.renderer_.viewport();
                settings_ui::Layout grid{view.width,view.height};
                grid.wallpaper_list = true;
                const int count = static_cast<int>(app.engine_projects_.size());
                if (count < grid.visibleChoices()) continue;
                app.settings_.screen_transitions = true;
                app.settings_state_.choice = 0;
                bool redraw = false;
                for (int n=0;n<20;++n) app.animateWallpaperFocus(.016f, redraw);
                const int next = grid.visibleChoices()-1;
                if (pass) app.settings_state_.choice = next;
                else app.settings_preview_.focus(next, GetTickCount64());
                app.animateWallpaperFocus(.048f, redraw);
                const auto& frame = app.wallpaper_glide_.box;
                const auto start = grid.choice(0,count,0), finish = grid.choice(next,count,0);
                if (!redraw || frame.left.value <= start.left || frame.left.value >= finish.left ||
                    (finish.top > start.top && (frame.top.value <= start.top || frame.top.value >= finish.top))) return 4496;
                if (!capture(pass ? L"glide-desktop.png" : L"glide-tv.png")) return 4497;
                for (int n=0;n<40;++n) app.animateWallpaperFocus(.016f, redraw);
                if (!frame.settled(finish.left,finish.top,finish.right,finish.bottom)) return 4498;
                if (!capture(pass ? L"finished-desktop.png" : L"finished-tv.png")) return 4499;
                if (count > grid.visibleChoices()) {
                    app.settings_state_.choice=grid.visibleChoices();
                    app.animateWallpaperFocus(.040f,redraw);
                    if (app.wallpaper_page_<=0 || !capture(pass?L"page-desktop.png":L"page-tv.png")) return 4500;
                    app.settings_state_.choice=0;
                    app.animateWallpaperFocus(.040f,redraw);
                    if (app.wallpaper_page_>=0) return 4501;
                    app.animateWallpaperFocus(.3f,redraw);
                    if (app.wallpaper_page_!=0) return 4502;
                }
                app.settings_preview_.focus(-1,GetTickCount64());
                app.settings_state_.choice = target;
                app.settings_.screen_transitions = false;
                app.animateWallpaperFocus(.016f, redraw);
                if (app.wallpaper_glide_.valid) return 4500;
            }
            return 0;
        }
        if (!capture(L"engine-library.png")) return 4487;
        app.settingsActivate();
        if (!app.settings_.engine_enabled || app.engine_media_.empty() ||
            _wcsicmp(app.settings_.engine_project.c_str(), project)) return 4473;
        app.desktop_mode_ = true;
        app.applyWallpaper();
        bool desktopPaint = false;
        for (int tick = 0; tick < 10; ++tick) app.tickWallpaper(desktopPaint);
        if (app.engine_capture_ || app.wallpaper_mixer_ || !app.engine_media_.empty() || app.wallpaper_audio_) return 4488;
        app.desktop_mode_ = false;
        app.applyWallpaper();
        if (!app.settings_.wallpaper_menu_music) return 4477;
        if (!revealClassicSetting(app, settings_ui::Id::wallpaper_volume)) return 4478;
        app.settingsSetLevel(0.25f);
        if (!revealClassicSetting(app, settings_ui::Id::wallpaper_speed)) return 4479;
        app.settingsSetLevel(0.5f);
        if (app.settings_.wallpaper_volume != 25 || app.settings_.wallpaper_speed != 125) return 4480;
        if (!revealClassicSetting(app, settings_ui::Id::wallpaper_menu_music)) return 4481;
        if (!capture(L"engine-settings.png")) return 4474;
        bool repaint = false;
        app.tickWallpaper(repaint);
        if (app.wallpaper_audio_) return 4482;
        app.settingsActivate();
        for (int step = 0; step < 20; ++step) {
            app.tickWallpaper(repaint);
            Sleep(40);
        }
        if (!app.wallpaper_audio_) return 4483;
        app.settingsActivate();
        for (int step = 0; step < 15; ++step) {
            app.tickWallpaper(repaint);
            Sleep(40);
        }
        if (app.wallpaper_audio_) return 4484;
        app.settings_.home_layout = AppSettings::HomeLayout::psfive;
        auto games = std::make_unique<LibraryMessage>();
        games->account = 1;
        games->games = {Game{620, L"Portal 2"}};
        app.onLibrary(std::move(games));
        app.showCategory(0);
        app.screen_transition_ = 1;
        app.paint();
        int frames = 0;
        for (int i = 0; i < 250; ++i) {
            bool redraw = false;
            app.tickWallpaper(redraw);
            if (redraw && app.renderer_.hasWallpaperVideo() && ++frames >= 12) {
                return capture(L"engine-scene.png") ? 0 : 4475;
            }
            Sleep(40);
        }
        return 4476;
    }
    auto library = std::filesystem::temp_directory_path() / (L"launchme-ui-wallpaper-engine-" + std::to_wstring(GetCurrentProcessId()));
    struct Cleanup { std::filesystem::path root; ~Cleanup() { std::error_code ec; std::filesystem::remove_all(root, ec); } } cleanup{library};
    const auto workshop = library / L"steamapps" / L"workshop" / L"content" / L"431960";
    const auto write = [](const std::filesystem::path& file, std::string_view text) {
        std::filesystem::create_directories(file.parent_path());
        std::ofstream output(file, std::ios::binary); output.write(text.data(), static_cast<std::streamsize>(text.size()));
    };
    const auto picture = pngFixture();
    for (const auto& [id, title, type] : {std::tuple{"1", "Neon City Rain", "video"}, std::tuple{"2", "Forest Loop", "video"}, std::tuple{"3", "A Scene", "scene"}}) {
        write(workshop / id / L"project.json", std::string(R"({"type":")") + type + R"(","file":"clip.mp4","preview":"preview.png","title":")" + title + R"("})");
        write(workshop / id / L"clip.mp4", "video");
        write(workshop / id / L"preview.png", std::string_view(reinterpret_cast<const char*>(picture.data()), picture.size()));
    }
    if (wchar_t real[4096]{}; GetEnvironmentVariableW(L"LAUNCHME_UI_WALLPAPER_ENGINE_LIBRARY", real, 4096)) library = real;

    app.openWallpaperBrowser();
    if (!app.artworkOpen() || !app.artwork_state_.wallpaper) return 4401;
    app.showArtworkCategory(1);
    const auto& choices = app.artwork_state_.choices;
    if (choices != std::vector{ArtworkProvider::motionbgs, ArtworkProvider::steam_backgrounds, ArtworkProvider::wallpaper_engine}) return 4402;
    app.chooseArtworkProvider(2);
    if (app.artwork_state_.activeProvider() != ArtworkProvider::wallpaper_engine) return 4403;
    {
        std::lock_guard lock(app.artwork_jobs_->mutex);
        const auto& jobs = app.artwork_jobs_->jobs;
        if (std::none_of(jobs.begin(), jobs.end(), [](const auto& job) {
                return job.type == ArtworkBrowserMessage::Type::list && job.wallpaper && job.provider == ArtworkProvider::wallpaper_engine; })) return 4404;
        app.artwork_jobs_->jobs.clear();
    }
    auto listed = std::make_unique<ArtworkBrowserMessage>();
    listed->generation = app.artwork_jobs_->generation.load(); listed->wallpaper = true;
    listed->page = wallpaper_sources::wallpaperEngine(L"", 0, {library});
    const auto assets = listed->page.assets;
    if (assets.empty() || (!GetEnvironmentVariableW(L"LAUNCHME_UI_WALLPAPER_ENGINE_LIBRARY", nullptr, 0) && assets.size() != 2)) return 4405;
    app.onArtworkBrowser(std::move(listed));
    if (app.artwork_state_.assets.size() != assets.size() || !app.artwork_state_.status.empty()) return 4406;
    // No video is requested while still on the rail. Moving onto the tile starts its preview.
    if (app.wallpaper_preview_id_ != 0) return 4413;
    app.artwork_state_.gallery = true;
    app.syncArtworkPreview();
    if (app.wallpaper_preview_id_ != assets.front().id) return 4414;
    // Tiles from the preview pictures; the focused video's preview is the file where it is.
    {
        std::lock_guard lock(app.artwork_jobs_->mutex);
        const auto& jobs = app.artwork_jobs_->jobs;
        const auto preview = std::find_if(jobs.begin(), jobs.end(), [](const auto& job) { return job.type == ArtworkBrowserMessage::Type::preview; });
        if (preview == jobs.end() || preview->provider != ArtworkProvider::wallpaper_engine || preview->asset.id != assets[0].id) return 4407;
        if (wallpaper_sources::preview(preview->asset, library / L"unused") != std::filesystem::path(assets[0].url)) return 4408;
    }
    for (const auto& asset : assets) {
        auto tile = std::make_unique<ArtworkBrowserMessage>();
        tile->type = ArtworkBrowserMessage::Type::thumbnail; tile->generation = app.artwork_jobs_->generation.load();
        tile->asset_id = asset.id; tile->wallpaper = true;
        tile->bytes = wallpaper_sources::thumbnail(asset);
        if (tile->bytes.empty()) return 4409;
        app.onArtworkBrowser(std::move(tile));
    }
    app.paint();
    if (!capture(L"wallpaper-engine.png")) return 4410;
    app.openArtworkProviders();
    if (!app.artwork_state_.provider_open || app.artwork_state_.provider_row != 2) return 4411;
    app.paint();
    if (!capture(L"wallpaper-engine-sources.png")) return 4412;
    return 0;
}

// Exercise the real TV rows and shared hit geometry without activating settings or launching helpers.
int LauncherUiTest::tvSettings(HWND window) {
    using namespace settings_ui;
    Launcher app;
    app.hwnd_ = window;
    app.execute_ = fakeExecute;
    app.settings_.home_layout = AppSettings::HomeLayout::psfive;
    app.settings_.game_music = true;
    app.settings_.guide_overlay = true;
    app.settings_.companion = true;
    app.settings_.screen_transitions = false;
    i18n::setLanguage(i18n::Language::ru);
    if (!app.renderer_.initialize(window)) return 9310;
    app.device_service_ = std::make_unique<FakeDevices>();
    app.openSettings();
    auto& state = app.settings_state_;
    const auto& rows = app.settings_rows_;
    const auto view = app.renderer_.viewport();
    const auto layout = [&] { return Layout::of(view.width, view.height, state, rows); };
    const auto click = [&](settings_ui::Rect r) { app.settingsClick((r.left+r.right)/2, (r.top+r.bottom)/2); };
    const auto capture = [&](const wchar_t* name) {
        wchar_t folder[4096]{};
        if (!GetEnvironmentVariableW(L"LAUNCHME_UI_CAPTURE_DIR", folder, 4096)) return true;
        app.notifications_.clear();
        app.settings_motion_.valid = false;
        return app.renderer_.captureForTest(std::filesystem::path(folder) / name, [&] { app.paint(); });
    };
    if (!capture(L"index.png")) return 9311;
    click(layout().searchButton());
    if (!state.at(Page::settings_search) || !state.editing || rows.size() < 5 || !capture(L"quick.png")) return 9312;
    app.back();
    if (state.options || state.subpage() || !app.settingsOpen()) return 9313;
    int total = 0;
    for (int c=0; c<static_cast<int>(settings_ui::categories.size()); ++c) {
        click(layout().stationCategory(c));
        if (state.category!=c || !state.options || rows.empty()) return 9314+c;
        const int count = static_cast<int>(rows.size());
        for (int i=0; i<count; ++i) {
            if (i) app.settingsMove(1);
            const auto l = layout();
            if (state.row()!=i || (i && l.rowOffset(i) < l.rowOffset(i-1) + l.rowHeight(i-1))) return 9330+c;
            const auto r=l.row(i,state.offset());
            if (l.hitRow(r.left+25,Layout::middle(r),count,state.offset())!=i) return 9350+c;
            ++total;
        }
        const auto l = layout();
        for (const int k : l.sections) {
            const float top = l.row(k,0).top;
            const float offset = std::clamp(top - l.listTop() - Layout::section_gap, 0.f, l.maxScroll(count));
            if (l.hitRow(l.contentLeft()+24, top - offset - Layout::section_label, count, offset) >= 0) return 9370+c;
        }
        app.back();
        if (state.options || state.subpage()) return 9390+c;
    }
    std::cout << "TV settings: " << total << " rows, " << settings_ui::categories.size() << " categories\n";
    app.pad_input_ = true;
    app.openSettingsSearch();
    app.autoKeyboard();
    if (app.keyboard_.open || state.editing || !state.options || state.row() != 0) return 9422;
    app.settingsMove(1);
    if (state.row() != 1 || rows[1].id != Id::settings_hit) return 9423;
    app.openSettingsSearch();
    app.keyboard_progress_ = 1;
    if (!app.keyboard_.open || !capture(L"keyboard.png")) return 9410;
    app.closeKeyboard();
    app.keyboard_progress_ = 0;
    app.pad_input_ = false;
    for (const wchar_t ch : std::wstring(L"кеш музыки")) app.onCharacter(ch);
    if (rows.size()!=2 || rows[1].locked || !capture(L"results.png")) return 9411;
    click(layout().row(1,0));
    if (state.category!=static_cast<int>(Category::audio) || rows[state.row()].id!=Id::game_music_clear ||
        !capture(L"music.png")) return 9412;
    app.settingsShoulder(-1);
    if (rows[state.row()].id!=Id::music_theme || !capture(L"sound.png")) return 9413;
    app.settingsShoulder(1);
    if (rows[state.row()].id!=Id::game_music) return 9414;
    app.settingsMove(-1);
    if (rows[state.row()].id!=Id::sound_folder) return 9415;
    app.settingsMove(1);
    if (rows[state.row()].id!=Id::game_music) return 9416;
    app.openSettingsSearch();
    for (const wchar_t ch : std::wstring(L"обои")) app.onCharacter(ch);
    app.settingsActivate();
    if (state.row()!=1 || rows[1].locked) return 9417;
    app.settingsActivate();
    if (!state.at(Page::backdrop) || rows[state.row()].id!=Id::engine_library || !capture(L"wallpapers.png")) return 9418;
    app.settingsShoulder(1);
    if (rows[state.row()].id!=Id::engine_exe || rows[state.row()].section != L"Файлы и папки" ||
        !layout().sectionStart(state.row()) || !capture(L"files.png")) return 9419;
    app.settingsShoulder(1);
    if (rows[state.row()].id!=Id::wallpaper_pick || rows[state.row()].section != L"Обои" ||
        !capture(L"background.png")) return 9424;
    app.settingsMove(-1);
    if (rows[state.row()].id!=Id::engine_project) return 9425;
    app.back();
    if (state.subpage() || rows[state.row()].page!=Page::backdrop || !capture(L"appearance.png")) return 9420;
    app.settings_.home_layout = AppSettings::HomeLayout::shelves;
    state.selectCategory(static_cast<int>(Category::system));
    app.buildSettingsRows();
    state.enter(static_cast<int>(rows.size()));
    app.settingsMove(-state.row());
    if (state.station_page || !capture(L"system.png")) return 9421;
    return 0;
}

// Search in Settings: one field over every setting of every category and of the pages behind their tiles.
// The index is read from the rows themselves (buildSettingsRows) when the search opens, so it never drifts
// from what the lists show; the page lists the settings that have every typed word, a click or A jumps to one.
#include "launcher.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <numbers>

#include "../platform/unicode_text.hpp"

using namespace settings_ui;

namespace {
// Common terms a player might type, including alternate spellings and pad names.
std::wstring_view settingsKeywords(Id id) {
    switch (id) {
    case Id::engine_library: return L"wallpaper engine обои фон выбрать картинка живые обои валпейпер";
    case Id::wallpaper_volume: return L"громкость обоев звук фона";
    case Id::wallpaper_speed: return L"скорость обоев";
    case Id::ui_volume: return L"громкость sfx звук кнопок эффекты меню";
    case Id::music: return L"громкость музыка меню фон";
    case Id::game_music_clear: return L"кеш кэш музыка игр очистка очистить удалить треки cache";
    case Id::game_music: return L"музыка игр тема игры при выборе саундтрек";
    case Id::ui_pack_import: return L"звуковой пак звуки импорт sound pack";
    case Id::home_layout: return L"тема ps5 psfive оформление дизайн";
    case Id::controller_pads: return L"контроллер джойстик геймпад подключить bluetooth";
    case Id::guide_overlay: return L"guide home домой кнопка оверлей";
    case Id::ds4_auto: return L"ds4 windows дуалшок dualshock dualsense геймпад";
    case Id::betterjoy_auto: return L"better joy nintendo switch геймпад";
    case Id::eden_folder: return L"nintendo switch эмулятор эден путь папка";
    case Id::update: return L"обновление версия проверить github";
    case Id::companion_provider: return L"deepseek gemini ollama claude grok ии";
    case Id::fps_limiter: return L"ограничение кадров фпс fps";
    default: return {};
    }
}

// Rows that are content, not settings: games, folders, collections and the like would drown the real ones.
bool content(Id id) {
    switch (id) {
    case Id::home_section: case Id::library_tab: case Id::home_row: case Id::home_row_games: case Id::home_row_rename:
    case Id::home_row_move: case Id::home_row_default_order: case Id::home_row_steam: case Id::home_row_delete: case Id::home_row_reset: case Id::custom_game: case Id::drm_game: case Id::drm_root: case Id::excluded_game:
    case Id::studio_hidden_entry: case Id::prefix_entry: case Id::launch_env: case Id::launch_dll: case Id::launch_option:
    case Id::launch_fold: case Id::artwork_source: case Id::settings_search: case Id::settings_hit:
        return true;
    default: return false;
    }
}
} // namespace

void Launcher::buildSettingsSearchIndex() {
    const auto saved = settings_state_;
    const auto saved_query = std::exchange(settings_search_query_, {});
    const bool platforms_all = platforms_all_;
    platforms_all_ = true; // The stores folded away are found too.
    settings_hits_.clear();
    const std::function<void(int, int, std::vector<Page>, std::wstring)> walk = [&](int category, int depth, std::vector<Page> path, std::wstring where) {
        const auto rows = settings_rows_; // The list is rebuilt when a page opens.
        std::wstring section;
        for (size_t i = 0; i < rows.size(); ++i) {
            const Row& row = rows[i];
            if (!row.section.empty()) section = row.section;
            // TV offers the same music controls in Media and Audio. Show one result per control.
            if (!desktop_mode_ && category == static_cast<int>(settings_ui::Category::media) && path.empty() &&
                (row.id == Id::game_music || row.id == Id::game_music_volume || row.id == Id::game_music_normalize ||
                 row.id == Id::game_music_space || row.id == Id::game_music_ytdlp || row.id == Id::game_music_clear)) continue;
            // The home screen's own rows (Wydawcy, Emulacja…) are found by name; the collections are content.
            const bool fixed_row = row.id == Id::home_row && !homeRowCollection(row.key);
            if (row.title.empty() || (content(row.id) && !fixed_row)) continue;
            const bool tile = row.control == Control::page && row.id == Id::page && row.key == std::to_string(static_cast<int>(row.page));
            if (row.control != Control::fold) {
                SettingsHit hit;
                hit.category = category; hit.path = path; hit.id = row.id; hit.key = row.key; hit.plugin_setting = row.plugin_setting;
                hit.title = row.title; hit.description = row.description;
                hit.where = section.empty() || section == where ? where : where + L" › " + section;
                hit.value = row.control == Control::toggle ? row.checked ? std::wstring(tr(L"Włączone")) : std::wstring(tr(L"Wyłączone")) : row.value;
                settings_hits_.push_back(std::move(hit));
            }
            if (tile && depth < 3) {
                settings_state_.selected[category] = static_cast<int>(i);
                settings_state_.open(row.page, {}, 0, RowRef::of(row));
                buildSettingsRows();
                auto next = path;
                next.push_back(row.page);
                walk(category, depth + 1, std::move(next), where + L" › " + row.title);
                settings_state_.close();
                buildSettingsRows();
            }
        }
    };
    for (int category = 0; category < static_cast<int>(categories.size()); ++category) {
        settings_state_.pages.clear();
        settings_state_.category = category;
        settings_state_.options = settings_state_.editing = false;
        buildSettingsRows();
        walk(category, 0, {}, tr(categories[static_cast<size_t>(category)].title));
    }
    // Index ThemeStudio (Dostosuj wygląd) options so searching "tapeta", "szkło", "czcionka", "kolory", etc. finds them.
    {
        const int appearance = static_cast<int>(settings_ui::Category::appearance);
        const std::wstring base_where = std::wstring(tr(categories[static_cast<size_t>(appearance)].title)) + L" › " + tr(L"Dostosuj wygląd");
        using Tab = theme_ui::Tab;
        const struct { const wchar_t* title; const wchar_t* desc; const wchar_t* tab; Tab target; } studio_entries[] = {
            {L"Tapeta i tło", L"Tapeta, przyciemnienie, siatka na tle, efekt szkła, Wallpaper Engine", L"Tapeta", Tab::wallpaper},
            {L"Efekt szkła i obramowania paneli", L"Przezroczystość szkła, ramki okien dialogowych i kart", L"Tapeta", Tab::wallpaper},
            {L"Kafelki i kształt okładek", L"Rozmiar kafli, kształt narożników, poświata okładek, poświata z okładki, odstęp focusu, pojawianie się kafli", L"Kafelki", Tab::tiles},
            {L"Kolory akcentu i przycisków", L"Kolor akcentu interfejsu, kolor przycisków, styl podpowiedzi przycisków", L"Kolory", Tab::colors},
            {L"Czcionka interfejsu", L"Wybór kroju czcionki trybu TV", L"Czcionki", Tab::fonts},
            {L"Wideo startowe i animacja uruchomienia", L"Film przy starcie, animacja otwierania gry i wyjścia", L"Rozruch", Tab::startup},
            {L"Widoki bibliotek i opcje układu TV", L"Mist, XMB, Flix, Metro, PSFive, Snitch, pasek kategorii", L"Układ", Tab::layout},
        };
        for (const auto& entry : studio_entries) {
            SettingsHit hit;
            hit.category = appearance;
            hit.id = Id::theme_studio;
            hit.studio_tab = entry.target;
            hit.title = tr(entry.title);
            hit.description = tr(entry.desc);
            hit.where = base_where + L" › " + tr(entry.tab);
            hit.value = tr(L"Otwórz");
            settings_hits_.push_back(std::move(hit));
        }
    }
    settings_state_ = saved;
    settings_search_query_ = saved_query;
    platforms_all_ = platforms_all;
    settings_rows_page_.clear();
    buildSettingsRows(); // The list the search was opened from, for the page's opener.
}

bool Launcher::desktopSettingsSearchActive() const {
    return desktop_mode_ && screen_ == ScreenMode::settings && !settings_search_query_.empty();
}

bool Launcher::desktopSettingsSearchFocused() const {
    return desktop_mode_ && screen_ == ScreenMode::settings && desktop_settings_search_focus_;
}

void Launcher::desktopSettingsSearchFocus(bool on) {
    if (!on) {
        if (desktop_settings_search_focus_) {
            desktop_settings_search_focus_ = false;
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
        return;
    }
    if (!settingsOpen() || color_editor_.open || editingSecret() || settingsPicking()) return;
    if (settings_hits_.empty() || (!desktop_settings_search_focus_ && settings_search_query_.empty()))
        buildSettingsSearchIndex();
    desktop_settings_search_focus_ = true;
    desktop_settings_search_caret_ = settings_search_query_.size();
    desktop_sheet_keyboard_ = false;
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void Launcher::desktopSettingsSearchClear(bool unfocus) {
    const bool had_query = !settings_search_query_.empty();
    settings_search_query_.clear();
    desktop_settings_search_caret_ = 0;
    if (unfocus) desktop_settings_search_focus_ = false;
    if (had_query) {
        buildSettingsRows();
        desktop_sheet_scroll_ = desktop_sheet_scroll_target_ = 0;
    }
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void Launcher::desktopSettingsSearchChanged() {
    desktop_settings_search_caret_ = std::min(desktop_settings_search_caret_, settings_search_query_.size());
    if (settings_hits_.empty() && !settings_search_query_.empty()) buildSettingsSearchIndex();
    buildSettingsRows();
    desktop_sheet_scroll_ = desktop_sheet_scroll_target_ = 0;
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void Launcher::openSettingsSearch() {
    if (!settingsOpen() || color_editor_.open || editingSecret() || settingsPicking()) return;
    if (desktop_mode_) {
        desktopSettingsSearchFocus(true);
        return;
    }
    if (settings_state_.at(Page::settings_search)) {
        settings_state_.enter(static_cast<int>(settings_rows_.size()));
        if (settings_state_.row()) settingsMove(-settings_state_.row());
        settingsActivate();
        return;
    }
    settings_state_.search_from_index = !settings_state_.options && !settings_state_.subpage();
    settings_search_query_.clear();
    buildSettingsSearchIndex();
    openSettingsPage(Page::settings_search);
    // Let the pad browse shortcuts immediately. A or a second Y opens the keyboard.
    if (!pad_input_) settingsActivate();
}

// Every typed word in the hit's title, description or place; 0 = no, 2 = all of them in the title, 1 = elsewhere.
int Launcher::settingsHitMatch(const SettingsHit& hit, const std::vector<std::wstring>& words) {
    if (words.empty()) return 0;
    const auto title = unicode_text::lower(hit.title);
    auto rest = title + L' ' + unicode_text::lower(hit.description) + L' ' + unicode_text::lower(hit.where);
    rest += L' ';
    rest += settingsKeywords(hit.id);
    const auto all = [&](const std::wstring& text) {
        return std::all_of(words.begin(), words.end(), [&](const std::wstring& word) { return text.find(word) != std::wstring::npos; });
    };
    return !all(rest) ? 0 : all(title) ? 2 : 1;
}

std::vector<std::wstring> Launcher::settingsSearchWords(const std::wstring& query) {
    std::vector<std::wstring> words;
    const auto lowered = unicode_text::lower(query);
    size_t start = 0;
    while (start < lowered.size()) {
        const auto end = lowered.find_first_of(L" \t", start);
        if (end == std::wstring::npos) { words.push_back(lowered.substr(start)); break; }
        if (end > start) words.push_back(lowered.substr(start, end - start));
        start = end + 1;
    }
    return words;
}

// The field (in Tryb TV's search page) and the settings that have every typed word (titles first).
void Launcher::settingsSearchRows(const std::function<void(Row)>& add, bool include_field) {
    if (include_field) add({Id::settings_search, Control::text, tr(L"Szukaj w ustawieniach"), {}, settings_search_query_});
    const auto words = settingsSearchWords(settings_search_query_);
    struct Scored { size_t index; int rank; };
    std::vector<Scored> found;
    if (words.empty()) {
        if (!include_field) return;
        for (const auto id : {Id::engine_library, Id::home_layout, Id::ui_volume, Id::game_music,
                              Id::controller_pads, Id::game_music_clear, Id::update}) {
            const auto it = std::find_if(settings_hits_.begin(), settings_hits_.end(),
                                         [id](const auto& hit) { return hit.id == id; });
            if (it != settings_hits_.end()) found.push_back({static_cast<size_t>(it-settings_hits_.begin()), 0});
        }
    } else for (size_t i = 0; i < settings_hits_.size(); ++i)
        if (const int match = settingsHitMatch(settings_hits_[i], words)) found.push_back({i, match == 2 ? 0 : 1});
    std::stable_sort(found.begin(), found.end(), [](const Scored& a, const Scored& b) { return a.rank < b.rank; });
    if (found.empty()) {
        Row none{Id::settings_hit, Control::action, tr(L"Nic nie pasuje"), tr(L"Spróbuj innej nazwy."), {}};
        none.key = "-1"; none.locked = true;
        add(std::move(none));
        return;
    }
    found.resize(std::min<size_t>(found.size(), 80));
    bool first = true;
    for (const auto& item : found) {
        const auto& hit = settings_hits_[item.index];
        Row row{Id::settings_hit, Control::action, hit.title, hit.where, hit.value};
        if (include_field && hit.id == Id::update) row.title = tr(L"Aktualizacje");
        row.key = std::to_string(item.index);
        if (first && include_field) { row.section = words.empty() ? tr(L"Szybkie przejścia") : tr(L"Wyniki"); first = false; }
        add(std::move(row));
    }
}

// Every typed letter: the list follows at once (the field stays in editing).
void Launcher::settingsSearchEdited() {
    if (!editingSecret() || settings_rows_[settings_state_.row()].id != Id::settings_search) return;
    settings_search_query_ = settings_secret_input_;
    buildSettingsRows();
}

// To the setting: its category, the tiles on the way, the row focused (and scrolled into view).
void Launcher::settingsSearchJump(size_t index) {
    if (index >= settings_hits_.size()) return;
    settingsJumpTo(settings_hits_[index]);
}

// Also from Ctrl+K (desktop_quick.cpp), with a hit from its own copy of the index: Settings already open.
void Launcher::settingsJumpTo(SettingsHit hit) {
    settings_search_query_.clear();
    desktop_settings_search_focus_ = false;
    desktop_settings_search_caret_ = 0;
    clearSecretInput();
    settings_state_.selectCategory(hit.category);
    settings_state_.search_from_index = false;
    if (!desktop_mode_ && hit.studio_tab && !gameOverlayOpen()) {
        themeStudio(true);
        if (themeStudioOpen() && theme_.current() != *hit.studio_tab) themeSetTab(static_cast<int>(*hit.studio_tab));
        return;
    }
    if (hit.id == Id::pc_platform) platforms_all_ = true; // A store in "Więcej platform": the fold opens on it.
    settings_motion_.valid = false;
    buildSettingsRows();
    const auto select = [&](const std::function<bool(const Row&)>& wanted) {
        const auto found = std::find_if(settings_rows_.begin(), settings_rows_.end(), wanted);
        if (found == settings_rows_.end()) return false;
        settings_state_.selected[settings_state_.category] = static_cast<int>(found - settings_rows_.begin());
        settings_state_.options = true;
        return true;
    };
    for (const auto page : hit.path) {
        if (!select([&](const Row& row) { return row.control == Control::page && row.id == Id::page && row.page == page; })) break;
        openSettingsPage(page);
    }
    if (!select([&](const Row& row) { return row.id == hit.id && row.key == hit.key && row.plugin_setting == hit.plugin_setting && row.title == hit.title; }))
        select([&](const Row& row) { return row.id == hit.id && row.key == hit.key && row.plugin_setting == hit.plugin_setting; });
    settings_state_.editing = false;
    ensureSettingVisible();
    if (settings_state_.options && settings_state_.row() >= 0 && settings_state_.row() < static_cast<int>(settings_rows_.size())) {
        settings_flash_row_ = settings_state_.row();
        settings_flash_page_ = settingsPage();
        settings_flash_until_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(1500);
    }
    if (desktop_mode_ && settings_state_.options && settings_state_.row() >= 0) {
        const auto L = desktopSettingsLayout();
        desktop_sheet_scroll_ = desktop_sheet_scroll_target_ = L.ensureVisible(settings_state_.row(), 0);
        desktop_sheet_page_ = desktopSettingsPage();
        desktop_sheet_row_ = settings_state_.row();
    }
    settingsPreviewFocus();
    audio_.context();
    InvalidateRect(hwnd_, nullptr, FALSE);
}

// 3 smooth pulses over 1.5 s after jumping to a setting from search.
float Launcher::settingsFlashLevel(std::chrono::steady_clock::time_point now) const {
    if (!settingsOpen() || settings_flash_row_ < 0 || settingsPage() != settings_flash_page_) return 0.0f;
    const float remaining = std::chrono::duration<float>(settings_flash_until_ - now).count();
    if (remaining <= 0.0f) return 0.0f;
    constexpr float duration = 1.5f;
    const float t = std::clamp((duration - remaining) / duration, 0.0f, 1.0f);
    const float wave = std::sin(t * 3.0f * std::numbers::pi_v<float>);
    return wave * wave;
}

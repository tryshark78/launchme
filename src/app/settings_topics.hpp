#pragma once

#include "../ui/settings_view.hpp"

namespace settings_ui {
// Extend the existing section headings on TV. A heading belongs to the next visible
// control, so it never consumes a focus stop or survives a hidden option on its own.
inline void organizeTvSettings(const State& state, std::vector<Row>& rows) {
    if (rows.empty()) return;
    const auto start = [&](const wchar_t* name) { if (rows.front().section.empty()) rows.front().section = name; };
    const auto at = [&](Id id, const wchar_t* name) {
        for (auto& row : rows) if (row.id == id) {
            if (row.section.empty()) row.section = name;
            break;
        }
    };
    const auto page = [&](Page target, const wchar_t* name) {
        for (auto& row : rows) if (row.id == Id::page && row.page == target) {
            if (row.section.empty()) row.section = name;
            break;
        }
    };
    if (state.subpage()) {
        switch (state.top()->page) {
        case Page::backdrop:
#ifdef _WIN32
            at(Id::engine_exe, tr(L"Pliki i foldery"));
#endif
            break;
        case Page::appearance_all:
            start(tr(L"Tryb TV"));
            at(Id::home_tiles, tr(L"Ekran główny"));
            at(Id::wallpaper_pick, tr(L"Wygląd"));
            break;
        case Page::sounds:
            start(tr(L"Ogólne"));
            at(Id::ui_sound_moves, tr(L"Odtwarzane dźwięki"));
            break;
        case Page::screenshots:
            start(tr(L"Galeria"));
            at(Id::screenshots_folder, tr(L"Zapis"));
            at(Id::screenshot_key, tr(L"Skróty przycisków"));
            break;
        case Page::fps_limiter:
            start(tr(L"Widget FPS"));
            at(Id::hud_enabled, tr(L"Nakładka"));
            at(Id::fps_limiter, tr(L"Limiter klatek"));
            at(Id::fps_game_limit, tr(L"Gry"));
            break;
        case Page::emulation_system:
            start(tr(L"Gry"));
            at(Id::emulation_emulator, tr(L"Emulator"));
            at(Id::emulation_program, tr(L"Zaawansowane"));
            break;
        default: return;
        }
    } else switch (static_cast<Category>(state.category)) {
    case Category::appearance:
        rows.front().section = tr(L"Wygląd");
        at(Id::launch_tv_mode, tr(L"Tryb TV"));
        at(Id::qe_categories, tr(L"Skróty przycisków"));
        at(Id::emulation_launch_intro, tr(L"Emulacja"));
        break;
    case Category::library:
        start(tr(L"Platformy"));
        break;
    case Category::emulation:
        start(tr(L"Pliki i foldery"));
        at(Id::emulation_names, tr(L"Ogólne"));
        for (auto& row : rows) {
            if (row.id == Id::emulation_system || row.id == Id::emulation_more || row.id == Id::emulation_preview) {
                row.section = tr(L"Systemy");
                break;
            }
        }
        break;
    case Category::media:
        at(Id::game_music, tr(L"Muzyka gier"));
        page(Page::screenshots, tr(L"Galeria"));
        break;
    case Category::audio:
        at(Id::music_player_volume, tr(L"Odtwarzacz audio"));
        break;
    case Category::controllers:
        start(tr(L"Kontrolery"));
        at(Id::guide_overlay, tr(L"Nakładka"));
        at(Id::discord_program, tr(L"Widżety"));
        page(Page::launching, tr(L"Gry"));
        break;
    case Category::companion:
        start(tr(L"Postać"));
        at(Id::companion_user_name, tr(L"Profil"));
        at(Id::companion_reply_length, tr(L"Czat"));
        page(Page::companion_model, tr(L"Usługi"));
        at(Id::companion_semantic_memory, tr(L"Pamięć"));
        break;
    case Category::storage:
        start(tr(L"Dyski"));
        page(Page::storage_games, tr(L"Gry"));
        at(Id::storage_duplicate, tr(L"Duplikaty między sklepami"));
        at(Id::storage_game, tr(L"Największe gry"));
        at(Id::storage_clear_cache, tr(L"Cache danych"));
        break;
    case Category::system:
        at(Id::sunshine_enabled, tr(L"Streaming gier"));
        break;
    default: return;
    }
}
} // namespace settings_ui

#pragma once
#include "../ui/settings_view.hpp"
#include "../platform/user_config.hpp"

namespace integration_folders {
using settings_ui::Id;
struct Program {
    Id id;
    const wchar_t* name;
    const wchar_t* executable;

    std::filesystem::path folder(const AppSettings& settings) const {
        if (id == Id::ds4_folder) return settings.ds4_folder;
        if (id == Id::betterjoy_folder) return settings.betterjoy_folder;
        if (id == Id::engine_folder) return settings.engine_exe.parent_path();
        const auto eden = settings.emulator_overrides.find("eden");
        return eden == settings.emulator_overrides.end() ? std::filesystem::path{} : eden->second.program.parent_path();
    }
};
inline constexpr Program programs[]{
    {Id::eden_folder, L"Eden", L"eden.exe"},
    {Id::ds4_folder, L"DS4Windows", L"DS4Windows.exe"},
    {Id::betterjoy_folder, L"BetterJoy", L"BetterJoyForCemu.exe"},
    {Id::engine_folder, L"Wallpaper Engine", L"wallpaper64.exe"},
};
}

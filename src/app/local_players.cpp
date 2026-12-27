#include "../ui/player_editor.hpp"
#include "launcher.hpp"
#include "../ui/station_cards.hpp"
#include "launcher_internal.hpp"
#include "../platform/theme_preset.hpp"
#include "../platform/file_io.hpp"
#include <fstream>
#include <wincodec.h>
#include "../platform/user_config.hpp"
#include "../platform/text_encoding.hpp"
void Launcher::tickPlayers(float dt, bool watched, bool& repaint) {
    if (!watched || desktop_mode_ || settings_.home_layout!=AppSettings::HomeLayout::psfive ||
        !settings_.screen_transitions || bootVideoVisible() || launchAnimationActive() || IsIconic(hwnd_)) return;
    auto& motion=player_motion_;
    const bool exiting=motion.exit>=0 && motion.exit<.36f;
    if (player_picker_ || exiting) {
        motion.advance(dt);
        if (motion.exit>=.36f) motion.exit=-1;
        if (exiting || motion.age<1.4f || motion.slide<1) repaint=true;
    }
    // A selected game can have neither hero art nor a video even after the
    // preview delay. Keep the clock moving; the renderer skips occluded light.
    const bool stage=player_picker_ || exiting || settingsOpen() || psfiveActive();
    if (stage) {
        const int frame=static_cast<int>(station_time_*30);
        station_time_+=dt;
        repaint |= frame!=static_cast<int>(station_time_*30);
    }
}
#ifdef _WIN32
#include <sstream>
#include <cmath>
#include <shlobj.h>
#include <shobjidl.h>
#include <windowsx.h>
namespace {
namespace fs = std::filesystem;
inline void check(bool ok) { if (!ok) throw std::runtime_error("player profile"); }
inline std::string read(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    check(in.good() && fs::file_size(path) < 65536);
    std::string value(std::istreambuf_iterator<char>(in), {});
    check(!in.bad());
    return value;
}
inline void put(const fs::path& path, const std::string& value) {
    fs::create_directories(path.parent_path());
    auto tmp = path; tmp += L".writing";
    check(!fs::exists(tmp));
    std::ofstream out(tmp, std::ios::binary);
    out << value; out.close();
    if (!out || !MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        fs::remove(tmp);
        check(false);
    }
}
auto playersDir() { return userConfigDirectory() / "players"; }
auto avatarFile(int index) { return playersDir()/std::to_string(index)/"avatar.img"; }
auto lookFile(int index) { return playersDir()/std::to_string(index)/"look.ini"; }
constexpr size_t avatarLimit=8*1024*1024;
void copyAppearance(const AppSettings& from, AppSettings& to) {
    theme_preset::copyLook(from,to);
    to.engine_enabled=from.engine_enabled;
    to.engine_project=from.engine_project;
    to.wallpaper_speed=from.wallpaper_speed;
    to.desktop_accent_rgb=from.desktop_accent_rgb;
}
}
bool Launcher::savePlayerLook() {
    if (!player_chosen_) return true;
    AppSettings look;
    copyAppearance(settings_,look);
    return saveAppSettings(look,lookFile(player_));
}
bool Launcher::switchPlayer(int index) {
    if (index<0 || index>=static_cast<int>(players_.size())) return false;
    if (player_chosen_ && player_==index) return true;
    try {
        fs::create_directories(lookFile(index).parent_path());
        if (player_chosen_) check(savePlayerLook());
        else if (!fs::exists(lookFile(0))) {
            fs::create_directories(lookFile(0).parent_path());
            AppSettings first;
            copyAppearance(settings_,first);
            check(saveAppSettings(first,lookFile(0)));
        }
        AppSettings look;
        if (fs::exists(lookFile(index))) {
            look=loadAppSettings(lookFile(index));
            check(!look.load_failed);
        } else {
            copyAppearance(settings_,look);
            check(saveAppSettings(look,lookFile(index)));
        }
        if (player_!=index) {
            if (playtime_dirty_) library_state_dirty_=true;
            saveLibraryPreferences();
            if (library_writer_) {
                check(library_writer_->flush(std::chrono::milliseconds(3000)));
                pollLibrarySave();
            }
            check(!library_state_dirty_ && !library_state_save_failed_);
            library_writer_.reset();
            playtime_dirty_=false;
            player_=index;
            profile_tile_at_=0;
            initializeLibraryPreferences();
            custom_token_->fetch_add(1);
            loadCustomGames();
            applyCustomGames();
            if (!categories_.empty()) showCategory(0);
        }
        const bool changed=!theme_preset::sameLook(settings_,look) || settings_.engine_enabled!=look.engine_enabled ||
            settings_.engine_project!=look.engine_project || settings_.wallpaper_speed!=look.wallpaper_speed ||
            settings_.desktop_accent_rgb!=look.desktop_accent_rgb;
        if (changed) {
            const auto layout=settings_.home_layout;
            copyAppearance(look,settings_);
            settings_.home_layout=layout;
            themeApplyLook(look);
        }
        player_draft_.reset();
        player_error_.clear();
    } catch (...) { player_error_=L"Не удалось переключить профиль. Проверь файлы библиотеки и темы."; return false; }
    return true;
}
void Launcher::chooseAvatar() {
    try {
        Microsoft::WRL::ComPtr<IFileOpenDialog> dialog;
        check(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(dialog.GetAddressOf()))));
        const COMDLG_FILTERSPEC filter{L"Изображения",L"*.jpg;*.jpeg;*.png;*.bmp"};
        dialog->SetFileTypes(1,&filter);
        dialog->SetOptions(FOS_FORCEFILESYSTEM|FOS_FILEMUSTEXIST|FOS_DONTADDTORECENT);
        dialog->SetTitle(L"Выбери аватар");
        if (FAILED(dialog->Show(hwnd_))) return;
        Microsoft::WRL::ComPtr<IShellItem> item;
        check(SUCCEEDED(dialog->GetResult(item.GetAddressOf())));
        PWSTR path=nullptr;
        check(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path)));
        fs::path file(path); CoTaskMemFree(path);
        auto bytes=file_io::readBytes(file,avatarLimit);
        Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
        check(!bytes.empty() && SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(factory.GetAddressOf()))));
        DecodeKind kind{}; kind.short_edge=320;
        check(decodeImage(factory.Get(),bytes,kind).valid());
        player_draft_=shareImage(std::move(bytes));
        player_error_.clear();
    } catch (...) { player_error_=L"Выбери PNG, JPG или BMP до 8 МБ"; }
    InvalidateRect(hwnd_,nullptr,FALSE);
}
void Launcher::loadPlayers() {
    player_picker_ = true;
    try {
        auto file = playersDir() / "names.txt";
        if (fs::exists(file)) {
            std::istringstream input(read(file));
            std::string value;
            std::vector<std::wstring> loaded;
            while (std::getline(input, value)) {
                auto name = text_encoding::wide(value);
                check(!name.empty() && name.size() <= 20 && loaded.size() < 8);
                loaded.push_back(name);
            }
            check(!loaded.empty());
            players_ = std::move(loaded);
        }
    } catch (...) { player_error_ = L"Не удалось прочитать players/names.txt"; return; }
    for (int i=0;i<static_cast<int>(players_.size());++i)
        player_avatars_[i]=shareImage(file_io::readBytes(avatarFile(i),avatarLimit));
    std::error_code ec;
    auto disk=fs::space(userConfigDirectory(),ec);
    if (!ec && disk.capacity) {
        player_storage_=std::to_wstring(disk.available/(1024ull*1024*1024))+L" ГБ свободно";
        player_usage_=1.f-static_cast<float>(disk.available)/disk.capacity;
    }
    try { player_enter_ = decodeFlac(userConfigDirectory() / "player-enter.flac", 1024 * 1024); } catch (...) {}
}
void Launcher::playerKey(int k) {
    noteUserInput();
    const int count = static_cast<int>(players_.size());
    if (anyActiveSession() && (k==VK_F2 || (k==VK_RETURN && player_focus_!=player_))) {
        player_error_ = L"Сначала закрой игру";
        return;
    }
    const bool station = !desktop_mode_ && settings_.home_layout == AppSettings::HomeLayout::psfive;
    if (station && !player_edit_ && (player_motion_.power || k==VK_DOWN)) {
        if (k==VK_RETURN) { player_motion_.power=false; openPowerMenu(); }
        else player_motion_.power=(k!=VK_UP && k!=VK_ESCAPE);
        InvalidateRect(hwnd_,nullptr,FALSE);
        return;
    }
    if (player_edit_) {
        if (keyboard_.open) {
            if (k == VK_ESCAPE) { player_text_ = player_before_keyboard_; closeKeyboard(); }
            else if (k == VK_F4) keyboardDone();
            else if (k == VK_BACK || k == VK_F2) keyboardBackspace();
            else if (k == VK_F3) keyboard_.shift = !keyboard_.shift;
            else if (k == VK_RETURN) keyboardPress(osk::focused(keyboard_));
            else if (k >= VK_LEFT && k <= VK_DOWN)
                keyboardMove((k == VK_RIGHT) - (k == VK_LEFT), (k == VK_DOWN) - (k == VK_UP));
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }
        if (k == VK_UP || k == VK_DOWN) {
            player_field_ = std::clamp(player_field_ + (k == VK_DOWN ? 1 : -1), 0, 3);
            audio_.navigate();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }
        if (k == VK_RETURN && player_field_ == 0) {
            player_before_keyboard_ = player_text_;
            osk::open(keyboard_, i18n::language() == i18n::Language::ru);
            audio_.drawer();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }
        if (k==VK_F2 || k==VK_F3 || (k==VK_RETURN && player_field_==1)) { chooseAvatar(); return; }
        if (k == VK_RETURN && player_field_ == 3) k = VK_ESCAPE;
        if (k == VK_F5) k = VK_RETURN;
        if (k == VK_ESCAPE) { player_draft_.reset(); player_edit_ = false; player_error_.clear(); }
        if (k == VK_BACK && !player_text_.empty()) player_text_.pop_back();
        if (k == VK_RETURN) {
            auto list = players_;
            auto name = player_text_;
            if (name.empty()) name = L"Игрок " + std::to_wstring(player_focus_+1);
            if (player_focus_ == count) list.push_back(name);
            else list[player_focus_] = name;
            std::string names;
            for (int i=0; i < static_cast<int>(list.size()); ++i) {
                if ((i != player_focus_ && !_wcsicmp(name.c_str(),list[i].c_str())) || name.find_first_not_of(L" ")==std::wstring::npos) {
                    player_error_ = L"Выбери другое имя"; return;
                }
                names += text_encoding::utf8(list[i]) + "\n";
            }
            try {
                const auto file = playersDir() / "names.txt";
                if (fs::exists(file)) {
                    std::string expected;
                    for (const auto& current : players_) expected += text_encoding::utf8(current) + "\n";
                    check(read(file)==expected);
                }
                if (player_draft_ && player_draft_!=player_avatars_[player_focus_])
                    put(avatarFile(player_focus_),std::string(player_draft_->begin(),player_draft_->end()));
                put(file,names);
                player_avatars_[player_focus_]=std::move(player_draft_);
            }
            catch (...) { player_error_ = L"Не удалось записать профиль"; return; }
            profile_tile_at_=0;
            players_=std::move(list); player_edit_=false; player_error_.clear();
            if (player_focus_==count) player_motion_.reset(player_focus_);
        }
    } else if (k==VK_LEFT || k==VK_RIGHT) {
        const int slot=player_focus_==count?-1:player_focus_;
        const int next=std::clamp(slot+(k==VK_LEFT ? -1 : 1),count<8?-1:0,count-1);
        player_focus_=next<0?count:next;
        if (next!=slot) player_motion_.move(next);
        audio_.navigate();
    } else if ((k==VK_F2 || k==VK_RETURN) && (player_focus_==count || k==VK_F2)) {
        player_field_=0; player_error_.clear();
        player_edit_=true; player_draft_=player_avatars_[player_focus_];
        player_text_=player_focus_==count ? L"" : players_[player_focus_];
    } else if (k==VK_RETURN || (k==VK_ESCAPE && player_chosen_)) {
        if (k==VK_RETURN) {
            if (!switchPlayer(player_focus_)) return;
            if (!desktop_mode_ && settings_.home_layout == AppSettings::HomeLayout::psfive) audio_.playerEnter(player_enter_);
            else audio_.context();
        }
        if (station && settings_.screen_transitions && k==VK_RETURN) player_motion_.exit=0;
        player_picker_=false;
        const bool first = !player_chosen_;
        player_chosen_=true;
        if (first && music_.session_loaded && (desktop_mode_ ? settings_.music_resume_desktop : settings_.music_resume_tv))
            initMusicPlayer();
        home_preview_key_.clear(); home_preview_ready_=false;
        if (psfiveActive()) { arrived_=0; psfive_intro_=true; }
    }
    InvalidateRect(hwnd_,nullptr,FALSE);
}
bool Launcher::playerInput(UINT msg, WPARAM w, LPARAM l) {
    if (!runtime_started_ || bootVideoVisible() || power_menu_ || exit_prompt_) return false;
    if (!player_picker_) {
        if (msg!=WM_KEYDOWN || w!=VK_F9 || (l & (1LL<<30))) return false;
        if (pending_launch_ || launch_script_wait_ || launchAnimationActive() || anyActiveSession()) {
            showNotification(NotificationKind::error,L"Профили",L"Сначала закрой игру");
            return true;
        }
        player_picker_=true; player_focus_=player_; player_motion_.reset(player_);
        InvalidateRect(hwnd_,nullptr,FALSE); return true;
    }
    if (msg==WM_KEYDOWN && (!(l & (1LL<<30)) || w==VK_BACK)) playerKey(static_cast<int>(w));
    if (msg==WM_CHAR && player_edit_ && w>=32 && w!=127 && w<0x10000 && !(w>=0xd800 && w<=0xdfff) && player_text_.size()<20) {
        player_error_.clear(); player_text_+=static_cast<wchar_t>(w); InvalidateRect(hwnd_,nullptr,FALSE);
    }
    if (msg==WM_RBUTTONDOWN && player_edit_) { playerKey(VK_ESCAPE); return true; }
    if (msg==WM_MOUSEMOVE && settings_.home_layout==AppSettings::HomeLayout::psfive && !desktop_mode_)
        InvalidateRect(hwnd_,nullptr,FALSE);
    if (msg==WM_LBUTTONDOWN) {
        auto v=renderer_.viewport();
        const int count=static_cast<int>(players_.size());
        const bool station = !desktop_mode_ && settings_.home_layout == AppSettings::HomeLayout::psfive;
        const float gap=station?station_cards::gap(v.width,v.height):std::min(290.f, v.width*.32f);
        const float x=GET_X_LPARAM(l)/v.scale-v.width/2;
        const float y=GET_Y_LPARAM(l)/v.scale-(station?station_cards::center(v.height):v.height*.5f);
        const float option=gap*(station?station_cards::options:.69f);
        if (player_edit_) {
            const float py = GET_Y_LPARAM(l)/v.scale;
            if (keyboard_.open) {
                const osk::Layout layout{v.width,v.height};
                const float fit=std::min(1.f,v.width/(layout.panelWidth()+24));
                keyboardClick(x/fit+v.width/2,v.height+(py-v.height)/fit);
            }
            else {
                const auto editor = player_editor::layout(v.width,v.height);
                const int hit = editor.hit(x,py);
                if (hit >= 0) { player_field_ = hit; playerKey(VK_RETURN); }
            }
            return true;
        }
        if (station && std::abs(x)<36 && std::abs(GET_Y_LPARAM(l)/v.scale-v.height+56)<36) {
            player_motion_.power=false; openPowerMenu(); return true;
        }
        player_motion_.power=false;
        if (std::abs(x)<110 && std::abs(y-option)<20) { playerKey(VK_F2); return true; }
        const float center=station && settings_.screen_transitions ? player_motion_.offset :
            static_cast<float>(player_focus_==count?-1:player_focus_);
        const int slot=static_cast<int>(std::round(x/gap+center));
        int i=slot;
        if (i==-1 && count<8) i=count;
        else if (i>=count) return true;
        const float dx=x-gap*(slot-center);
        const float radius=gap*station_cards::radius*(i==player_focus_?1.f:station_cards::idle);
        const bool hit=station ? dx*dx+y*y<=radius*radius : std::abs(y)<gap*.5f && std::abs(dx)<gap*.45f;
        if (i>=0 && i<8 && i<=count && hit) {
            if (station && i!=player_focus_) {
                player_focus_=i; player_motion_.move(slot); audio_.navigate();
                InvalidateRect(hwnd_,nullptr,FALSE);
            } else { player_focus_=i; playerKey(VK_RETURN); }
        }
    }
    return (msg>=WM_KEYFIRST && msg<=WM_KEYLAST) || (msg>=WM_MOUSEFIRST && msg<=WM_MOUSELAST);
}
#else
void Launcher::loadPlayers() {}
bool Launcher::playerInput(UINT,WPARAM,LPARAM) { return false; }
void Launcher::playerKey(int) {}
bool Launcher::savePlayerLook() { return true; }
#endif
std::filesystem::path Launcher::playerDirectory() const {
    // Slot zero owns the pre-profile library. Renaming never changes a path.
    auto root=userConfigDirectory();
    return player_ ? root/"players"/std::to_string(player_) : root;
}

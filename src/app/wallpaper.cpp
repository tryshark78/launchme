// Interfejs → Tapeta: a picture or a looping video behind the screens that had a plain or black
// backdrop (snitch, Settings and the menu screens, "Zmień grafikę", home tiles without a picture
// such as XMB's categories). Chosen online in the wallpaper picker (artwork_browser.cpp in its
// wallpaper mode, sources in src/artwork/wallpaper_sources.hpp) or from disk; without one the
// launcher's own animated backdrop (orbiting lights) stays where it was. A video plays muted and
// only while the launcher is in front; the picker plays the focused animated one's preview.
#include "launcher.hpp"
#include "../artwork/wallpaper_sources.hpp"
#include "../platform/file_io.hpp"

#include <algorithm>
#ifdef _WIN32
#include "engine_capture_win.hpp"
#endif

namespace {
// What a wallpaper video is decoded to (enough for a backdrop that is mostly dimmed or blurred).
constexpr uint32_t wallpaper_video_width = 1600;
}

std::wstring Launcher::wallpaperLabel() const {
    switch (settings_.wallpaper) {
    case AppSettings::WallpaperKind::picture: return tr(L"Zdjęcie");
    case AppSettings::WallpaperKind::video: return tr(L"Animowana");
    default: return tr(L"Brak");
    }
}

std::wstring Launcher::wallpaperDescription() const {
    return tr(L"Zdjęcia z Wallhaven i Danbooru (tylko bezpieczne treści) albo animowane tła z MotionBGs, profili Steam i subskrypcji Wallpaper Engine (wideo), z ruchomym podglądem przed wyborem. Także z dysku.");
}

// The wallpaper from the settings, shown again: a picture to the renderer, a video to the player.
void Launcher::applyWallpaper() {
    engine_capture_.reset();
    wallpaper_audio_ = false;
    wallpaper_background_.failed.clear();
    InvalidateRect(hwnd_, nullptr, FALSE);
    engine_media_ = !desktop_mode_ && settings_.engine_enabled && settings_.engine_exe.filename() == L"wallpaper64.exe" &&
        settings_.engine_exe.is_absolute() && settings_.engine_project.is_absolute() && file_io::isFile(settings_.engine_exe)
        ? wallpaper_sources::projectMedia(settings_.engine_project, engine_video_) : std::filesystem::path{};
    if (engine_media_.empty()) wallpaper_mixer_.reset();
    const auto& file = engine_media_.empty() ? settings_.wallpaper_file : engine_media_;
    const auto kind = engine_media_.empty() ? settings_.wallpaper :
        engine_video_ ? AppSettings::WallpaperKind::video : AppSettings::WallpaperKind::picture;
    renderer_.setWallpaperPlaces(settings_.wallpaper_snitch, settings_.wallpaper_menus, settings_.wallpaper_artwork, settings_.wallpaper_tiles || !engine_media_.empty());
    if (kind == AppSettings::WallpaperKind::picture && file_io::isFile(file)) {
        stopWallpaperVideo();
        if (file == settings_.engine_project) { renderer_.setWallpaperImage({}); return; }
        auto bytes = file_io::readBytes(file, 40 * 1024 * 1024);
        renderer_.setWallpaperImage(bytes.empty() ? ImageBytes{} : shareImage(std::move(bytes)));
        return;
    }
    // Show the project's thumbnail while Media Foundation prepares its first frame.
    ImageBytes poster;
    if (!engine_media_.empty() && engine_video_) {
        for (const auto& project : engine_projects_) {
            if (project.key != settings_.engine_project.wstring() || project.thumbnail.empty()) continue;
            poster = shareImage(file_io::readBytes(project.thumbnail, 8 * 1024 * 1024));
            break;
        }
    }
    renderer_.setWallpaperImage(std::move(poster));
    if (kind == AppSettings::WallpaperKind::video && file_io::isFile(file)) {
        if (wallpaper_background_.playing != file) stopWallpaperVideo(); // Opened by tickWallpaper while watched.
        return;
    }
    stopWallpaperVideo();
}

void Launcher::stopWallpaperVideo(bool preview) {
    auto& video = preview ? wallpaper_tile_ : wallpaper_background_;
    if (video.player.active()) video.player.stop();
    if (!preview) wallpaper_video_volume_ = -1;
    video.playing.clear();
    renderer_.clearWallpaperVideo(preview);
}

void Launcher::showWallpaperPreview(const std::filesystem::path& file, double volume, uint32_t asset_id) {
    if (file.empty()) return;
    wallpaper_preview_ = file;
    wallpaper_preview_active_id_ = asset_id;
    wallpaper_preview_volume_ = std::clamp(volume, 0.0, 1.0);
    if (wallpaper_preview_volume_ > 0.0) audio_.duckMusic(true);
    stopWallpaperVideo(true);
    InvalidateRect(hwnd_, nullptr, FALSE);
}

void Launcher::stopWallpaperPreview() {
    wallpaper_preview_id_ = 0;
    wallpaper_preview_active_id_ = 0;
    const bool had_sound = wallpaper_preview_volume_ > 0.0;
    wallpaper_preview_volume_ = 0.0;
    if (had_sound) audio_.duckMusic(video_player_.active() && settings_.video_volume > 0);
    if (wallpaper_preview_.empty()) return;
    wallpaper_preview_.clear();
    stopWallpaperVideo(true);
    InvalidateRect(hwnd_, nullptr, FALSE);
}

// The applied wallpaper and the gallery preview have independent players and textures.
// Keep the wallpaper frame in place while the smaller, focused tile plays.
void Launcher::tickWallpaper(bool& needs_paint) {
    if (artworkOpen() && artwork_state_.videoWallpapers()) syncArtworkPreview();
    const auto& file = engine_media_.empty() ? settings_.wallpaper_file : engine_media_;
    const bool background = !engine_media_.empty() ? engine_video_ : settings_.wallpaper == AppSettings::WallpaperKind::video && !settings_.wallpaper_file.empty();
    const bool choosing = player_picker_ || (player_motion_.exit >= 0 && player_motion_.exit < .36f &&
        settings_.screen_transitions && settings_.home_layout == AppSettings::HomeLayout::psfive);
    const bool standardSettings=settingsOpen() && settings_.home_layout==AppSettings::HomeLayout::psfive;
    const bool seen = !choosing && (!standardSettings || !wallpaper_preview_.empty()) && (background || !wallpaper_preview_.empty()) && windowWatched() && !IsIconic(hwnd_) &&
                      !background_mode_ && !screensaverActive();
    const bool engine = !engine_media_.empty();
    const bool menu = windowWatched() && !IsIconic(hwnd_) && !background_mode_ && !pending_launch_ &&
        !launchAnimationActive() && !emulationIntroActive() && !screensaverActive() && !anyActiveSession();
    const bool game_selected = gameMusicCandidate() && game_music_requested_ && !game_music_missing_;
    wallpaper_audio_ = !choosing && !standardSettings && engine && !settings_.wallpaper_menu_music && menu && !game_selected &&
        !audio_.gameMusicActive() && !audio_.soundtrackHoldsFloor() && !videoHasAudibleSound() &&
        !music_preview_ && wallpaper_preview_.empty() && (renderer_.wallpaperVisible() || settingsOpen());
    const int volume = wallpaper_audio_ ? settings_.wallpaper_volume : 0;
#ifdef _WIN32
    if (engine && (menu || anyActiveSession() || pending_launch_ || launchAnimationActive())) {
        if (!wallpaper_mixer_) wallpaper_mixer_ = std::make_shared<WallpaperMixer>();
        wallpaper_mixer_->update(settings_.engine_exe, engine_video_ ? 0.0f : volume / 100.0f);
    } else wallpaper_mixer_.reset();
#endif
    if (wallpaper_audio_) audio_.suppressMusic(true);
    const auto tick = [&](WallpaperPlayback& video, const std::filesystem::path& wanted, bool preview) {
        auto& player = video.player;
        if (!seen || wanted.empty() || (!preview && !background)) {
            if (player.active()) stopWallpaperVideo(preview);
            return;
        }
        void* device = renderer_.videoDevice();
        if (video.playing == wanted && player.active() &&
            (video.device != device || (device && video.generation != renderer_.deviceGeneration()))) stopWallpaperVideo(preview);
        if (video.playing != wanted) {
            if (video.failed == wanted) return;
            stopWallpaperVideo(preview);
            if (!player.open(wanted, preview ? wallpaper_preview_volume_ : 0.0, device)) { video.failed = wanted; return; }
            video.playing = wanted;
            video.device = device;
            video.generation = renderer_.deviceGeneration();
        }
        if (player.failed()) { video.failed = wanted; stopWallpaperVideo(preview); return; }
#ifdef _WIN32
        if (!preview && engine) {
            if (wallpaper_video_volume_ != volume) {
                player.setVolume(volume / 100.0);
                wallpaper_video_volume_ = volume;
            }
            player.setRate(settings_.wallpaper_speed / 100.0);
        }
#endif
        const bool still = !preview && renderer_.hasWallpaperVideo() &&
                           (!wallpaper_preview_.empty() || (settingsOpen() && !engine) || (!renderer_.wallpaperVisible() && !wallpaper_audio_));
        player.setPaused(still);
        if (still) return;
        const auto limit = preview ? 640u : wallpaper_video_width;
        uint32_t width = 0, height = 0;
        if (player.device()) {
            const auto slot = preview ? Renderer::VideoSlot::preview : Renderer::VideoSlot::wallpaper;
            if (player.nextFrame(width, height, limit))
                if (void* texture = renderer_.videoTexture(width, height, slot);
                    texture && player.transfer(texture, width, height)) {
                    renderer_.showVideoTexture(slot);
                    needs_paint = true;
                }
        } else if (player.frame(wallpaper_frame_, width, height, limit)) {
            renderer_.setWallpaperFrame(wallpaper_frame_.data(), width, height, preview);
            needs_paint = true;
        }
    };
    if (engine_media_.empty() || engine_video_) tick(wallpaper_background_, file, false);
#ifdef _WIN32
    const bool watched = windowWatched();
    const bool keep = engine_capture_ ? engine_capture_->keepAlive(watched) : watched;
    if (!choosing && !standardSettings && !desktop_mode_ && !engine_media_.empty() && !engine_video_ && keep && !IsIconic(hwnd_) &&
        !background_mode_ && !pending_launch_ && !launchAnimationActive() && !screensaverActive()) {
        if (!engine_capture_) engine_capture_ = std::make_shared<EngineCapture>(settings_.engine_exe, settings_.engine_project);
        needs_paint |= engine_capture_->frame(renderer_, hwnd_);
        engine_capture_->speed(settings_.wallpaper_speed);
    } else if (engine_capture_ && !(choosing && keep)) { engine_capture_.reset(); renderer_.clearWallpaperVideo(false); }
#endif
    tick(wallpaper_tile_, wallpaper_preview_, true);
}

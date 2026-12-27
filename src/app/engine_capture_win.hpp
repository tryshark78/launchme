#pragma once
#include <atomic>
#include <d3d11.h>
#include <shellapi.h>
#include <windows.graphics.capture.interop.h>
#include <windows.graphics.directx.direct3d11.interop.h>
#include <winrt/Windows.Graphics.Capture.h>
#include <winrt/Windows.Graphics.DirectX.Direct3D11.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.Foundation.h>

#include <audiopolicy.h>
#include <mmdeviceapi.h>

// Wallpaper Engine mixes its desktop and pop-out into one Windows session.
// Restore each channel exactly when control returns to the desktop.
class WallpaperMixer {
    struct Session {
        Microsoft::WRL::ComPtr<IChannelAudioVolume> channels;
        std::vector<float> original, applied;
        void restore() {
            if (applied.empty()) return;
            std::vector<float> current(applied.size());
            const auto count = static_cast<UINT32>(current.size());
            if (SUCCEEDED(channels->GetAllVolumes(count, current.data())) && current == applied)
                channels->SetAllVolumes(count, original.data(), nullptr);
        }
    };
    std::map<std::wstring, Session> sessions_;
    ULONGLONG next_scan_ = 0, last_ = 0;
    float gain_ = 0;
    void scan(const std::filesystem::path& exe) {
        using Microsoft::WRL::ComPtr;
        ComPtr<IMMDeviceEnumerator> devices;
        ComPtr<IMMDevice> device;
        ComPtr<IAudioSessionManager2> manager;
        ComPtr<IAudioSessionEnumerator> list;
        if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&devices))) ||
            FAILED(devices->GetDefaultAudioEndpoint(eRender, eMultimedia, &device)) ||
            FAILED(device->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(manager.GetAddressOf()))) ||
            FAILED(manager->GetSessionEnumerator(&list))) return;
        int count = 0;
        list->GetCount(&count);
        for (int i = 0; i < count; ++i) {
            ComPtr<IAudioSessionControl> control;
            ComPtr<IAudioSessionControl2> info;
            DWORD pid = 0;
            if (FAILED(list->GetSession(i, &control)) || FAILED(control.As(&info)) ||
                FAILED(info->GetProcessId(&pid)) || !pid) continue;
            LPWSTR id = nullptr;
            if (FAILED(info->GetSessionInstanceIdentifier(&id))) continue;
            std::wstring key(id);
            CoTaskMemFree(id);
            if (sessions_.contains(key)) continue;
            auto process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
            if (!process) continue;
            wchar_t path[32768];
            DWORD length = static_cast<DWORD>(std::size(path));
            const bool ok = QueryFullProcessImageNameW(process, 0, path, &length) != FALSE;
            CloseHandle(process);
            if (!ok || _wcsicmp(path, exe.lexically_normal().c_str()) != 0) continue;
            Session entry;
            UINT32 n = 0;
            if (FAILED(control.As(&entry.channels)) || FAILED(entry.channels->GetChannelCount(&n)) || !n) continue;
            entry.original.resize(n);
            if (SUCCEEDED(entry.channels->GetAllVolumes(n, entry.original.data())))
                sessions_.emplace(std::move(key), std::move(entry));
        }
    }
public:
    ~WallpaperMixer() { for (auto& [id, session] : sessions_) session.restore(); }
    void update(const std::filesystem::path& exe, float target) {
        const auto now = GetTickCount64();
        const bool discover = now >= next_scan_;
        if (discover) { scan(exe); next_scan_ = now + 1000; }
        const float amount = last_ ? std::min(1.0f, (now - last_) / 180.0f) : 1.0f;
        last_ = now;
        if (!discover && gain_ == target) return;
        gain_ += std::clamp(target - gain_, -amount, amount);
        for (auto& [id, session] : sessions_) {
            session.applied.resize(session.original.size());
            for (size_t i = 0; i < session.original.size(); ++i) session.applied[i] = gain_ * session.original[i];
            session.channels->SetAllVolumes(static_cast<UINT32>(session.applied.size()), session.applied.data(), nullptr);
        }
    }
};

class EngineCapture {
    using Pool = winrt::Windows::Graphics::Capture::Direct3D11CaptureFramePool;
    using Session = winrt::Windows::Graphics::Capture::GraphicsCaptureSession;
    using Item = winrt::Windows::Graphics::Capture::GraphicsCaptureItem;
    using Format = winrt::Windows::Graphics::DirectX::DirectXPixelFormat;
    Pool pool_{nullptr};
    Session session_{nullptr};
    // Wallpaper Engine executes close/open asynchronously. Never reuse the previous window.
    inline static std::atomic_uint64_t serial_{0};
    std::wstring name_ = L"LaunchMe.Wallpaper." + std::to_wstring(GetCurrentProcessId()) +
        L"." + std::to_wstring(++serial_);
    std::filesystem::path exe_;
    ULONGLONG next_ = 0;
    uint64_t generation_ = 0;
    bool opened_ = false, failed_ = false;
    ULONGLONG last_frame_ = GetTickCount64();
    int retries_ = 0, visible_checks_ = 0;
    void releaseCapture() noexcept {
        try { if(session_) session_.Close(); } catch (...) {}
        try { if(pool_) pool_.Close(); } catch (...) {}
        session_=nullptr;
        pool_=nullptr;
    }
    void closeScene() {
        releaseCapture();
        if(window_ && window_==FindWindowW(L"WPEOverlappedWallpaper",name_.c_str()))
            ShowWindowAsync(window_,SW_HIDE);
        window_=nullptr;
        if(opened_) command(L"-control closeWallpaper -location \"" + name_ + L"\"");
        opened_=false;
    }
    HWND window_ = nullptr;
    ULONGLONG check_position_ = 0;
    ULONGLONG inactive_since_ = 0;
    static int outsideDesktop() {
        return GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN) + 256;
    }
    void park(HWND launcher, ULONGLONG now) {
        if (!window_) return;
        const bool activated = GetForegroundWindow() == window_;
        if (!activated && now < check_position_) return;
        check_position_ = now + 100;
        if (FindWindowW(L"WPEOverlappedWallpaper", name_.c_str()) != window_) {
            window_ = nullptr;
            releaseCapture();
            return;
        }
        RECT rect{};
        if (GetWindowRect(window_, &rect) && MonitorFromRect(&rect, MONITOR_DEFAULTTONULL)) {
            // A hung pop-out can become a Windows ghost covering the launcher.
            // Retire that scene instead of repeatedly asking it to move.
            if(++visible_checks_>=4 || IsHungAppWindow(window_)) {
                if(activated && !IsIconic(launcher)) SetForegroundWindow(launcher);
                closeScene();
                return;
            }
            SetWindowPos(window_, HWND_BOTTOM, outsideDesktop(), 0, 0, 0,
                         SWP_NOSIZE | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
        } else visible_checks_=0;
        // Only reclaim focus from our own pop-out, never from another application.
        if (activated && !IsIconic(launcher)) SetForegroundWindow(launcher);
    }
    int speed_ = 0;
    ULONGLONG change_at_ = 0;
    bool command(const std::wstring& arguments) {
        return reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr, L"open", exe_.c_str(), arguments.c_str(),
            exe_.parent_path().c_str(), SW_SHOWNOACTIVATE)) > 32;
    }
public:
    EngineCapture(const std::filesystem::path& exe, const std::filesystem::path& project) : exe_(exe.lexically_normal()) {
        opened_ = command(L"-control openWallpaper -file \"" + project.wstring() + L"\" -playInWindow \"" + name_ +
            L"\" -width 1280 -height 720 -x " + std::to_wstring(outsideDesktop()) + L" -y 0 -borderless");
    }
    ~EngineCapture() { closeScene(); }
    void speed(int rate) {
        const auto now = GetTickCount64();
        if (!pool_ || speed_ == rate || now < change_at_) return;
        if (command(L"-control applyProperties -location \"" + name_ +
                    L"\" -properties RAW~({\"rate\":" + std::to_wstring(rate) + L"})~END")) speed_ = rate;
        change_at_ = now + 250;
    }
    // A pop-out can briefly take focus as it starts. Closing it immediately
    // hands focus back and causes an endless open/close loop.
    bool keepAlive(bool watched) {
        if (watched) { inactive_since_ = 0; return true; }
        const auto now = GetTickCount64();
        if (!inactive_since_) inactive_since_ = now;
        return now - inactive_since_ < 3000;
    }
    bool frame(Renderer& renderer, HWND launcher) {
        const auto now = GetTickCount64();
        park(launcher, now);
        if(!opened_ && visible_checks_>0){
            visible_checks_=0;
            renderer.clearWallpaperVideo(false);
            return true;
        }
        if (!opened_ || now < next_) return false;
        // A stalled capture gets one fresh frame pool, never an open/close loop.
        if (failed_ || now-last_frame_>10000) {
            renderer.clearWallpaperVideo(false);
            if(!window_ || retries_++>0) { closeScene(); return true; }
            releaseCapture();
            failed_=false; last_frame_=now;
            next_=now+250;
            return true;
        }
        next_ = now + 33;
        auto device = static_cast<ID3D11Device*>(renderer.videoDevice());
        if (!device) return false;
        try {
            if (!pool_ || generation_ != renderer.deviceGeneration()) {
                const HWND window = FindWindowW(L"WPEOverlappedWallpaper", name_.c_str());
                if (!window) { next_ = now + 16; return false; }
                DWORD pid = 0;
                GetWindowThreadProcessId(window, &pid);
                HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
                if (!process) return false;
                wchar_t path[32768]; DWORD size = static_cast<DWORD>(std::size(path));
                const bool identified = QueryFullProcessImageNameW(process, 0, path, &size) != FALSE;
                CloseHandle(process);
                if (!identified || _wcsicmp(std::filesystem::path(path).parent_path().c_str(), exe_.parent_path().c_str())) return false;
                window_ = window;
                check_position_=0;
                park(launcher, now);
                if(!window_) return false;
                releaseCapture();
                winrt::com_ptr<IDXGIDevice> dxgi;
                winrt::check_hresult(device->QueryInterface(IID_PPV_ARGS(dxgi.put())));
                winrt::com_ptr<IInspectable> native;
                winrt::check_hresult(CreateDirect3D11DeviceFromDXGIDevice(dxgi.get(), native.put()));
                auto factory = winrt::get_activation_factory<Item, IGraphicsCaptureItemInterop>();
                Item item{nullptr};
                winrt::check_hresult(factory->CreateForWindow(window, winrt::guid_of<Item>(), winrt::put_abi(item)));
                pool_ = Pool::CreateFreeThreaded(native.as<winrt::Windows::Graphics::DirectX::Direct3D11::IDirect3DDevice>(),
                    Format::B8G8R8A8UIntNormalized, 2, item.Size());
                session_ = pool_.CreateCaptureSession(item);
                session_.StartCapture();
                generation_ = renderer.deviceGeneration();
            }
            const auto frame = pool_.TryGetNextFrame();
            if (!frame) return false;
            auto access = frame.Surface().as<Windows::Graphics::DirectX::Direct3D11::IDirect3DDxgiInterfaceAccess>();
            winrt::com_ptr<ID3D11Texture2D> source;
            winrt::check_hresult(access->GetInterface(IID_PPV_ARGS(source.put())));
            D3D11_TEXTURE2D_DESC desc{};
            source->GetDesc(&desc);
            auto dest = static_cast<ID3D11Texture2D*>(renderer.videoTexture(desc.Width, desc.Height, Renderer::VideoSlot::wallpaper));
            if (!dest) return false;
            winrt::com_ptr<ID3D11DeviceContext> context;
            device->GetImmediateContext(context.put());
            context->CopyResource(dest, source.get());
            last_frame_=now;
            renderer.showVideoTexture(Renderer::VideoSlot::wallpaper);
            return true;
        } catch (const winrt::hresult_error&) { failed_ = true; return false; }
    }
};

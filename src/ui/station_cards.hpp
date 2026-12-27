#pragma once
#include <algorithm>
#include <cmath>

// Reference CSS: 1920 x 1080 stage, 35.2rem step, 29rem avatar,
// 16.8rem home tile. Keep the same metrics for rendering and clicks.
namespace station_cards {
constexpr float corner=25.36f/168.f;
constexpr float radius=145.f/352.f;
constexpr float idle=.724f;
constexpr float name=199.f/352.f, options=249.f/352.f;
inline float gap(float width,float height) {
    return std::min({width*.32f,height*(352.f/1080.f),352.f});
}
inline float center(float height) { return height*(535.f/1080.f); }
struct Pointer {
    float x=-10000, y=-10000;
    bool inside(float cx,float cy,float r) const {
        return (x-cx)*(x-cx)+(y-cy)*(y-cy)<=r*r;
    }
};
#ifdef LAUNCHME_UI_TEST
inline Pointer testPointer{};
#endif
inline Pointer pointer(HWND window,float scale) {
#if defined(_WIN32) && !defined(LAUNCHME_UI_TEST)
    POINT pt{};
    if (GetForegroundWindow()==window && GetCursorPos(&pt) && ScreenToClient(window,&pt))
        return {pt.x/scale,pt.y/scale};
#else
    (void)window; (void)scale;
#ifdef LAUNCHME_UI_TEST
    return testPointer;
#endif
#endif
    return {};
}
} // namespace station_cards

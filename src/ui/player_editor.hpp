#pragma once
#include <algorithm>
#include <cmath>

namespace player_editor {
struct Layout {
    float center, half, step;
    float row(int index) const { return center + (index + .5f) * step; }
    int hit(float x,float y) const {
        if (std::abs(x) > half) return -1;
        if (std::hypot(x,y-(center-1.6f*step)) <= step) return 1;
        for (int i=0;i<4;++i) if (std::abs(y-row(i)) <= .43f*step) return i;
        return -1;
    }
};
inline Layout layout(float width,float height) {
    return {height*.5f,std::min(300.f,width*.45f),std::min(76.f,height*.098f)};
}
}

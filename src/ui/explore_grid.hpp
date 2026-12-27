#pragma once
#include <algorithm>
namespace explore_grid {
struct Tile { int col,row,rows; };
inline constexpr Tile tiles[]={{0,0,1},{0,1,1},{0,2,1},{1,0,3},{2,0,2},{2,2,1},{3,0,2},{3,2,1}};
struct Layout {
    bool portrait;
    float unit,left,top;
    Layout(float w,float h):portrait(h>w),unit(std::min(w/(portrait?1152.f:2280.f),h/(portrait?1540.f:1050.f))),
        left((w-(portrait?1032:2088)*unit)*.5f),
        top(std::max(320.f,std::min(h*.52f,h*.91f-(portrait?1032:504)*unit))) {}
    int col(Tile t) const { return portrait?t.col%2:t.col; }
    int row(Tile t) const { return t.row+(portrait && t.col>=2?3:0); }
    int hit(float x,float y) const {
        for(int i=0;i<8;i++){
            const auto t=tiles[i];
            const float dx=(x-left)/unit-col(t)*528,dy=(y-top)/unit-row(t)*176;
            if(dx>=0 && dx<504 && dy>=0 && dy<t.rows*176-24) return i;
        }
        return -1;
    }
    int move(int i,int dx,int dy) const {
        const auto t=tiles[i];
        const int c=col(t)+dx, r=row(t)+(dy<0?-1:dy>0?t.rows:(t.rows-1)/2);
        for(int j=0;j<8;j++){
            const auto b=tiles[j];
            if(col(b)==c && row(b)<=r && r<row(b)+b.rows) return j;
        }
        return r<0?-1:i;
    }
};
}

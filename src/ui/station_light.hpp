// SPDX-License-Identifier: AGPL-3.0-only
// Light model adapted from renderer/js/ui/lightbg.js
// Copyright (c) 2026 Aris — https://github.com/arisqz/PS5-GameLauncher
// Native Direct2D implementation: precompute the cone and haze, then only
// modulate their intensity and upload a small opaque BGRA texture at 20 Hz.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace station {
struct Light {
    static constexpr int width=480, height=270, count=width*height, bins=512;
    struct Pixel { float base[3], lit[3], depth; int angle; };
    std::vector<Pixel> pixels;
    std::vector<unsigned> bgra;
    float low=10, high=-10;
    static float squared(float x) { return x*x; }
    Light() : pixels(count), bgra(count) {
        constexpr float base[]={34.9f,34.1f,41.4f}, horizontal[]={-20,-17.6f,-12.7f}, vertical[]={1,.8f,-.5f};
        constexpr float spot[]={312.5f,279.7f,240.4f}, edge[]={2185.3f,1869.f,1543.1f};
        constexpr float glow[]={111.1f,82.7f,77.4f}, floor[]={23.8f,29.2f,30.5f};
        unsigned noise=1643;
        std::vector<float> angles(count);
        for (int i=0; i<count; ++i) {
            const float u=(i%width+.5f)/width, v=(i/width+.5f)/height;
            const float x=u*16/9-.177f, y=v+.2772f, d=std::sqrt(x*x+y*y), phi=std::atan2(x,y);
            angles[i]=phi; low=std::min(low,phi); high=std::max(high,phi);
            const float delta=phi-.2819f;
            const float cone=std::exp(-std::pow(std::abs(delta)/(delta<0?.4305f:.2511f),3.0452f));
            const float beam=cone/(1+std::pow(d/.02f,.6426f));
            const float skirt=std::exp(-squared((phi-.6749f)/.2656f))/(1+std::pow(d/.02f,1.1694f));
            const float halo=std::exp(-squared(d/.3729f))*cone;
            const float fy=v-.8675f, fx=u-.2166f;
            const float haze=std::exp(-squared(fy/(fy<0?.0878f:.1123f)))*
                (fx<0?std::exp(-squared(fx/.434f)):1/(1+squared(fx/.1803f)));
            noise=noise*1664525u+1013904223u;
            auto& p=pixels[i];
            p.depth=.19f*std::exp(-(d-.2772f)/.45f);
            for (int c=0;c<3;++c) {
                p.base[c]=base[c]+horizontal[c]*u+vertical[c]*v+floor[c]*haze+float(noise>>24)/256;
                p.lit[c]=spot[c]*beam+edge[c]*skirt+glow[c]*halo;
            }
        }
        for (int i=0;i<count;++i) pixels[i].angle=int(.5f+(angles[i]-low)/(high-low)*(bins-1));
    }
    const unsigned* frame(float t) {
        const float p1=.5f+1.2f*std::sin(.52f*t), p2=2.2f+1.5f*std::sin(.37f*t+2), p3=4+1.7f*std::sin(.61f*t+4);
        const float a1=.55f*(.65f+.35f*std::sin(.43f*t+1)), a2=.38f*(.6f+.4f*std::sin(.71f*t+.3f));
        const float a3=.22f*(.6f+.4f*std::sin(.57f*t+2.5f));
        std::array<float,bins> rays;
        for (int i=0;i<bins;++i) {
            const float k=low+(high-low)*i/(bins-1);
            rays[i]=a1*std::sin(13*k+p1)+a2*std::sin(24*k+p2)+a3*std::sin(39*k+p3);
        }
        for (int i=0;i<count;++i) {
            const auto& p=pixels[i];
            const float f=1+p.depth*rays[p.angle];
            const auto channel=[&](int c){return unsigned(std::clamp(p.base[c]+p.lit[c]*f,0.f,255.f));};
            bgra[i]=0xff000000u|(channel(0)<<16)|(channel(1)<<8)|channel(2);
        }
        return bgra.data();
    }
};

// A fixed atlas provides defocus at three depths. Motion is evaluated from
// absolute time so skipped frames never speed up or slow down the particles.
struct Dust {
    static constexpr int side=40;
    std::array<unsigned,side*side*3> atlas{};
    struct Grain { float x,y,r,speed,phase,sway,opacity; int layer; };
    std::array<Grain,640> grains;
    Dust() {
        for(int i=0;i<3;++i) for(int y=0;y<side;++y) for(int x=0;x<side;++x) {
            float d=std::hypot((x+.5f)/20-1,(y+.5f)/20-1);
            float a=std::clamp((1-d)*(i==0?6.f:1.f),0.f,1.f);
            if(i==2) a*=a;
            const auto b=[&](int n){return unsigned(n*a);};
            atlas[(y*3+i)*side+x]=(b(255)<<24)|(b(255)<<16)|(b(i==0?211:181)<<8)|b(i==0?149:114);
        }
        unsigned seed=322;
        auto rand01=[&](){seed=1664525u*seed+1013904223u; return (seed>>8)/16777216.f;};
        for (auto& g:grains) {
            int layer=rand01()<.75f?0:rand01()<.77f?1:2;
            g={rand01(),(rand01()+rand01()+rand01()-1.5f)*.104f,
                layer==0?.7f+1.3f*rand01():layer==1?3+4*rand01():10+15*rand01(),
                .033f+.055f*rand01(),rand01(),.009f+.036f*rand01(),.20f+.70f*rand01(),layer};
        }
    }
};
}

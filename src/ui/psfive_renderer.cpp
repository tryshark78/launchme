// PSfive home layout (src/app/psfive.cpp, geometry in psfive_layout.hpp), after the PS5 home
// screen: the focused game's background over the whole screen, the top bar (categories, Menu, the
// clock), the row of square covers (drawn as the shelves' cards), its platform badge (black on
// white) and name beside the focused tile, and low on the left the game's logo over frosted
// "Graj" and "…" buttons.
#include "../ui/player_editor.hpp"
#include "renderer.hpp"
#include "renderer_internal.hpp"
#include "psfive_layout.hpp"
#include "station_light.hpp"
#include "explore_grid.hpp"
#include "station_cards.hpp"
#include "../i18n/i18n.hpp"

#include <algorithm>
#include <cmath>

namespace {
using palette::gray;
using render_detail::box;
using render_detail::smoothFade;
}

void Renderer::drawPsfiveBackdrop(float opened) {
    const float width = viewport_.width, height = viewport_.height;
    depth_zoom_ = 1.0f + 0.03f * opened; // Deeper in the details: the picture a little closer…
    drawBackground();
    depth_zoom_ = 1;
    if (opened > 0.01f) { // …and blurred, as the PS5's game hub does as it scrolls.
        Microsoft::WRL::ComPtr<ID2D1RectangleGeometry> all;
        if (SUCCEEDED(factory_->CreateRectangleGeometry(D2D1::RectF(0, 0, width, height), all.GetAddressOf())) && frostCapture(all.Get(), 18))
            frostDraw(all.Get(), opened);
    }
    // The left side darker, under the logo and buttons: legible over any picture.
    {
        Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> stops;
        Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush> side;
        const D2D1_GRADIENT_STOP side_stops[] = {{0, D2D1::ColorF(0.01f, 0.012f, 0.016f, 0.55f)}, {0.45f, D2D1::ColorF(0.01f, 0.012f, 0.016f, 0.22f)},
                                                 {1, D2D1::ColorF(0.01f, 0.012f, 0.016f, 0)}};
        if (SUCCEEDED(target_->CreateGradientStopCollection(side_stops, 3, stops.GetAddressOf())) &&
            SUCCEEDED(target_->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(width * 0.55f, 0)),
                                                         stops.Get(), side.GetAddressOf())))
            target_->FillRectangle(D2D1::RectF(0, 0, width * 0.55f, height), side.Get());
    }
    if (psfive_shade_) {
        psfive_shade_->SetEndPoint(D2D1::Point2F(0, height));
        target_->FillRectangle(D2D1::RectF(0, 0, width, height), psfive_shade_.Get());
    }
    if (context_->psfive_dim > 0.003f) { // Settings → PSfive → Przyciemnienie tła.
        brush(D2D1::ColorF(0.008f, 0.012f, 0.016f, context_->psfive_dim * 0.8f));
        target_->FillRectangle(D2D1::RectF(0, 0, width, height), solid_.Get());
    }
}

void Renderer::drawPsfive() {
    const auto& cards = *cards_;
    const float width = viewport_.width, height = viewport_.height;
    // The buttons and the logo rise over the quick bar while it opens.
    const float lift = smoothFade(context_->quick_progress);
    // The hub (the focus on "Graj" / "…"): the row leaves upwards and fades, the focused cover
    // settles small at the top left corner; the logo and buttons stand context_->psfive_raise higher.
    const float hub = psfive_layout::hubEase(context_->psfive_corner);
    const float opened = context_->psfive_details ? std::clamp(context_->psfive_details->progress, 0.0f, 1.0f) : 0.0f;
    const auto placed = [&](size_t i) {
        GameCard card = cards[i];
        if (hub <= 0.001f) return card;
        if (i == selected_) {
            const auto corner = psfive_layout::corner();
            card.x = std::lerp(card.x, corner.left, hub);
            card.y = std::lerp(card.y, corner.top, hub);
            // The size a little ahead of the way: it reads as one shrinking move, not a large tile sliding.
            const float shrink = 1.0f - (1.0f - hub) * (1.0f - hub);
            card.size = std::lerp(card.size, corner.right - corner.left, shrink);
        } else {
            // Tiles farther from the focused one lag a little: the row leaves and comes back one after
            // another, the nearest first on the way back.
            const float distance = std::abs(static_cast<float>(i) - static_cast<float>(selected_));
            const float own = std::clamp(hub * (1.0f + 0.12f * std::min(distance, 6.0f)), 0.0f, 1.0f);
            card.y -= psfive_layout::row_leave * own;
            card.opacity *= std::clamp(1.0f - 1.6f * own, 0.0f, 1.0f);
        }
        return card;
    };
    drawPsfiveBackdrop(opened);
    beginScreenForeground();
    drawPsfiveTopBar();
    if (selected_ < cards.size() && cards[selected_].game.kind == GameKind::explore) {
        // Welcome Hub grid from Aris' home.css and explore.js. In a native
        // non-scrolling row fit all four columns; fold the last pair on portrait.
        using namespace D2D1;
        const explore_grid::Layout grid(width,height);
        const float unit=grid.unit,left=grid.left,top=grid.top;
        int panelIndex=0;
        textLine(L"С возвращением, "+context_->player_name,left,top-28,width-2*left,
                 psfive_name_font_.Get(),gray(1));
        D2D1_MATRIX_3X2_F saved;
        target_->GetTransform(&saved);
        auto label=[&](const std::wstring& text,float x,float y,float span,bool dim=false) {
            textLine(text,x,y,span,dim?settings_body_font_.Get():psfive_summary_font_.Get(),gray(dim?.76f:1.f));
        };
        auto icon=[&](wchar_t id,float x,float y,float size=32.f){desktopGlyph(id,x,y,size,gray(.95f));};
        auto panel=[&] {
            const int i=panelIndex++;
            const auto t=explore_grid::tiles[i];
            const float progress=context_->player_motion?StationMotion::ease((context_->station.age-.04f*t.col)/.32f):1.f;
            const float x=left+528*grid.col(t)*unit;
            const float y=top+(176*grid.row(t)+28*(1-progress))*unit;
            target_->SetTransform(Matrix3x2F::Scale(unit,unit)*Matrix3x2F::Translation(x,y)*saved);
            const bool focus=context_->psfive_action==i;
            brush(ColorF(focus?0x292d35:0x17191e));
            target_->FillRoundedRectangle(RoundedRect(RectF(0,0,504,176.f*t.rows-24),16,16),solid_.Get());
            if(focus){
                brush(gray(1));
                target_->DrawRoundedRectangle(RoundedRect(RectF(-5,-5,509,176.f*t.rows-19),21,21),solid_.Get(),3.5f);
            }
        };
        panel();
        uint64_t minutes=0,most=0;
        std::wstring title=L"Пока нет данных";
        for (const auto& card:cards) if (isGame(card.game)) {
            minutes+=card.game.store_playtime_minutes;
            if (card.game.store_playtime_minutes>most) { most=card.game.store_playtime_minutes; title=card.game.name; }
        }
        icon(L'\xE823',32,31);
        label(std::to_wstring(minutes/60)+L" ч",58,31,145);
        drawControllerIcon(210,15,32,gray(1));
        label(std::to_wstring(context_->explore_games),258,31,190);
        icon(L'\xE735',32,78,26); label(title,58,78,425);
        label(L"Чаще всего в этом ряду",18,114,366,true);
        const float share=minutes?static_cast<float>(most)/minutes:0;
        if (minutes) label(std::to_wstring(static_cast<int>(share*100))+L"%",418,114,70,true);
        line(18,134,486,134,gray(.29f),6);
        if (share>0) line(18,134,18+468*share,134,gray(1),6);
        panel();
        const bool connected=context_->explore_connected;
        brush(gray(connected?.9f:.35f));
        target_->DrawEllipse(Ellipse(Point2F(78,76),49,49),solid_.Get(),6);
        drawControllerIcon(50,48,56,gray(connected?1.f:.55f));
        label(connected?L"Геймпад":L"Нет геймпада",155,56,330);
        label(connected?(context_->explore_battery>=0?std::to_wstring(context_->explore_battery)+L"%":L"Подключён"):
            L"Подключи геймпад для игры",155,96,330,true);
        panel();
        icon(L'\xEDA2',35,33);
        label(L"Хранилище",64,33,295);
        label(context_->explore_space.empty()?L"Нет данных":context_->explore_space,20,91,340,true);
        brush(gray(.35f)); target_->DrawEllipse(Ellipse(Point2F(427,76),51,51),solid_.Get(),11);
        const float used=std::clamp(context_->explore_usage,0.f,1.f);
        for (int j=0;j<100*used;++j) {
            const float a=j*.062832f;
            line(427+51*std::sin(a),76-51*std::cos(a),427+51*std::sin(a+.066f),
                 76-51*std::cos(a+.066f),ColorF(0x4ea2eb),11);
        }
        if (!context_->explore_space.empty()) label(std::to_wstring(int(100*used))+L"%",398,76,72,true);
        panel();
        if (!screenshot_thumbs_.empty() && screenshot_thumbs_[0].bitmap)
            fillPoster(screenshot_thumbs_[0],RectF(0,0,504,504),16,1,false,nullptr);
        else {
            icon(L'\xEB9F',252,226,76);
            textLine(L"Нет снимков",20,300,464,settings_body_font_.Get(),gray(.77f),DWRITE_TEXT_ALIGNMENT_CENTER);
        }
        icon(L'\xE722',35,36); label(L"Галерея",65,36,412);
        panel();
        icon(L'\xE716',35,36); label(L"Друзья в сети",64,36,360);
        label(std::to_wstring(context_->explore_friends),439,36,58);
        icon(L'\xE902',252,152,64);
        textLine(context_->explore_friends?L"Список друзей в меню":L"Нет друзей в сети",12,219,480,
            settings_body_font_.Get(),gray(.78f),DWRITE_TEXT_ALIGNMENT_CENTER);
        panel();
        float start=20;
        for (size_t j=0;j<cards.size() && j<covers_.size();++j) if (isGame(cards[j].game)) {
            if (covers_[j].bitmap) { fillPoster(covers_[j],RectF(16,16,136,136),10,1,false,nullptr); start=156; }
            break;
        }
        label(L"Недавняя игра",start,46,486-start,true);
        label(context_->explore_last.empty()?L"Нет игр":context_->explore_last,start,94,486-start);
        panel();
        icon(L'\xE946',35,36); label(L"Что нового",64,36,400);
        if (!glance_thumbnails_.empty() && glance_thumbnails_[0].bitmap)
            fillPoster(glance_thumbnails_[0],RectF(16,78,488,312),10,1,false,nullptr);
        else {
            drawGlanceGlyph(252,149,58,gray(.88f));
            textLine(L"Новости игр в Glance",14,218,476,settings_body_font_.Get(),gray(.8f),DWRITE_TEXT_ALIGNMENT_CENTER);
        }
        panel();
        icon(L'\xE896',35,36); label(L"Загрузки",64,36,405);
        label(context_->downloads_moving?L"Активных загрузок — "+std::to_wstring(context_->downloads_moving):
            L"Нет активных загрузок",18,103,468,true);
        target_->SetTransform(saved);
    }
    drawPsfiveDetailsVeil(); // Under the logo and buttons: they stand over the sheet's veil.
    // Home's hubRise: 28 design pixels up over 320 ms, starting at 395 ms.
    const float rise = context_->player_motion && context_->psfive_action<0 && hub<.001f ?
        std::clamp((context_->station.age-.395f)/.32f,0.f,1.f) : 1.f;
    const float travel = (1-rise)*(1-rise);
    const float chrome = std::clamp(context_->psfive_intro,0.f,1.f)*(1-opened)*(1-travel);
    if (chrome > .004f) {
        D2D1_MATRIX_3X2_F saved;
        target_->GetTransform(&saved);
        if (chrome < .999f) {
            target_->SetTransform(D2D1::Matrix3x2F::Translation(0,23.333f*travel)*saved);
            target_->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(),nullptr,D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                D2D1::IdentityMatrix(),chrome),nullptr);
        }
        drawPsfiveLogo(lift);
        if (hub>.001f) drawPsfiveSummary(lift);
        drawPsfiveButtons();
        if (chrome < .999f) {
            target_->PopLayer();
            target_->SetTransform(saved);
        }
    }
    drawQuickShade();
    // Every shadow first: the tiles sit close, so none may fall over a neighbour (the focused
    // tile, drawn last, would darken the edges of the tiles beside it).
    for (size_t i = 0; i < cards.size(); ++i) {
        const auto card = placed(i);
        if (card.opacity < 0.01f || card.size <= 0 || card.x > width + 45 || card.x + card.size < -45) continue;
        const bool focused = i == selected_;
        const float zoom = focused ? 1.0f + 0.13f * smoothFade(context_->launch_progress) : 1.0f;
        const float size = card.size * zoom;
        drawSquareShadow(card.x - (size - card.size) * 0.5f, card.y - (size - card.size) * 0.5f, size, focused, card.opacity);
    }
    for (size_t i = 0; i < cards.size(); ++i) if (i != selected_) {
        if (hub <= 0.001f) drawCard(cards[i], i);
        else if (const auto card = placed(i); card.opacity >= 0.01f) drawCard(card, i);
    }
    drawPsfiveDetails(); // Szczegóły pod rzędem: the sheet peeking or risen (psfive_details_renderer.cpp).
    if (selected_ < cards.size()) drawPsfiveLabel(cards[selected_], placed(selected_));
    const float launch = smoothFade(context_->launch_progress);
    if (launch > 0.001f) {
        brush(D2D1::ColorF(0.008f, 0.012f, 0.016f, launch * 0.82f));
        target_->FillRectangle(D2D1::RectF(0, 0, width, height), solid_.Get());
    }
    if (selected_ < cards.size()) drawCard(placed(selected_), selected_);
    if (context_->psfive_details && context_->psfive_details->viewer)
        drawShotViewer(context_->psfive_details->shot, context_->psfive_details->shots);
    if (context_->psfive_details && (context_->psfive_details->card_modal > 0 || context_->psfive_details->text_view) && selected_ < cards.size())
        drawPsfiveCardModal(cards[selected_].game.name, *context_->psfive_details);
}

float Renderer::drawPsfiveBadge(const std::wstring& platform, float x, float center_y, float alpha, bool draw) {
    constexpr float pad = 10, ink_height = 16, ink_width = 84;
    if (platform == L"DRM-free") {
        constexpr float side = 15.0f, badge_width = side + 2 * pad;
        if (!draw) return badge_width;
        const float half = psfive_layout::badge_height * 0.5f;
        brush(gray(0.97f, alpha));
        target_->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, center_y - half, x + badge_width, center_y + half), 5, 5), solid_.Get());
        brush(D2D1::ColorF(0.02f, 0.022f, 0.026f, alpha));
        constexpr float gap = 1.8f, pane = (side - gap) * 0.5f, rad = 1.0f;
        const float left = x + pad, top = center_y - side * 0.5f;
        for (int r = 0; r < 2; ++r) {
            for (int c = 0; c < 2; ++c) {
                const float px = left + static_cast<float>(c) * (pane + gap);
                const float py = top + static_cast<float>(r) * (pane + gap);
                target_->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(px, py, px + pane, py + pane), rad, rad), solid_.Get());
            }
        }
        return badge_width;
    }
    const auto found = platform_badges_.find(platform);
    const Cover* logo = found != platform_badges_.end() && found->second.bitmap && !render_detail::wordOnlyBadge(platform) ? &found->second : nullptr;
    D2D1_RECT_F source{};
    float w = 0, h = 0;
    if (logo) {
        const auto pixels = logo->bitmap->GetPixelSize();
        source = logo->has_ink_bounds ? logo->ink_bounds : D2D1::RectF(0, 0, static_cast<float>(pixels.width), static_cast<float>(pixels.height));
        const float ink_w = source.right - source.left, ink_h = source.bottom - source.top;
        if (ink_w < 1 || ink_h < 1) logo = nullptr;
        else {
            const float factor = std::min(ink_width / ink_w, ink_height / ink_h);
            w = ink_w * factor; h = ink_h * factor;
        }
    }
    if (!logo) w = std::min(150.0f, textAdvance(platform, button_font_.Get()));
    const float half = psfive_layout::badge_height * 0.5f, badge_width = w + 2 * pad;
    if (!draw) return badge_width;
    brush(gray(0.97f, alpha));
    target_->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, center_y - half, x + badge_width, center_y + half), 5, 5), solid_.Get());
    const auto ink = D2D1::ColorF(0.02f, 0.022f, 0.026f, alpha);
    if (!logo) {
        textLine(platform, x, center_y, badge_width, button_font_.Get(), ink);
        return badge_width;
    }
    // The monochrome logo's alpha as the ink: black on the white badge. FillOpacityMask needs
    // aliased drawing; the mask keeps its own smooth edges.
    const auto mode = target_->GetAntialiasMode();
    target_->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
    brush(D2D1::ColorF(ink.r, ink.g, ink.b, alpha * reveal(*logo)));
    const auto destination = D2D1::RectF(x + pad, center_y - h * 0.5f, x + pad + w, center_y + h * 0.5f);
    target_->FillOpacityMask(logo->bitmap.Get(), solid_.Get(), D2D1_OPACITY_MASK_CONTENT_GRAPHICS, &destination, &source);
    target_->SetAntialiasMode(mode);
    return badge_width;
}

// Beside the focused tile, under the small ones: the platform badge and the game's name (the
// library: its number of games; a category's "Wszystkie": the category). It follows the tile
// while the row glides and fades in with every new focus.
// In the hub (`placed`: the tile at the corner) it stands beside the small cover, centred on it.
void Renderer::drawPsfiveLabel(const GameCard& card, const GameCard& placed) {
    const auto& game = card.game;
    const float alpha = smoothFade(detail_ * 2.5f) * card.opacity * std::clamp(context_->psfive_intro, 0.0f, 1.0f);
    if (alpha < 0.01f || !psfive_name_font_) return;
    const float hub = psfive_layout::hubEase(context_->psfive_corner);
    const float center = std::lerp(psfive_layout::labelCenter(context_->psfive_scale) + (card.y - psfive_layout::row_top),
                                   placed.y + placed.size * 0.5f, hub);
    const float right = viewport_.width - psfive_layout::bar_margin;
    // Where the next tile starts; at the corner, a little after the cover.
    float x = placed.x + placed.size + std::lerp(psfive_layout::focus_gap * context_->psfive_scale, 20.0f, hub);
    // The badge leaves as the cover heads for the corner; the name slides into its place.
    if (const float badge = psfive_layout::hubBadge(context_->psfive_corner); isGame(game) && !context_->hide_meta && badge > 0) {
        const auto platform = activePlatformName(game);
        if (!platform.empty()) {
            const float w = drawPsfiveBadge(platform, x, center, alpha * badge, badge > 0.01f);
            x += (w + 14) * smoothFade(badge);
        }
    }
    const std::wstring name = game.kind == GameKind::all ? std::wstring(tr(L"Biblioteka")) : game.name;
    // With every new focus the name slides in a little from the left as it fades in (as on the PS5).
    x -= 12.0f * (1.0f - smoothFade(detail_ * 2.5f)) * (1.0f - hub);
    if (game.kind==GameKind::explore) {
        const auto cursor=station_cards::pointer(hwnd_,viewport_.scale);
        const bool over=card.contains(cursor.x,cursor.y) && context_->quick_progress<.01f;
        const float hover=context_->player_motion?smoothHover(0x50530101u,over):float(over);
        // .tile-title uses 30px Regular, default tracking on a 1080px canvas.
        const float scale=25.f/30.f;
        D2D1_MATRIX_3X2_F saved;
        target_->GetTransform(&saved);
        target_->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale)*D2D1::Matrix3x2F::Translation(x,center)*saved);
        const float space=std::max(40.f,right-x)/scale;
        textLine(name,0,2,space,psfive_tab_idle_font_.Get(),gray(0,.5f*alpha));
        textLine(name,0,0,space,psfive_tab_idle_font_.Get(),gray(.88f+.12f*hover,alpha));
        target_->SetTransform(saved);
        return;
    }
    // A soft dark copy under the light name keeps it legible over a bright full-screen picture.
    textLine(name, x + 1, center + 1.5f, std::max(40.0f, right - x), psfive_name_font_.Get(), D2D1::ColorF(0, 0, 0, 0.6f * alpha));
    textLine(name, x, center, std::max(40.0f, right - x), psfive_name_font_.Get(), gray(0.98f, alpha));
    if (isGame(game) || context_->psfive_caption.empty()) return; // Library, categories, consoles: how many games.
    const float after = x + textAdvance(name, psfive_name_font_.Get()) + 16;
    if (after < right - 40) textLine(context_->psfive_caption, after, center, right - after, menu_font_.Get(), gray(0.72f, alpha));
}

// Right to left: the clock (optional), Menu (the quick bar) and Widgets (the right drawer).
static void drawStationSmile(ID2D1RenderTarget* target_, ID2D1SolidColorBrush* solid_, float x, float y,
                             float half, float light, float opacity) {
    const float corner=.31f*half;
    solid_->SetColor(D2D1::ColorF(.89f+.11f*light,.89f+.11f*light,.89f+.11f*light,opacity));
    target_->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x-half,y-half,x+half,y+half),corner,corner),solid_);
    const auto ink=D2D1::ColorF(0x303743,opacity);
    solid_->SetColor(ink);
    for (float side:{-1.f,1.f})
        target_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x+side*half*.33f,y-half*.24f),half*.078f,half*.113f),solid_);
    const float pen=half*.096f;
    auto smile=[&](float t) { return D2D1::Point2F(x+t*half*.44f,y+half*(.46f-.22f*t*t)); };
    auto a=smile(-1);
    for (int j=0;j<=20;++j) {
        const auto b=smile(j*.1f-1);
        if (j) target_->DrawLine(a,b,solid_,pen);
        target_->FillEllipse(D2D1::Ellipse(b,pen*.5f,pen*.5f),solid_);
        a=b;
    }
}

void Renderer::drawPsfiveTopBar() {
    using namespace psfive_layout;
    const float width = viewport_.width;
    const float opacity = context_->psfive_top_opacity * std::clamp(context_->psfive_intro, 0.0f, 1.0f) * hubBar(context_->psfive_corner);
    const bool with_clock = context_->psfive_clock_shown;
    if (opacity < 0.01f) { psfive_tab_rects_.clear(); return; } // Gone with the hub: nothing to click either.
    // One opacity for the whole row. Only the focused tab is bold while navigating;
    // otherwise the shown category is bold, including a named overflow category.
    // "Pasek kategorii": the library's strip in the middle (drawHomeTabs) instead of these tabs.
    static const std::vector<std::wstring> none;
    const auto& tabs = context_->home_tabs.empty() ? context_->psfive_tabs : none;
    psfive_tab_rects_.assign(tabs.size(), {});
    float x = tabs_left;
    const float available = (top_count > 0 ? topItem(0, width, with_clock).left : with_clock ? clock(width).left - clock_gap : width - bar_margin) - 48 - tabs_left;
    const float max_tab = tabs.empty() ? 0 : std::max(40.0f, (available - (tabs.size() - 1) * tab_gap) / tabs.size());
    // Measure tab rectangles first so the gliding glass pill can animate smoothly across tabs.
    std::vector<float> tab_x(tabs.size()), tab_w(tabs.size());
    int bold_index = -1;
    bool bold_focused = false;
    for (size_t i = 0; i < tabs.size() && psfive_tab_font_ && psfive_tab_idle_font_; ++i) {
        const bool shown = static_cast<int>(i) == context_->psfive_tab;
        const bool focused = static_cast<int>(i) == context_->psfive_tab_focus;
        const bool bold = context_->psfive_tab_focus >= 0 ? focused : shown;
        const wchar_t icon = i < context_->psfive_tab_glyphs.size() ? context_->psfive_tab_glyphs[i] : 0;
        const float w = icon ? 34.0f : std::min(max_tab, textAdvance(tabs[i], psfive_tab_font_.Get()));
        tab_x[i] = x;
        tab_w[i] = w;
        psfive_tab_rects_[i] = {x - 16, top_center - 25, x + w + 16, top_center + 25};
        if (bold) { bold_index = static_cast<int>(i); bold_focused = focused; }
        x += w + tab_gap;
    }
    if (bold_index >= 0) {
        auto pill_rect = D2D1::RectF(tab_x[static_cast<size_t>(bold_index)] - 16, top_center - 22,
                                     tab_x[static_cast<size_t>(bold_index)] + tab_w[static_cast<size_t>(bold_index)] + 16, top_center + 22);
        if (context_->psfive_tab_glide) {
            const auto& g = *context_->psfive_tab_glide;
            pill_rect = D2D1::RectF(g.left, top_center - 22, g.right, top_center + 22);
        }
        const auto shape = D2D1::RoundedRect(pill_rect, 22, 22);
        glassFill(glassPanel(shape, 12), D2D1::ColorF(0.16f, 0.17f, 0.19f, 0.78f), opacity);
        if (bold_focused) {
            Microsoft::WRL::ComPtr<ID2D1RoundedRectangleGeometry> outline;
            if (SUCCEEDED(factory_->CreateRoundedRectangleGeometry(shape, outline.GetAddressOf())))
                drawCoverOutline(outline.Get(), D2D1::ColorF(0.94f, 0.96f, 0.97f), opacity, true);
        }
    }
    for (size_t i = 0; i < tabs.size() && psfive_tab_font_ && psfive_tab_idle_font_; ++i) {
        const bool bold = static_cast<int>(i) == bold_index;
        auto* font = bold ? psfive_tab_font_.Get() : psfive_tab_idle_font_.Get();
        const wchar_t icon = i < context_->psfive_tab_glyphs.size() ? context_->psfive_tab_glyphs[i] : 0;
        const float tx = tab_x[i], w = tab_w[i];
        if (icon) { // Ikony zamiast nazw: the bold one in full, the others dimmed as the idle weight reads.
            desktopGlyph(icon, tx + w * 0.5f, top_center, 28.0f, gray(0.97f, opacity * (bold ? 1.0f : 0.62f)));
        } else {
            const auto ink = gray(0.97f, opacity * (bold ? 1.0f : 0.66f));
            if (i == context_->psfive_visible_tabs && textAdvance(tabs[i], font) > w) {
                // Keep the overflow affordance visible even when a long category name is clipped.
                const float dots = textAdvance(L"...", font);
                textLine(tabs[i].substr(0, tabs[i].size() - 3), tx, top_center, w - dots, font, ink);
                textLine(L"...", tx + w - dots, top_center, dots + 4, font, ink);
            } else textLine(tabs[i], tx, top_center, w + 4, font, ink);
        }
    }
    if (with_clock && !context_->psfive_clock.empty() && psfive_clock_font_) {
        const auto r = clock(width);
        textLine(context_->psfive_clock, r.left, top_center, r.right - r.left, psfive_clock_font_.Get(), gray(0.96f, opacity), DWRITE_TEXT_ALIGNMENT_TRAILING);
    }
    // Gliding white circle across Search, Notifications, Profile & Settings icons.
    if (context_->psfive_top >= 0) {
        const float at = std::clamp(context_->psfive_top_glide.value_or(static_cast<float>(context_->psfive_top)), 0.0f, static_cast<float>(top_count - 1));
        const int lo = static_cast<int>(std::floor(at));
        const int hi = std::min(top_count - 1, lo + 1);
        const auto r0 = topItem(lo, width, with_clock), r1 = topItem(hi, width, with_clock);
        const float cx = std::lerp((r0.left + r0.right) * 0.5f, (r1.left + r1.right) * 0.5f, at - static_cast<float>(lo));
        const float cy = (r0.top + r0.bottom) * 0.5f;
        brush(buttonFill(opacity));
        target_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), icon_radius, icon_radius), solid_.Get());
    }
    for (int i = 0; i < top_count; ++i) {
        const auto r = topItem(i, width, with_clock);
        const float cx = (r.left + r.right) * 0.5f, cy = (r.top + r.bottom) * 0.5f;
        const float focus_weight = context_->psfive_top >= 0
            ? std::clamp(1.0f - std::abs(static_cast<float>(i) - context_->psfive_top_glide.value_or(static_cast<float>(context_->psfive_top))), 0.0f, 1.0f)
            : 0.0f;
        const auto ink = buttonInk(focus_weight, true, opacity);
        if (i == top_profile) {
            const bool over = station_cards::pointer(hwnd_,viewport_.scale).inside(cx,cy,icon_radius);
            const float hover = context_->player_motion ? smoothHover(0x50530102u,over) : float(over);
            const float light = std::max(focus_weight,hover);
            const float radius = 19.f + 3.f*light;
            const auto circle = D2D1::Ellipse(D2D1::Point2F(cx,cy),radius,radius);
            brush(D2D1::ColorF(0x303743,opacity));
            target_->FillEllipse(circle,solid_.Get());
            const int index = context_->player_index;
            auto* photo = context_->player_avatars && index>=0 && index<8
                ? dialogImage(player_images_[index],context_->player_avatars[index]) : nullptr;
            if (photo) fillPoster(*photo,D2D1::RectF(cx-radius,cy-radius,cx+radius,cy+radius),radius,opacity,false,nullptr);
            else drawStationSmile(target_.Get(),solid_.Get(),cx,cy,radius*.61f,light,opacity);
            brush(gray(1,opacity*(.65f+.35f*light)));
            target_->DrawEllipse(circle,solid_.Get(),1.4f+light);
            continue;
        }
        const wchar_t glyph = i == top_search ? L'\xE721' : i == top_notifications ? L'\xEA8F' : L'\xE713';
        desktopGlyph(glyph, cx, cy, 22.0f, ink);
        if (i == top_notifications && (context_->notifications_unread > 0 || context_->notifications_dnd)) {
            const auto dot_ink = context_->notifications_unread > 0 ? uiAccent(opacity) : D2D1::ColorF(0.96f, 0.72f, 0.24f, opacity);
            brush(dot_ink);
            target_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx + 11.0f, cy - 11.0f), 4.5f, 4.5f), solid_.Get());
        }
    }
}

void Renderer::drawPsfiveMoreMenu() {
    if (!context_->categories || context_->categories->size() <= context_->psfive_visible_tabs) return;
    const float alpha = smoothFade(context_->category_menu_progress);
    if (alpha < 0.004f) return;
    const auto layout = psfiveMoreMenu(context_->categories->size(), context_->psfive_visible_tabs);
    const auto r = layout.revealed(context_->category_menu_progress);
    const auto shape = D2D1::RoundedRect(D2D1::RectF(r.left, r.top, r.right, r.bottom), 18, 18);
    const auto glass = glassPanel(shape);
    glassFill(glass, D2D1::ColorF(0.08f, 0.085f, 0.10f, 0.94f), alpha);
    const float bottom = r.bottom - layout.padding;
    target_->PushAxisAlignedClip(D2D1::RectF(r.left + 6, layout.top(), r.right - 6, bottom), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    const float selected = std::clamp(context_->psfive_menu_glide.value_or(static_cast<float>(context_->category_cursor)),
        static_cast<float>(context_->psfive_visible_tabs), static_cast<float>(context_->categories->size() - 1));
    const float highlight = layout.top() + (selected - static_cast<float>(context_->psfive_visible_tabs)) * layout.row_height - context_->category_scroll;
    brush(gray(1, 0.16f * alpha));
    target_->FillRoundedRectangle(pill(D2D1::RectF(r.left + 8, highlight + 2, r.right - 8, highlight + layout.row_height - 2)), solid_.Get());
    for (size_t i = context_->psfive_visible_tabs; i < context_->categories->size(); ++i) {
        const float y = layout.rowTop(static_cast<int>(i), context_->category_scroll);
        if (y + layout.row_height <= layout.top() || y >= bottom) continue;
        const bool focused = static_cast<int>(i) == context_->category_cursor;
        if (i == context_->active_category) {
            brush(gray(0.97f, alpha));
            target_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(r.left + 18, y + layout.row_height * 0.5f), 3, 3), solid_.Get());
        }
        textLine((*context_->categories)[i], r.left + 30, y + layout.row_height * 0.5f, r.right - r.left - 48,
                 menu_font_.Get(), gray(focused ? 0.98f : 0.76f, alpha));
    }
    target_->PopAxisAlignedClip();
    const float cx = r.right - 20;
    if (context_->category_scroll > 0.5f) {
        line(cx - 4, r.top + 6, cx, r.top + 3, gray(0.9f, alpha), 1.5f);
        line(cx, r.top + 3, cx + 4, r.top + 6, gray(0.9f, alpha), 1.5f);
    }
    if (alpha > 0.98f && context_->category_scroll < layout.maxScroll() - 0.5f) {
        line(cx - 4, r.bottom - 6, cx, r.bottom - 3, gray(0.9f, alpha), 1.5f);
        line(cx, r.bottom - 3, cx + 4, r.bottom - 6, gray(0.9f, alpha), 1.5f);
    }
}

// Over "Graj" / "…", left-aligned with them: the game's logo, or its title in large type when it
// has none. It rises with the buttons over the quick bar and fades with a new focus.
void Renderer::drawPsfiveLogo(float lift) {
    if (selected_ >= cards_->size() || !isGame((*cards_)[selected_].game)) return;
    const float width = viewport_.width, bottom = psfive_layout::logoBottom(viewport_.height, lift, context_->psfive_raise, context_->psfive_summary_shown && context_->psfive_corner>.001f);
    const float left = psfive_layout::anchorX(context_->psfive_scale);
    const float fade = smoothFade(detail_) * (1.0f - smoothFade(context_->quick_progress));
    if (auto box = cornerLogoRect(std::min(psfive_layout::logo_width, width * 0.4f), psfive_layout::logo_height, left, bottom); !context_->title_text && box) {
        const float w = box->right - box->left;
        const float shift = (1.0f - fade) * 8.0f;
        drawCornerLogo(D2D1::RectF(left, box->top + shift, left + w, box->bottom + shift)); // Left-aligned instead of right.
        return;
    }
    const auto& logo = logos_[selected_];
    if (!context_->title_text && (logo.bitmap || logo.decoding || context_->logo_pending)) return; // Wait for the lookup and the decode.
    if (fade < 0.01f) return;
    text((*cards_)[selected_].game.name, left, bottom - 76 + (1.0f - fade) * 10.0f, std::min(width * 0.5f, width - left - 64), 76,
         hero_font_.Get(), gray(0.97f, fade));
}

std::wstring Renderer::shortSummary(const std::wstring& description, float width, IDWriteTextFormat* font, int lines) {
    if (description.empty() || !font || width <= 0) return {};
    if (summary_fit_.font == font && summary_fit_.width == width && summary_fit_.source == description) return summary_fit_.text;
    // One line of text: the whitespace and line breaks of a store page collapsed.
    std::wstring flat;
    for (const wchar_t c : description) {
        const bool space = c == L' ' || c == L'\n' || c == L'\r' || c == L'\t' || c == 0xA0;
        if (space) { if (!flat.empty() && flat.back() != L' ') flat += L' '; }
        else flat += c;
    }
    while (!flat.empty() && flat.back() == L' ') flat.pop_back();
    // Its first sentences while they stay short (the first one always).
    std::wstring text;
    for (size_t at = 0; at < flat.size();) {
        size_t end = flat.find_first_of(L".!?", at);
        while (end != std::wstring::npos && end + 1 < flat.size() && flat[end + 1] != L' ') end = flat.find_first_of(L".!?", end + 1);
        const size_t stop = end == std::wstring::npos ? flat.size() : end + 1;
        if (!text.empty() && stop > 170) break;
        text = flat.substr(0, stop);
        at = stop;
        while (at < flat.size() && flat[at] == L' ') ++at;
    }
    // Then cut word by word to the lines it has, ending in "…".
    const float line = typeMetrics(font).line;
    const auto fits = [&](const std::wstring& value) { return paragraph(value, 0, 0, width, font, {}, lines + 1, false) <= line * lines + 0.5f; };
    if (!fits(text)) {
        std::wstring cut = text;
        while (!cut.empty()) {
            const size_t space = cut.find_last_of(L' ');
            cut.erase(space == std::wstring::npos ? 0 : space);
            while (!cut.empty() && (cut.back() == L',' || cut.back() == L';' || cut.back() == L':' || cut.back() == L' ')) cut.pop_back();
            if (cut.empty() || fits(cut + L"…")) break;
        }
        text = cut.empty() ? std::wstring{} : cut + L"…";
    }
    summary_fit_ = {description, width, font, text};
    return text;
}

// Krótki opis (Ustawienia → PSfive): between the logo, standing higher, and the buttons, as on the PS5.
void Renderer::drawPsfiveSummary(float lift) {
    if (!context_->psfive_summary_shown || context_->psfive_summary.empty() || selected_ >= cards_->size() || !isGame((*cards_)[selected_].game)) return;
    const float fade = smoothFade(detail_) * (1.0f - smoothFade(context_->quick_progress));
    if (fade < 0.01f) return;
    const float left = psfive_layout::anchorX(context_->psfive_scale);
    const float width = std::min(psfive_layout::summary_width, viewport_.width - left - 64);
    const auto summary = shortSummary(context_->psfive_summary, width, psfive_summary_font_.Get(), 2);
    const float top = psfive_layout::summaryTop(viewport_.height, lift, context_->psfive_raise) + (1.0f - fade) * 8.0f;
    paragraph(summary, left + 1, top + 1.5f, width, psfive_summary_font_.Get(), D2D1::ColorF(0, 0, 0, 0.55f * fade), 2);
    paragraph(summary, left, top, width, psfive_summary_font_.Get(), gray(0.97f, fade), 2);
}

// "Graj" (the game's primary action) and "…" (its menu) on grey frosted glass: the background
// under them blurred and greyed. The focused one is white with dark ink, the white pill gliding
// between them (ViewContext::psfive_action_glide). Both rise over the quick bar while it is open.
void Renderer::drawPsfiveButtons(bool /*frost*/) {
    if (selected_ >= cards_->size()) return;
    const auto& game = (*cards_)[selected_].game;
    if (!isGame(game) || game.kind == GameKind::catalog) return;
    const float height = viewport_.height, scale = context_->psfive_scale;
    const float lift = smoothFade(context_->quick_progress), raise = context_->psfive_raise;
    const float rise = psfive_layout::quick_lift * lift + raise; // The glide below has neither.
    // The quick bar takes the focus: the white pill fades while it is open (and returns after).
    const int focus = lift < 0.5f ? context_->psfive_action : -1;
    const float pill_alpha = 1.0f - lift;
    const auto play_rect = psfive_layout::action(0, height, scale, lift, raise), more_rect = psfive_layout::action(1, height, scale, lift, raise);
    // The reference uses translucent white idle buttons without a blur pass.
    const D2D1_ROUNDED_RECT pills[] = {pill(box(play_rect)), pill(box(more_rect))};
    for (const auto& shape:pills) {
        brush(gray(1,.059f));
        target_->FillRoundedRectangle(shape,solid_.Get());
    }
    if (context_->psfive_action >= 0 && pill_alpha > 0.004f) {
        auto r = psfive_layout::action(context_->psfive_action, height, scale, lift, raise);
        if (context_->psfive_action_glide) {
            const auto& glide = *context_->psfive_action_glide;
            r = {glide.left, glide.top - rise, glide.right, glide.bottom - rise};
        }
        // The focused pill a touch larger (as on the PS5), pressed in for a moment as the game starts.
        const float press = std::sin(std::clamp(context_->launch_progress * 5.0f, 0.0f, 1.0f) * 3.14159265f);
        const float grow = 1.035f - 0.07f * press;
        const float cx = (r.left + r.right) * 0.5f, cy = (r.top + r.bottom) * 0.5f;
        const float hw = (r.right - r.left) * 0.5f * grow, hh = (r.bottom - r.top) * 0.5f * grow;
        r = {cx - hw, cy - hh, cx + hw, cy + hh};
        drawButtonFocus(box(r), pill_alpha);
    }
    const auto ink = [&](int i, bool enabled) {
        return buttonInk(focus == i ? 1.0f : 0.0f, enabled, 1.0f);
    };
    const auto play = psfive_layout::action(0, height, scale, lift, raise);
    // In place of the large "Pobieranie w Steam" label: a small status above a thin track.
    if (!drawInstallProgress(game, box(play), ink(0, true), focus == 0 ? gray(0.05f, 0.15f) : gray(1, 0.20f), settings_body_font_.Get()))
        text(context_->primary_action, play.left + 18, play.top, play.right - play.left - 36, play.bottom - play.top,
             psfive_button_font_.Get(), ink(0, context_->primary_enabled));
    const auto more = psfive_layout::action(1, height, scale, lift, raise);
    brush(ink(1, true));
    const float cx = (more.left + more.right) * 0.5f, cy = (more.top + more.bottom) * 0.5f;
    for (int dot = -1; dot <= 1; ++dot)
        target_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx + dot * 14.0f, cy), 3.3f, 3.3f), solid_.Get());
}

void Renderer::drawPsfiveFrame(float x, float y, float size, D2D1_COLOR_F, float alpha) {
    const float out = psfive_layout::frame_gap + psfive_layout::frame_width * 0.5f;
    const auto shape = tileShape(D2D1::RectF(x - out, y - out, x + size + out, y + size + out), tile_shape_);
    if (!shape) return;
    brush(gray(1,alpha));
    target_->DrawGeometry(shape.Get(),solid_.Get(),psfive_layout::frame_width);
}

void Renderer::drawStationSky() {
    const float w=viewport_.width,h=viewport_.height;
    const auto rect=D2D1::RectF(0,0,w,h);
    const float t=context_->player_motion?context_->station_time:0.f;
    const int frame=static_cast<int>(t*20);
    const auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
    using station::Light;
    using station::Dust;
    if (!station_light_ || station_frame_!=frame) {
        static thread_local Light light;
        auto pixels=light.frame(frame*.05f);
        const auto hr=station_light_?station_light_->CopyFromMemory(nullptr,pixels,4*Light::width):
            target_->CreateBitmap(D2D1::SizeU(Light::width,Light::height),pixels,4*Light::width,props,station_light_.GetAddressOf());
        if (SUCCEEDED(hr)) station_frame_=frame;
    }
    if (station_light_) target_->DrawBitmap(station_light_.Get(),rect);
    else { brush(D2D1::ColorF(0x101421)); target_->FillRectangle(rect,solid_.Get()); }
    if (context_->screen==ScreenMode::settings && !context_->players) return;
    static const Dust dust;
    if (!station_dust_ && FAILED(target_->CreateBitmap(D2D1::SizeU(3*Dust::side,Dust::side),dust.atlas.data(),
        12*Dust::side,props,station_dust_.GetAddressOf()))) return;
    const float fade=context_->players && context_->station.exit>=0 ? 1-std::min(1.f,context_->station.exit/.36f):1.f;
    for (const auto& g:dust.grains) {
        const float phase=std::fmod(g.phase+g.speed*t,1.f);
        const float a=std::sin(phase*3.14159265f);
        const float u=g.x+g.sway*std::sin(phase*6.283185f+g.x*18);
        const float v=.83f-.185f*u+g.y+.04f*std::sin(5*u+phase*2)-.075f*(phase-.5f);
        const float x=w*u,y=h*v,r=g.r*std::min(w/1600.f,h/900.f);
        float sx=static_cast<float>(g.layer*Dust::side);
        target_->DrawBitmap(station_dust_.Get(),D2D1::RectF(x-r,y-r,x+r,y+r),
            fade*a*a*g.opacity*(g.layer==0?1.f:.65f),D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
            D2D1::RectF(sx,0,sx+Dust::side,Dust::side));
    }
}

void Renderer::drawPlayers() {
    const auto& names=*context_->players;
    auto avatar=[&](int index,float x,float y,float radius,float opacity) {
        if (!context_->player_avatars || index<0 || index>=8) return false;
        const auto& bytes=context_->player_edit && index==context_->player_focus ?
            context_->player_draft : context_->player_avatars[index];
        auto* pic=dialogImage(player_images_[index],bytes);
        if (!pic) return false;
        fillPoster(*pic,D2D1::RectF(x-radius,y-radius,x+radius,y+radius),radius,opacity,false,nullptr);
        return true;
    };
    const float w=viewport_.width,h=viewport_.height;
    if (context_->player_edit) {
        if (context_->ps_style) drawStationSky();
        brush(gray(.025f,context_->ps_style?.45f:1.f));
        target_->FillRectangle(D2D1::RectF(0,0,w,h),solid_.Get());
        const auto e = player_editor::layout(w,h);
        const float cx=w*.5f, cy=e.center-1.6f*e.step, radius=e.step;
        const int index=context_->player_focus;
        const auto label=[&](const std::wstring& text,float y,IDWriteTextFormat* font,float tone) {
            textLine(text,cx-e.half+10,y,2*e.half-20,font,gray(tone,1),DWRITE_TEXT_ALIGNMENT_CENTER);
        };
        label(index==int(names.size())?L"Новый профиль":L"Изменить профиль",e.center-3.35f*e.step,category_font_.Get(),1);
        brush(gray(.3f,.6f));
        const auto disk=D2D1::Ellipse(D2D1::Point2F(cx,cy),radius,radius);
        target_->FillEllipse(disk,solid_.Get());
        if (!avatar(index,cx,cy,radius,1)) drawStationSmile(target_.Get(),solid_.Get(),cx,cy,radius*.57f,1,1);
        brush(gray(1,.7f));
        target_->DrawEllipse(disk,solid_.Get(),1.5f);
        const std::wstring rows[] = {context_->player_text.empty()?L"Ввести имя":context_->player_text,
                                    L"Выбрать аватар",L"Сохранить",L"Отмена"};
        const bool typing=context_->keyboard && context_->keyboard->open;
        for (int i=0;i<(typing?1:4);++i) {
            const bool focus=i==context_->player_field;
            const float y=e.row(i), dy=e.step*.42f;
            const auto card=D2D1::RoundedRect(D2D1::RectF(cx-e.half,y-dy,cx+e.half,y+dy),dy,dy);
            brush(gray(1,focus?.97f:.10f));
            target_->FillRoundedRectangle(card,solid_.Get());
            label(rows[i],y,menu_font_.Get(),focus?.05f:1.f);
        }
        label(context_->player_error.empty()?std::to_wstring(context_->player_text.size())+L" / 20":context_->player_error,
              e.center-.30f*e.step,settings_body_font_.Get(),.95f);
        return;
    }
    const float gap=context_->ps_style?station_cards::gap(w,h):std::min(290.f,w*.32f);
    if (context_->ps_style) {
        const auto& m=context_->station;
        const float age=context_->player_motion?m.age:10.f;
        const bool leaving=context_->player_motion && m.exit>=0;
        const float out=leaving?m.exit:0.f;
        auto fade=[](float t){ t=std::clamp(t,0.f,1.f); return t*t*(3-2*t); };
        const float gone=fade((out-.125f)/.19f), hide=fade(out/.105f);
        // Blend the picker over Home when opened from the avatar. Keep the startup fade.
        const bool fromProfile = context_->psfive_top == psfive_layout::top_profile;
        const bool blend = fromProfile && age < .32f && !leaving;
        if (blend) target_->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(),nullptr,
            D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,D2D1::IdentityMatrix(),fade(age/.32f)),nullptr);
        drawStationSky();
        if (!fromProfile && age<.55f) {
            brush(gray(0,1-fade(age/.55f)));
            target_->FillRectangle(D2D1::RectF(0,0,w,h),solid_.Get());
        }
        auto caption=[&](const std::wstring& s,float x,float y,float width,IDWriteTextFormat* font,float a) {
            if (a>.002f) textLine(s,x-width*.5f,y,width,font,gray(1,a),DWRITE_TEXT_ALIGNMENT_CENTER);
        };
        const float labels=fade((age-.75f)/.49f);
        const float y=station_cards::center(h);
        const auto cursor=station_cards::pointer(hwnd_,viewport_.scale);
        const float unit=std::clamp(h/900.f,1.f,1.42f);
        if (!context_->psfive_clock.empty()) textLine(context_->psfive_clock,w-236,60,172,psfive_clock_font_.Get(),
            gray(.95f,fade((age-.55f)/.35f)*(1-gone)),DWRITE_TEXT_ALIGNMENT_TRAILING);
        caption(L"Добро пожаловать в GAME STATION",w*.5f,y-295*unit,w-48,
            w<1100?psfive_name_font_.Get():hero_font_.Get(),fade((age-.1f)/.32f)*(1-gone));
        caption(context_->player_edit?L"Имя профиля":L"Кто играет?",w*.5f,y-234*unit,w-48,
            psfive_summary_font_.Get(),.75f*labels*(1-gone));
        const int count=static_cast<int>(names.size()), selected=context_->player_focus;
        const float center=context_->player_motion?m.offset:static_cast<float>(selected==count?-1:selected);
        for(int i=count<8?-1:0;i<count;++i) {
            const int idx=i<0?count:i;
            const bool active=selected==idx;
            const float entry=age-.2f-std::min(4,std::abs(i-int(m.target)+1))*.075f;
            const float arrive=StationMotion::ease(entry/.4f);
            const float pop=.13f+.87f*StationMotion::ease(entry/.35f);
            const float focus=m.power?0:std::max(0.f,1-std::abs(i-center))*StationMotion::ease((age-.8f)/.4f);
            const float shift=active?0:(i<center?-1.f:1.f)*92.f*StationMotion::ease(out/.14f);
            const float x=w*.5f+(i-center)*gap+(i<center?75.f:92.f)*(1-arrive)+shift;
            const float opacity=arrive*(active?1-gone:1-fade(out/.1f));
            const float scale=active?1+.24f*StationMotion::ease(out/.15f):1-.68f*fade(out/.14f);
            const float baseRadius=gap*station_cards::radius*std::lerp(station_cards::idle,1.f,focus)*pop*scale;
            const bool over=!leaving && !m.power && cursor.inside(x,y,baseRadius);
            const float hover=context_->player_motion?smoothHover(0x50530000u+idx,over):float(over);
            const float r=baseRadius*(1+.045f*hover);
            if (x+r<0 || x-r>w || opacity<.001f) continue;
            const float light=std::max(focus,hover);
            const auto disc=D2D1::Ellipse(D2D1::Point2F(x,y),r,r);
            const auto bounds=D2D1::RoundedRect(D2D1::RectF(x-r,y-r,x+r,y+r),r,r);
            const auto tint=i<0?gray(1,.09f+hover*.07f):D2D1::ColorF(0x46505f,.53f+.16f*light);
            if (glass_level_>.01f && light>.001f)
                glassFill(glassPanel(bounds,16),tint,opacity);
            else {
                brush(D2D1::ColorF(tint.r,tint.g,tint.b,tint.a*opacity));
                target_->FillEllipse(disc,solid_.Get());
            }
            brush(gray(1,(.11f+.14f*light)*opacity));
            target_->DrawEllipse(disc,solid_.Get(),1);
            if (light>.001f && !leaving) {
                const float ring=StationMotion::ease((age-.98f)/.22f);
                const float radius=r*(1.12f-.12f*ring)+gap*(6.5f/352.f);
                const auto edge=D2D1::Ellipse(disc.point,radius,radius);
                for (int band=1;band<=5;++band) {
                    brush(D2D1::ColorF(0xe3e5ff,opacity*ring*light*(.043f+.036f*hover)/band));
                    target_->DrawEllipse(edge,solid_.Get(),gap*.028f*band);
                }
                brush(gray(1,opacity*ring*std::max(focus,.68f*hover)));
                target_->DrawEllipse(edge,solid_.Get(),gap*(3.f/352.f));
            }
            if (i<0 && !(active && context_->player_edit)) {
                line(x-r*.21f,y,x+r*.21f,y,gray(1,opacity),7*pop);
                line(x,y-r*.21f,x,y+r*.21f,gray(1,opacity),7*pop);
            } else if (!avatar(idx,x,y,std::max(1.f,r-3),opacity)) {
                // Fall back to the smile only for missing or unreadable avatars.
                drawStationSmile(target_.Get(),solid_.Get(),x,y,.575f*r,light,opacity);
            }
            auto name=i<0?std::wstring(L"Добавить"):names[i];
            caption(name,x,y+gap*station_cards::name,gap-12,psfive_name_font_.Get(),
                    labels*(1-hide)*std::lerp(i<0?.53f:.78f,1.f,light));
            if (active && !m.power && i>=0) {
                const float a=labels*(1-hide)*focus;
                drawControllerIcon(x-16,y-gap*.54f-16,32,gray(1,a));
                caption(L"Изменить профиль",x,y+gap*station_cards::options,gap-12,menu_font_.Get(),a);
            }
        }
        const float footer=labels*(1-gone);
        const auto power=D2D1::Ellipse(D2D1::Point2F(w*.5f,h-56),31,31);
        brush(gray(1,footer*(m.power?.22f:.09f))); target_->FillEllipse(power,solid_.Get());
        if (m.power) { brush(gray(1,footer)); target_->DrawEllipse(power,solid_.Get(),2); }
        desktopGlyph(L'\xE7E8',w*.5f,h-56,26,gray(1,footer));
        if (context_->hint_device!=HintDevice::keyboard)
            caption(context_->player_edit?L"Y   Аватар     A   Сохранить":L"X   Изменить     A   Выбрать",w-170,h-45,310,menu_font_.Get(),footer);
        if (!context_->player_error.empty()) caption(context_->player_error,w*.5f,h-120,w-48,menu_font_.Get(),1);
        if (blend) target_->PopLayer();
        return;
    }
    { brush(D2D1::ColorF(0x13161c)); target_->FillRectangle(D2D1::RectF(0,0,w,h),solid_.Get()); }
    auto label=[&](const std::wstring& s,float x,float y,float width,IDWriteTextFormat* font,float alpha=1.f) {
        textLine(s,x-width*.5f,y,width,font,gray(1,alpha),DWRITE_TEXT_ALIGNMENT_CENTER);
    };
    const int count=static_cast<int>(names.size()), selected=context_->player_focus;

    label(L"Добро пожаловать в GAME STATION",w*.5f,h*.17f,w-48,w<1100?psfive_name_font_.Get():hero_font_.Get());
    label(context_->player_edit?L"Имя профиля":L"Кто играет?",w*.5f,h*.25f,w-48,menu_font_.Get(),.82f);
    const unsigned colors[]={0x3241b8,0x236e78,0x9a415a,0x624395,0x9b5728,0x356241,0x385d8e,0x853975};
    for(int i=-1;i<count;++i) {
        if(i<0 && count>=8) continue;
        const int idx=i<0?count:i;
        const int slot=selected==count?-1:selected;
        float x=w*.5f+gap*(i-slot), y=h*.50f;
        if(x<gap*.42f || x>w-gap*.42f) continue;
        const bool active=selected==idx;
        const float r=gap*(active?.406f:.30f);
        auto disc=D2D1::Ellipse(D2D1::Point2F(x,y),r,r);
        brush(i<0?gray(1,.11f):D2D1::ColorF(colors[i],active?1.f:.8f)); target_->FillEllipse(disc,solid_.Get());
        if (active) {
            brush(gray(1,.98f)); target_->DrawEllipse(disc,solid_.Get(),7);
            brush(gray(1,.44f)); target_->DrawEllipse(D2D1::Ellipse(disc.point,r+12,r+12),solid_.Get(),1.7f);
        }
        if(avatar(idx,x,y,r-3,active?1.f:.8f)) { /* photo */ }
        else if(i<0) {
            line(x-r*.28f,y,x+r*.28f,y,gray(1),7);
            line(x,y-r*.28f,x,y+r*.28f,gray(1),7);
        } else {
            brush(gray(1,.94f)); target_->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x,y-r*.18f),r*.21f,r*.21f),solid_.Get());
            target_->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x-r*.39f,y+r*.09f,x+r*.39f,y+r*.40f),r*.16f,r*.16f),solid_.Get());
        }
        auto name=i<0?std::wstring(L"Добавить"):names[i];
        label(name,x,y+gap*.56f,gap-12,menu_font_.Get(),active?1.f:.74f);
    }
    if (selected<count)
        label(L"Изменить профиль",w*.5f,h*.5f+gap*.69f,w-32,menu_font_.Get());
    if (!context_->player_error.empty()) label(context_->player_error,w*.5f,h*.92f,w-36,settings_body_font_.Get());
}

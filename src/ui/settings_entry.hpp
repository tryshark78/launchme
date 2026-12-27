#pragma once

// Keep the background stationary. Only the incoming page slides over it.
struct SettingsEntry {
    ID2D1RenderTarget* target;
    D2D1::Matrix3x2F base;
    SettingsEntry(ID2D1RenderTarget* canvas,float t,float direction) : target(t<1 ? canvas : nullptr) {
        if (!target) return;
        target->GetTransform(&base);
        const float rest=(1-t)*(1-t)*(1-t);
        target->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(),nullptr,
            D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,D2D1::IdentityMatrix(),1-rest),nullptr);
        target->SetTransform(D2D1::Matrix3x2F::Translation(direction*32*rest,8*rest)*base);
    }
    ~SettingsEntry() {
        if (!target) return;
        target->SetTransform(base);
        target->PopLayer();
    }
};

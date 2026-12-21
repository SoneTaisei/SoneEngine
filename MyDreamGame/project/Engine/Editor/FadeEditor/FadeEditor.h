#pragma once
#ifdef USE_IMGUI
#include <string>
#include <imgui.h>
#include "Effect/Fade/FadePreset.h"

/// <summary>
/// フェード演出のプリセット作成・調整・リアルタイムテストを行うImGuiエディター
/// </summary>
class FadeEditor {
public:
    FadeEditor() = default;
    ~FadeEditor() = default;

    void Initialize();
    void Update(float deltaTime);
    void DrawUI(bool* pOpen = nullptr);

    bool IsShouldFocusWindow() const { return shouldFocusWindow_; }
    void SetShouldFocusWindow(bool focus) { shouldFocusWindow_ = focus; }

private:
    void DrawEasingCurveGraph(const char* label, EasingType type, float width, float height, ImU32 lineColor, float highlightT = -1.0f);
    void SetStatusMessage(const std::string& msg, float duration = 3.0f);

    int selectedIndex_ = 0;
    int tagFilterIndex_ = 0; // 0: すべて, 1: Scene, 2: Death

    bool manualPreview_ = false;
    float manualProgress_ = 0.5f;

    char nameBuf_[128] = "";
    char tagBuf_[64] = "";

    std::string statusMessage_;
    float statusTimer_ = 0.0f;
    bool shouldFocusWindow_ = false;
};
#endif

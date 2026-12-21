#include "FadeController.h"
#include <algorithm>
#include "Renderer/DirectXCommon/DirectXCommon.h"

FadeController* FadeController::GetInstance() {
    static FadeController instance;
    return &instance;
}

void FadeController::Initialize(DirectXCommon* dxCommon) {
    renderer_ = std::make_unique<FadeRenderer>();
    renderer_->Initialize(dxCommon);
}

void FadeController::Finalize() {
    Stop();
    if (renderer_) {
        renderer_->Finalize();
        renderer_.reset();
    }
}

void FadeController::Play(
    const std::string& presetName,
    std::function<void()> onMidpoint,
    std::optional<std::array<float, 2>> overrideCenter) {
    const FadePreset* found = FadePresetManager::GetInstance()->FindByName(presetName);
    if (found) {
        PlayPreset(*found, std::move(onMidpoint), overrideCenter);
    } else {
        FadePreset fallback;
        PlayPreset(fallback, std::move(onMidpoint), overrideCenter);
    }
}

void FadeController::PlayByTag(
    const std::string& tag,
    FadePickMode pickMode,
    std::function<void()> onMidpoint,
    std::optional<std::array<float, 2>> overrideCenter) {
    const FadePreset* picked = FadePresetManager::GetInstance()->PickByTag(tag, pickMode);
    if (picked) {
        PlayPreset(*picked, std::move(onMidpoint), overrideCenter);
    } else {
        FadePreset fallback;
        PlayPreset(fallback, std::move(onMidpoint), overrideCenter);
    }
}

void FadeController::PlayPreset(
    const FadePreset& preset,
    std::function<void()> onMidpoint,
    std::optional<std::array<float, 2>> overrideCenter) {
    manualPreviewEnabled_ = false;
    activePreset_ = preset;
    if (overrideCenter.has_value()) {
        activePreset_.center = *overrideCenter;
    }

    onMidpointCallback_ = std::move(onMidpoint);
    midpointInvoked_ = false;
    timer_ = 0.0f;

    if (activePreset_.fadeOutDuration <= 0.0f) {
        progress_ = 1.0f;
        InvokeMidpointCallback();
        if (activePreset_.holdDuration > 0.0f) {
            playState_ = FadePlayState::Hold;
        } else if (activePreset_.fadeInDuration > 0.0f) {
            playState_ = FadePlayState::FadeIn;
        } else {
            playState_ = FadePlayState::None;
            progress_ = 0.0f;
        }
    } else {
        progress_ = 0.0f;
        playState_ = FadePlayState::FadeOut;
    }
}

void FadeController::StartFadeIn(const std::string& presetName) {
    manualPreviewEnabled_ = false;
    if (!presetName.empty()) {
        if (const FadePreset* found = FadePresetManager::GetInstance()->FindByName(presetName)) {
            activePreset_ = *found;
        }
    }

    onMidpointCallback_ = nullptr;
    midpointInvoked_ = true;
    timer_ = 0.0f;

    if (activePreset_.fadeInDuration <= 0.0f) {
        playState_ = FadePlayState::None;
        progress_ = 0.0f;
    } else {
        playState_ = FadePlayState::FadeIn;
        progress_ = 1.0f;
    }
}

void FadeController::StartFadeInByTag(const std::string& tag, FadePickMode pickMode) {
    manualPreviewEnabled_ = false;
    if (const FadePreset* picked = FadePresetManager::GetInstance()->PickByTag(tag, pickMode)) {
        activePreset_ = *picked;
    } else {
        activePreset_ = FadePreset{};
    }
    StartFadeIn();
}

void FadeController::StartFadeInWithDuration(float duration) {
    manualPreviewEnabled_ = false;
    if (const FadePreset* picked = FadePresetManager::GetInstance()->PickByTag("Scene", FadePresetManager::GetInstance()->GetScenePickMode())) {
        activePreset_ = *picked;
    } else {
        activePreset_ = FadePreset{};
    }
    activePreset_.fadeInDuration = duration;
    StartFadeIn();
}

void FadeController::Stop() {
    playState_ = FadePlayState::None;
    timer_ = 0.0f;
    progress_ = 0.0f;
    normalizedPhaseTime_ = 0.0f;
    onMidpointCallback_ = nullptr;
    midpointInvoked_ = false;
    manualPreviewEnabled_ = false;
}

void FadeController::PlayPreview(const FadePreset& preset) {
    PlayPreset(preset, nullptr, std::nullopt);
}

void FadeController::SetManualPreview(bool enabled, const FadePreset& preset, float progress) {
    manualPreviewEnabled_ = enabled;
    if (enabled) {
        playState_ = FadePlayState::None;
        manualPreviewPreset_ = preset;
        manualPreviewProgress_ = std::clamp(progress, 0.0f, 1.0f);
    }
}

void FadeController::InvokeMidpointCallback() {
    if (midpointInvoked_) return;
    midpointInvoked_ = true;
    if (onMidpointCallback_) {
        auto cb = std::move(onMidpointCallback_);
        onMidpointCallback_ = nullptr;
        cb();
    }
}

void FadeController::Update(float unscaledDt, float scaledDt) {
    if (manualPreviewEnabled_ || playState_ == FadePlayState::None) {
        return;
    }

    float dt = activePreset_.useUnscaledTime ? unscaledDt : scaledDt;
    dt = (std::max)(dt, 0.0f);
    timer_ += dt;

    if (playState_ == FadePlayState::FadeOut) {
        float dur = activePreset_.fadeOutDuration;
        float t = (dur > 0.0f) ? std::clamp(timer_ / dur, 0.0f, 1.0f) : 1.0f;
        normalizedPhaseTime_ = t;
        progress_ = std::clamp(Easing::Evaluate(activePreset_.fadeOutEasing, t), 0.0f, 1.0f);

        if (t >= 1.0f) {
            progress_ = 1.0f;
            timer_ = 0.0f;
            normalizedPhaseTime_ = 0.0f;
            InvokeMidpointCallback();

            if (activePreset_.holdDuration > 0.0f) {
                playState_ = FadePlayState::Hold;
            } else if (activePreset_.fadeInDuration > 0.0f) {
                playState_ = FadePlayState::FadeIn;
            } else {
                playState_ = FadePlayState::None;
                progress_ = 0.0f;
            }
        }
    } else if (playState_ == FadePlayState::Hold) {
        progress_ = 1.0f;
        normalizedPhaseTime_ = (activePreset_.holdDuration > 0.0f) ? std::clamp(timer_ / activePreset_.holdDuration, 0.0f, 1.0f) : 1.0f;
        if (timer_ >= activePreset_.holdDuration) {
            timer_ = 0.0f;
            normalizedPhaseTime_ = 0.0f;
            if (activePreset_.fadeInDuration > 0.0f) {
                playState_ = FadePlayState::FadeIn;
            } else {
                playState_ = FadePlayState::None;
                progress_ = 0.0f;
            }
        }
    } else if (playState_ == FadePlayState::FadeIn) {
        float dur = activePreset_.fadeInDuration;
        float t = (dur > 0.0f) ? std::clamp(timer_ / dur, 0.0f, 1.0f) : 1.0f;
        normalizedPhaseTime_ = t;
        // 1.0 -> 0.0 へ開いていく
        float eased = std::clamp(Easing::Evaluate(activePreset_.fadeInEasing, t), 0.0f, 1.0f);
        progress_ = 1.0f - eased;

        if (t >= 1.0f) {
            playState_ = FadePlayState::None;
            timer_ = 0.0f;
            progress_ = 0.0f;
            normalizedPhaseTime_ = 0.0f;
        }
    }
}

FadeShaderParams FadeController::BuildShaderParams(const FadePreset& preset, float progress) const {
    FadeShaderParams params;
    params.color = preset.color;
    params.edgeColor = preset.edgeColor;
    params.progress = std::clamp(progress, 0.0f, 1.0f);
    params.fadeType = static_cast<int>(preset.type);
    params.smoothness = preset.smoothness;
    params.center = preset.center;
    params.angleDeg = preset.angleDeg;
    params.patternScale = preset.patternScale;
    params.edgeWidth = preset.edgeWidth;
    return params;
}

void FadeController::Draw() {
    if (!renderer_ || !renderer_->IsInitialized()) return;

    if (manualPreviewEnabled_) {
        if (manualPreviewProgress_ > 0.0001f) {
            renderer_->Draw(BuildShaderParams(manualPreviewPreset_, manualPreviewProgress_));
        }
        return;
    }

    if (playState_ == FadePlayState::None || progress_ <= 0.0001f) {
        return;
    }

    renderer_->Draw(BuildShaderParams(activePreset_, progress_));
}

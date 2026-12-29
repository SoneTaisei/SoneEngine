#include "BossStates.h"
#include "Boss.h"
#include <algorithm>
#include <cmath>

float IBossState::GetLightningTargetY(const Boss* owner) const {
    return owner ? owner->GetPosition().y : 0.0f;
}

// ===================================================================
// BossWaitTrackState (画面左待機・Y軸追従)
// ===================================================================

void BossWaitTrackState::Enter(Boss* owner) {
    timer_ = 0.0f;
    if (!owner) return;

    owner->ResetVisualModifiers();
    Vector3 pos = owner->GetPosition();
    const auto& bounds = owner->GetScreenBounds();
    if (bounds.valid) {
        // 左画面外からスッと入ってこられるよう、未配置・右側残存時は左外へ寄せる
        if (pos.x > owner->GetWaitX() + 0.5f || pos.x < owner->GetOffscreenLeftX() - 2.0f) {
            pos.x = owner->GetOffscreenLeftX();
        }
        pos.y = owner->ClampYToScreen(owner->GetPlayerY());
        owner->SetPosition(pos);
    }
}

void BossWaitTrackState::Update(Boss* owner, float deltaTime) {
    if (!owner) return;
    const BossConfig& cfg = owner->GetConfig();
    const auto& bounds = owner->GetScreenBounds();

    timer_ += deltaTime;

    Vector3 pos = owner->GetPosition();
    if (bounds.valid) {
        float targetX = owner->GetWaitX();
        float enterSpeed = (std::max)(8.0f, cfg.dashSpeed * 0.45f);
        if (pos.x < targetX) {
            pos.x = (std::min)(targetX, pos.x + enterSpeed * deltaTime);
        } else {
            // カメラが右へ移動した際も画面左端にピタリと追従させる
            pos.x = targetX;
        }

        float targetY = owner->ClampYToScreen(owner->GetPlayerY());
        float maxStepY = cfg.trackSpeedY * deltaTime;
        float diffY = targetY - pos.y;
        if (std::abs(diffY) <= maxStepY) {
            pos.y = targetY;
        } else {
            pos.y += (diffY > 0.0f ? 1.0f : -1.0f) * maxStepY;
        }
        pos.y = owner->ClampYToScreen(pos.y);
    }
    owner->SetPosition(pos);

    if (timer_ >= (std::max)(0.05f, cfg.dashIntervalSeconds)) {
        owner->ChangeState(std::make_unique<BossTelegraphState>());
    }
}

bool BossWaitTrackState::ShouldShowLightning(const Boss* owner) const {
    if (!owner) return false;
    const BossConfig& cfg = owner->GetConfig();
    float timeLeftInWait = (std::max)(0.0f, (std::max)(0.05f, cfg.dashIntervalSeconds) - timer_);
    float timeUntilDash = timeLeftInWait + (std::max)(0.05f, cfg.telegraphDuration);
    return timeUntilDash <= 0.5f;
}

float BossWaitTrackState::GetLightningTargetY(const Boss* owner) const {
    return owner ? owner->GetPosition().y : 0.0f;
}

// ===================================================================
// BossTelegraphState (予兆・溜め)
// ===================================================================

void BossTelegraphState::Enter(Boss* owner) {
    timer_ = 0.0f;
    if (!owner) return;

    owner->ResetVisualModifiers();
    lockedY_ = owner->ClampYToScreen(owner->GetPosition().y);
    owner->SetLockedDashY(lockedY_);
}

void BossTelegraphState::Update(Boss* owner, float deltaTime) {
    if (!owner) return;
    const BossConfig& cfg = owner->GetConfig();

    timer_ += deltaTime;
    float duration = (std::max)(0.05f, cfg.telegraphDuration);
    float t = std::clamp(timer_ / duration, 0.0f, 1.0f);

    // 溜めのために画面左へ少し引く (EaseOutQuad)
    float ease = 1.0f - (1.0f - t) * (1.0f - t);
    Vector3 pos = owner->GetPosition();
    pos.x = owner->GetWaitX() - cfg.telegraphPullback * ease;
    pos.y = lockedY_;
    owner->SetPosition(pos);

    // 小刻みな振動と予兆カラーへの補間
    float shake = std::sin(timer_ * 75.0f) * 0.06f * t;
    owner->SetVisualOffset({0.0f, shake, 0.0f});

    Vector4 c;
    c.x = cfg.baseColor.x + (cfg.telegraphColor.x - cfg.baseColor.x) * t;
    c.y = cfg.baseColor.y + (cfg.telegraphColor.y - cfg.baseColor.y) * t;
    c.z = cfg.baseColor.z + (cfg.telegraphColor.z - cfg.baseColor.z) * t;
    c.w = cfg.baseColor.w + (cfg.telegraphColor.w - cfg.baseColor.w) * t;
    owner->SetVisualColor(c);

    // 溜め中のわずかな縦縮み・横伸び
    owner->SetVisualScaleMultiplier({1.0f - 0.12f * t, 1.0f + 0.1f * t, 1.0f});

    if (timer_ >= duration) {
        owner->ChangeState(std::make_unique<BossDashState>());
    }
}

bool BossTelegraphState::ShouldShowLightning(const Boss* owner) const {
    if (!owner) return false;
    float duration = (std::max)(0.05f, owner->GetConfig().telegraphDuration);
    float timeUntilDash = (std::max)(0.0f, duration - timer_);
    return timeUntilDash <= 0.5f;
}

// ===================================================================
// BossDashState (左→右の高速突進)
// ===================================================================

void BossDashState::Enter(Boss* owner) {
    timer_ = 0.0f;
    trailTimer_ = 0.0f;
    if (!owner) return;

    const BossConfig& cfg = owner->GetConfig();
    owner->SetJustDodgeTriggeredThisDash(false);
    owner->SetVisualOffset({0.0f, 0.0f, 0.0f});
    owner->SetVisualColor(cfg.baseColor);
    owner->SetVisualScaleMultiplier({1.18f, 0.86f, 1.0f});

    if (cfg.enableCameraShake) {
        owner->TriggerCameraShake(0.16f, 0.14f);
    }
    if (cfg.enableTrail) {
        owner->SpawnTrailGhost();
    }
}

void BossDashState::Update(Boss* owner, float deltaTime) {
    if (!owner) return;
    const BossConfig& cfg = owner->GetConfig();

    timer_ += deltaTime;
    trailTimer_ += deltaTime;

    Vector3 pos = owner->GetPosition();
    pos.x += cfg.dashSpeed * deltaTime;
    pos.y = owner->GetLockedDashY();
    owner->SetPosition(pos);

    if (cfg.enableTrail && trailTimer_ >= 0.03f) {
        trailTimer_ = 0.0f;
        owner->SpawnTrailGhost();
    }

    if (pos.x >= owner->GetOffscreenRightX()) {
        owner->ChangeState(std::make_unique<BossCooldownState>());
    }
}

void BossDashState::Exit(Boss* owner) {
    if (owner) {
        owner->RestoreTimeScale();
        owner->ResetVisualModifiers();
    }
}

bool BossDashState::CanBeStomped(const Boss* owner) const {
    return owner ? owner->GetConfig().allowStompDuringDash : false;
}

// ===================================================================
// BossStunnedState (頭踏みつけキャンセル専用・潰れ＆下方向落下)
// ===================================================================

void BossStunnedState::Enter(Boss* owner) {
    timer_ = 0.0f;
    if (!owner) return;

    const BossConfig& cfg = owner->GetConfig();
    fallVelocityY_ = cfg.stunFallInitialVelY;
    owner->SetVisualColor(cfg.stunnedColor);
    owner->SetVisualOffset({0.0f, 0.0f, 0.0f});
    owner->SetVisualScaleMultiplier({1.45f, 0.45f, 1.0f});
}

void BossStunnedState::Update(Boss* owner, float deltaTime) {
    if (!owner) return;
    const BossConfig& cfg = owner->GetConfig();
    const auto& bounds = owner->GetScreenBounds();

    timer_ += deltaTime;

    // 踏まれた瞬間にペシャンコに潰れてすぐ元の丸みへ戻るScale演出
    float sx = 1.0f;
    float sy = 1.0f;
    if (timer_ < 0.12f) {
        float t = timer_ / 0.12f;
        float ease = 1.0f - (1.0f - t) * (1.0f - t);
        sx = 1.45f + (0.92f - 1.45f) * ease;
        sy = 0.45f + (1.08f - 0.45f) * ease;
    } else if (timer_ < 0.22f) {
        float t = (timer_ - 0.12f) / 0.10f;
        sx = 0.92f + (1.0f - 0.92f) * t;
        sy = 1.08f + (1.0f - 1.08f) * t;
    }
    owner->SetVisualScaleMultiplier({sx, sy, 1.0f});

    // 重力で真下へ落下
    fallVelocityY_ += cfg.stunFallGravity * deltaTime;
    Vector3 pos = owner->GetPosition();
    pos.y += fallVelocityY_ * deltaTime;
    owner->SetPosition(pos);

    bool fellOffScreen = bounds.valid
        ? (pos.y <= owner->GetOffscreenBottomY() && timer_ >= 0.22f)
        : (timer_ >= (std::max)(0.25f, cfg.stunDuration));

    if (fellOffScreen) {
        owner->ChangeState(std::make_unique<BossCooldownState>());
    }
}

void BossStunnedState::Exit(Boss* owner) {
    if (owner) {
        owner->ResetVisualModifiers();
    }
}

// ===================================================================
// BossCooldownState (画面外待機・再出現準備)
// ===================================================================

void BossCooldownState::Enter(Boss* owner) {
    timer_ = 0.0f;
    if (!owner) return;

    owner->ResetVisualModifiers();
    Vector3 pos = owner->GetPosition();
    pos.x = owner->GetOffscreenLeftX();
    owner->SetPosition(pos);
}

void BossCooldownState::Update(Boss* owner, float deltaTime) {
    if (!owner) return;
    const BossConfig& cfg = owner->GetConfig();

    timer_ += deltaTime;
    Vector3 pos = owner->GetPosition();
    pos.x = owner->GetOffscreenLeftX();
    pos.y = owner->ClampYToScreen(owner->GetPlayerY());
    owner->SetPosition(pos);

    if (timer_ >= (std::max)(0.0f, cfg.cooldownDuration)) {
        owner->ChangeState(std::make_unique<BossWaitTrackState>());
    }
}

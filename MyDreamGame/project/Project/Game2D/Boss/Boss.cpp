#include "Boss.h"
#include "Core/TimeManager.h"
#include "Editor/PostEffectEditor/PostEffectEditor.h"
#include "Game2D/MapChip2D.h"
#include "Game2D/Player/Player2D.h"
#include "Graphics/Camera/GameCamera.h"
#include "Graphics/TextureManager.h"
#include "Renderer/DirectXCommon/DirectXCommon.h"
#include "Resource/Primitive/PrimitiveManager.h"
#include <algorithm>
#include <cmath>
#include <random>
#ifdef USE_IMGUI
#include "Editor/EditorManager.h"
#include "imgui.h"
#endif

namespace {

constexpr float kJustDodgeTimeScale = 0.5f;
constexpr float kJustDodgeNearMissMargin = 1.0f;
constexpr float kJustDodgePassPaddingX = 0.3f;
constexpr float kJustDodgeMaxRealSeconds = 1.5f;
constexpr float kJustDodgeFadeInDuration = 0.12f;
constexpr float kJustDodgeFadeOutDuration = 0.25f;
constexpr float kLightningRefreshInterval = 0.045f;
constexpr int kLightningSegmentCount = 22;
constexpr const char* kJustDodgePostEffectPath = "resources/json/shared/PostEffect/BossNarrowEscape.json";

bool CircleIntersectsAABB(float cx, float cy, float radius, const AABB2D& box) {
    float closestX = std::clamp(cx, box.left, box.right);
    float closestY = std::clamp(cy, box.bottom, box.top);
    float dx = cx - closestX;
    float dy = cy - closestY;
    return (dx * dx + dy * dy) <= (radius * radius);
}

} // namespace

Boss::Boss() = default;

Boss::~Boss() {
    RestoreTimeScale();
    RestoreJustDodgePostEffect();
}

void Boss::Initialize() {
    auto* dxCommon = DirectXCommon::GetInstance();
    if (!dxCommon) {
        return;
    }
    ID3D12Device* device = dxCommon->GetDevice();

    Primitive* spherePrim = PrimitiveManager::GetInstance()->GetPrimitive(PrimitiveType::Sphere, 1.0f);
    uint32_t whiteTexHandle = TextureManager::GetInstance()->Load("resources/Object/School/human/white.png");

    spherePrim_ = std::make_unique<PrimitiveObject>();
    spherePrim_->Initialize(device, spherePrim);
    spherePrim_->SetName("BossSphere");
    spherePrim_->SetTextureHandle(TextureManager::GetInstance()->GetGpuHandle(whiteTexHandle));
    spherePrim_->SetColor(activeConfig_.baseColor);
    spherePrim_->SetLightingType(1);
    spherePrim_->SetEnableEnvironmentMap(0);
    spherePrim_->SetEnableBoxMapping(0.0f);

    Primitive* boxPrim = PrimitiveManager::GetInstance()->GetPrimitive(PrimitiveType::Box, 1.0f);
    lightningPrim_ = std::make_unique<PrimitiveObject>();
    lightningPrim_->Initialize(device, boxPrim);
    lightningPrim_->SetName("BossLightningLine");
    lightningPrim_->SetTextureHandle(TextureManager::GetInstance()->GetGpuHandle(whiteTexHandle));
    lightningPrim_->SetColor({0.75f, 0.92f, 1.0f, 1.0f});
    lightningPrim_->SetLightingType(0);
    lightningPrim_->SetEnableEnvironmentMap(0);
    lightningPrim_->SetEnableBoxMapping(0.0f);
    lightningPrim_->SetIsDoubleSided(true);
    lightningPrim_->SetBlendMode(BlendMode::kBlendModeAdd);

    justDodgePostEffect_ = std::make_unique<PostEffectEditor>();
    hasJustDodgePostEffect_ = justDodgePostEffect_->LoadFromFile(kJustDodgePostEffectPath);
    if (hasJustDodgePostEffect_) {
        // 読込時に即時適用されるため、通常状態へ戻しておく
        isPostEffectActive_ = true;
        RestoreJustDodgePostEffect();
    }

    ResetVisualModifiers();
    isVisible_ = false;
    wasActive_ = false;
    wasPlayerDeadOrRespawning_ = false;
    ChangeState(std::make_unique<BossWaitTrackState>());
}

void Boss::SyncFromMap(MapChip2D* map) {
    if (map) {
        linkedMapConfig_ = &map->GetBossConfig();
        activeConfig_ = *linkedMapConfig_;
    } else {
        linkedMapConfig_ = nullptr;
    }
}

Boss::ScreenBounds Boss::ComputeScreenBounds(GameCamera* camera) const {
    ScreenBounds b;
    if (!camera) {
        return b;
    }
    float halfW = camera->GetOrthoWidth() * 0.5f;
    float halfH = camera->GetOrthoHeight() * 0.5f;
    const Vector3& camPos = camera->GetTranslation();
    b.left = camPos.x - halfW;
    b.right = camPos.x + halfW;
    b.bottom = camPos.y - halfH;
    b.top = camPos.y + halfH;
    b.valid = true;
    return b;
}

float Boss::GetWaitX() const {
    return screenBounds_.left + activeConfig_.waitOffsetFromLeft;
}

float Boss::GetOffscreenLeftX() const {
    return screenBounds_.left - activeConfig_.radius - activeConfig_.screenExitMargin;
}

float Boss::GetOffscreenRightX() const {
    return screenBounds_.right + activeConfig_.radius + activeConfig_.screenExitMargin;
}

float Boss::GetOffscreenBottomY() const {
    return screenBounds_.bottom - activeConfig_.radius - activeConfig_.screenExitMargin;
}

float Boss::ClampYToScreen(float y) const {
    if (!screenBounds_.valid) {
        return y;
    }
    float minY = screenBounds_.bottom + activeConfig_.radius;
    float maxY = screenBounds_.top - activeConfig_.radius;
    if (minY > maxY) {
        return (screenBounds_.bottom + screenBounds_.top) * 0.5f;
    }
    return std::clamp(y, minY, maxY);
}

void Boss::ResetVisualModifiers() {
    currentColor_ = activeConfig_.baseColor;
    scaleMultiplier_ = {1.0f, 1.0f, 1.0f};
    visualOffset_ = {0.0f, 0.0f, 0.0f};
}

void Boss::ChangeState(std::unique_ptr<IBossState> nextState) {
    stateMachine_.ChangeState(std::move(nextState), this);
}

IBossState* Boss::GetCurrentState() const {
    return static_cast<IBossState*>(stateMachine_.GetCurrentState());
}

void Boss::RestoreTimeScale() {
    if (isManagingTimeScale_) {
        TimeManager::GetInstance().SetTimeScale(1.0f);
        isManagingTimeScale_ = false;
    }
    justDodgeRealTimer_ = 0.0f;
}

void Boss::UpdateJustDodgePostEffect(float unscaledDeltaTime) {
    if (!hasJustDodgePostEffect_ || !justDodgePostEffect_) {
        return;
    }

    if (isManagingTimeScale_) {
        float step = unscaledDeltaTime / kJustDodgeFadeInDuration;
        justDodgeEffectWeight_ = (std::min)(1.0f, justDodgeEffectWeight_ + step);
    } else if (justDodgeEffectWeight_ > 0.0f) {
        float step = unscaledDeltaTime / kJustDodgeFadeOutDuration;
        justDodgeEffectWeight_ = (std::max)(0.0f, justDodgeEffectWeight_ - step);
    }

    if (justDodgeEffectWeight_ <= 0.0001f) {
        justDodgeEffectWeight_ = 0.0f;
        RestoreJustDodgePostEffect();
        return;
    }

    auto* dxCommon = DirectXCommon::GetInstance();
    if (!dxCommon) {
        return;
    }
    auto* target = dxCommon->GetCompositeParamsData();
    if (!target) {
        return;
    }

    // ベース状態（エディタ設定、または非エディタ時は全OFF）を取得
    DirectXCommon::CompositeParams baseParams{};
#ifdef USE_IMGUI
    if (auto* em = EditorManager::GetInstance()) {
        if (auto* pe = em->GetPostEffectEditor()) {
            pe->ApplyToDirectXCommon();
            baseParams = *target;
        }
    }
#endif

    // BossNarrowEscape.json の目標パラメータを適用して取得
    justDodgePostEffect_->ApplyToDirectXCommon();
    DirectXCommon::CompositeParams dodgeParams = *target;

    // 滑らかなイージング (SmoothStep) でベースとジャスト回避演出を補間
    float w = justDodgeEffectWeight_;
    float smoothW = w * w * (3.0f - 2.0f * w);
    auto lerpF = [smoothW](float a, float b) { return a + (b - a) * smoothW; };

    target->grayscaleStrength = lerpF(baseParams.grayscaleStrength, dodgeParams.grayscaleStrength);
    target->sepiaStrength = lerpF(baseParams.sepiaStrength, dodgeParams.sepiaStrength);

    if (dodgeParams.enableVignette || baseParams.enableVignette) {
        float basePow = baseParams.enableVignette ? baseParams.vignettePower : 0.0f;
        float dodgePow = dodgeParams.enableVignette ? dodgeParams.vignettePower : 0.0f;
        target->vignettePower = lerpF(basePow, dodgePow);
        target->vignetteScale = dodgeParams.enableVignette ? dodgeParams.vignetteScale : baseParams.vignetteScale;
        target->enableVignette = (target->vignettePower > 0.0001f) ? 1 : 0;
    }

    if (dodgeParams.blurType != 0 || baseParams.blurType != 0) {
        float baseBlur = (baseParams.blurType != 0) ? baseParams.boxBlurStrength : 0.0f;
        float dodgeBlur = (dodgeParams.blurType != 0) ? dodgeParams.boxBlurStrength : 0.0f;
        target->boxBlurStrength = lerpF(baseBlur, dodgeBlur);
        target->blurType = (target->boxBlurStrength > 0.0001f)
            ? (dodgeParams.blurType != 0 ? dodgeParams.blurType : baseParams.blurType)
            : 0;
    }

    if (dodgeParams.enableRadialBlur || baseParams.enableRadialBlur) {
        float baseWidth = baseParams.enableRadialBlur ? baseParams.radialBlurWidth : 0.0f;
        float dodgeWidth = dodgeParams.enableRadialBlur ? dodgeParams.radialBlurWidth : 0.0f;
        target->radialBlurWidth = lerpF(baseWidth, dodgeWidth);
        target->enableRadialBlur = (target->radialBlurWidth > 0.0001f) ? 1 : 0;
    }

    if (dodgeParams.enableNoise || baseParams.enableNoise) {
        float baseNoise = baseParams.enableNoise ? baseParams.noiseStrength : 0.0f;
        float dodgeNoise = dodgeParams.enableNoise ? dodgeParams.noiseStrength : 0.0f;
        target->noiseStrength = lerpF(baseNoise, dodgeNoise);
        target->enableNoise = (target->noiseStrength > 0.0001f) ? 1 : 0;
    }

    if (dodgeParams.enableLetterbox || baseParams.enableLetterbox) {
        float baseH = baseParams.enableLetterbox ? baseParams.letterboxHeight : 0.0f;
        float dodgeH = dodgeParams.enableLetterbox ? dodgeParams.letterboxHeight : 0.0f;
        target->letterboxHeight = lerpF(baseH, dodgeH);
        target->enableLetterbox = (target->letterboxHeight > 0.0001f) ? 1 : 0;
    }

    if (dodgeParams.enableIris || baseParams.enableIris) {
        float baseA = baseParams.enableIris ? baseParams.irisMaskColor[3] : 0.0f;
        float dodgeA = dodgeParams.enableIris ? dodgeParams.irisMaskColor[3] : 0.0f;
        target->irisMaskColor[3] = lerpF(baseA, dodgeA);
        target->enableIris = (target->irisMaskColor[3] > 0.0001f) ? 1 : 0;
    }

    isPostEffectActive_ = true;
}

void Boss::RestoreJustDodgePostEffect() {
    justDodgeEffectWeight_ = 0.0f;
    if (!isPostEffectActive_) {
        return;
    }
    isPostEffectActive_ = false;

#ifdef USE_IMGUI
    if (auto* em = EditorManager::GetInstance()) {
        if (auto* pe = em->GetPostEffectEditor()) {
            pe->ApplyToDirectXCommon();
            return;
        }
    }
#endif

    auto* dxCommon = DirectXCommon::GetInstance();
    if (!dxCommon) {
        return;
    }
    if (auto* target = dxCommon->GetCompositeParamsData()) {
        target->grayscaleStrength = 0.0f;
        target->sepiaStrength = 0.0f;
        target->enableVignette = 0;
        target->blurType = 0;
        target->enableRadialBlur = 0;
        target->enableDissolve = 0;
        target->enableNoise = 0;
        target->enableIris = 0;
        target->enableLetterbox = 0;
    }
}

void Boss::Reset(GameCamera* camera) {
    RestoreTimeScale();
    RestoreJustDodgePostEffect();
    justDodgeTriggeredThisDash_ = false;
    showLightning_ = false;
    lightningAlpha_ = 0.0f;
    lightningRefreshTimer_ = 0.0f;
    lightningSegments_.clear();

    if (camera) {
        screenBounds_ = ComputeScreenBounds(camera);
    }
    trailGhosts_.clear();
    bobTimer_ = 0.0f;
    ResetVisualModifiers();

    if (screenBounds_.valid) {
        position_ = {GetOffscreenLeftX(), ClampYToScreen(playerY_), activeConfig_.zPos};
    } else {
        position_ = {-12.0f, 0.0f, activeConfig_.zPos};
    }
    lockedDashY_ = position_.y;
    ChangeState(std::make_unique<BossWaitTrackState>());
}

void Boss::TriggerDashNow() {
    if (!activeConfig_.enabled) {
        return;
    }
    lockedDashY_ = ClampYToScreen(position_.y);
    ChangeState(std::make_unique<BossTelegraphState>());
}

void Boss::SpawnTrailGhost() {
    if (!activeConfig_.enableTrail) {
        return;
    }
    TrailGhost ghost;
    ghost.position = position_ + visualOffset_;
    ghost.position.z = activeConfig_.zPos;
    float r = (std::max)(0.1f, activeConfig_.radius);
    ghost.scale = {r * scaleMultiplier_.x, r * scaleMultiplier_.y, r * scaleMultiplier_.z};
    ghost.color = currentColor_;
    ghost.color.w = 0.45f;
    ghost.timer = 0.0f;
    ghost.duration = 0.25f;
    trailGhosts_.push_back(ghost);
}

void Boss::TriggerCameraShake(float strength, float duration) {
    if (currentCamera_) {
        currentCamera_->Shake(strength, duration);
    }
}

void Boss::Update(float deltaTime, bool isActive, GameCamera* camera, Player2D* player, MapChip2D* map) {
    currentCamera_ = camera;
    SyncFromMap(map);
    screenBounds_ = ComputeScreenBounds(camera);

    if (player) {
        playerY_ = player->GetPosition().y;
    }

    if (!activeConfig_.enabled) {
        RestoreTimeScale();
        RestoreJustDodgePostEffect();
        isVisible_ = false;
        showLightning_ = false;
        wasActive_ = false;
        trailGhosts_.clear();
        lightningSegments_.clear();
        return;
    }

    // ルーム指定がある場合、プレイヤーが対象ルームにいるかチェック
    isRoomAllowed_ = true;
    if (activeConfig_.targetRoomIndex >= 0 && player) {
        isRoomAllowed_ = (player->GetState().currentRoomIndex_ == activeConfig_.targetRoomIndex);
    }

    if (!isRoomAllowed_) {
        RestoreTimeScale();
        RestoreJustDodgePostEffect();
        isVisible_ = false;
        showLightning_ = false;
        if (wasActive_) {
            Reset(camera);
            wasActive_ = false;
        }
        return;
    }

    // プレイ開始時や死亡・リスポーン切り替わり時に自動リセット
    bool isDeadOrRespawning = player && (player->IsDead() || player->IsRespawning());
    if (player && player->IsDead()) {
        // 死亡スロー演出 (PlayerDeadState) を上書きしないよう所有フラグのみ解除する
        isManagingTimeScale_ = false;
        justDodgeRealTimer_ = 0.0f;
        RestoreJustDodgePostEffect();
    }
    if (!isActive && isManagingTimeScale_) {
        RestoreTimeScale();
    }
    if ((isActive && !wasActive_) || (isDeadOrRespawning && !wasPlayerDeadOrRespawning_)) {
        Reset(camera);
    }
    wasActive_ = isActive;
    wasPlayerDeadOrRespawning_ = isDeadOrRespawning;

    // 残像のフェード更新
    for (auto it = trailGhosts_.begin(); it != trailGhosts_.end();) {
        it->timer += deltaTime;
        if (it->timer >= it->duration) {
            it = trailGhosts_.erase(it);
        } else {
            ++it;
        }
    }

    bool isTransitioning = camera && camera->IsTransitioning();
    if (isActive && !isDeadOrRespawning && !isTransitioning) {
        bobTimer_ += deltaTime;
        stateMachine_.Update(this, deltaTime);
        CheckPlayerCollision(player, camera);
        UpdateJustDodge(player);
        UpdateJustDodgePostEffect(TimeManager::GetInstance().GetUnscaledDeltaTime());
        UpdateLightning(deltaTime);
    } else {
        if (isTransitioning) {
            RestoreTimeScale();
            RestoreJustDodgePostEffect();
        } else if (!isActive && !isDeadOrRespawning && justDodgeEffectWeight_ > 0.0f) {
            UpdateJustDodgePostEffect(TimeManager::GetInstance().GetUnscaledDeltaTime());
        }
        showLightning_ = false;
    }

    auto* curState = GetCurrentState();
    isVisible_ = activeConfig_.enabled && isRoomAllowed_ && (!curState || curState->IsVisible());
    UpdateVisuals(deltaTime);
}

void Boss::UpdateEditor(GameCamera* camera, MapChip2D* map) {
    RestoreTimeScale();
    RestoreJustDodgePostEffect();
    currentCamera_ = camera;
    SyncFromMap(map);
    screenBounds_ = ComputeScreenBounds(camera);
    wasActive_ = false;
    wasPlayerDeadOrRespawning_ = false;
    showLightning_ = false;
    trailGhosts_.clear();
    lightningSegments_.clear();

    if (!activeConfig_.enabled) {
        isVisible_ = false;
        return;
    }

    // エディタ停止中は画面左の待機位置にプレビュー表示する
    if (screenBounds_.valid) {
        position_ = {GetWaitX(), (screenBounds_.bottom + screenBounds_.top) * 0.5f, activeConfig_.zPos};
    }
    ResetVisualModifiers();
    isVisible_ = true;
    UpdateVisuals(0.0f);
}

void Boss::UpdateVisuals(float deltaTime) {
    (void)deltaTime;
    if (!spherePrim_ || !isVisible_) {
        return;
    }

    float r = (std::max)(0.1f, activeConfig_.radius);
    float bobY = 0.0f;
    if (dynamic_cast<BossWaitTrackState*>(GetCurrentState())) {
        bobY = std::sin(bobTimer_ * 4.0f) * 0.1f;
    }

    position_.z = activeConfig_.zPos;
    spherePrim_->SetTranslation({
        position_.x + visualOffset_.x,
        position_.y + visualOffset_.y + bobY,
        activeConfig_.zPos + visualOffset_.z
    });
    spherePrim_->SetScale({
        r * scaleMultiplier_.x,
        r * scaleMultiplier_.y,
        r * scaleMultiplier_.z
    });
    spherePrim_->SetRotation({0.0f, 0.0f, 0.0f});
    spherePrim_->SetColor(currentColor_);
    spherePrim_->Update();
}

void Boss::UpdateLightning(float deltaTime) {
    IBossState* state = GetCurrentState();
    bool shouldShow = state && state->ShouldShowLightning(this) && screenBounds_.valid;
    if (!shouldShow) {
        showLightning_ = false;
        lightningAlpha_ = 0.0f;
        lightningSegments_.clear();
        return;
    }

    if (!showLightning_) {
        showLightning_ = true;
        lightningRefreshTimer_ = kLightningRefreshInterval;
    }

    lightningAlpha_ = (std::min)(1.0f, lightningAlpha_ + deltaTime * 8.0f);
    lightningRefreshTimer_ += deltaTime;
    if (lightningRefreshTimer_ >= kLightningRefreshInterval || lightningSegments_.empty()) {
        lightningRefreshTimer_ = 0.0f;
        float startX = position_.x;
        float endX = screenBounds_.right + activeConfig_.screenExitMargin;
        float targetY = state->GetLightningTargetY(this);
        RebuildLightningSegments(startX, endX, targetY, activeConfig_.zPos + 0.05f);
    }
}

void Boss::RebuildLightningSegments(float startX, float endX, float y, float z) {
    lightningSegments_.clear();
    if (endX <= startX + 0.1f) {
        return;
    }

    static std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> jitterDist(-0.24f, 0.24f);
    std::uniform_real_distribution<float> branchChance(0.0f, 1.0f);
    std::uniform_real_distribution<float> branchLenDist(0.45f, 1.05f);
    std::uniform_real_distribution<float> branchAngleDist(0.35f, 0.85f);

    std::vector<Vector3> points;
    points.reserve(kLightningSegmentCount + 1);

    float stepX = (endX - startX) / static_cast<float>(kLightningSegmentCount);
    for (int i = 0; i <= kLightningSegmentCount; ++i) {
        float px = startX + stepX * static_cast<float>(i);
        float offsetY = (i == 0 || i == kLightningSegmentCount) ? 0.0f : jitterDist(rng);
        points.push_back({px, y + offsetY, z});
    }

    for (size_t i = 0; i + 1 < points.size(); ++i) {
        lightningSegments_.push_back({points[i], points[i + 1], false});

        // 一部の中継点から控えめな枝分かれを追加
        if (i > 1 && i + 2 < points.size() && branchChance(rng) < 0.18f) {
            float signY = (branchChance(rng) < 0.5f) ? 1.0f : -1.0f;
            float angle = signY * branchAngleDist(rng);
            float len = branchLenDist(rng);
            Vector3 branchEnd = {
                points[i].x + std::cos(angle) * len,
                points[i].y + std::sin(angle) * len,
                z
            };
            lightningSegments_.push_back({points[i], branchEnd, true});
        }
    }
}

void Boss::UpdateJustDodge(Player2D* player) {
    if (!player || player->IsDead() || player->IsRespawning() || player->IsGoal()) {
        return;
    }

    // 突進中 (BossDashState) のみジャスト回避を判定する
    if (!dynamic_cast<BossDashState*>(GetCurrentState())) {
        return;
    }

    const AABB2D bodyAABB = player->GetBodyAABB();
    const AABB2D headAABB = player->GetHeadAABB();
    float playerLeft = (std::min)(bodyAABB.left, headAABB.left);
    float playerRight = (std::max)(bodyAABB.right, headAABB.right);
    float r = (std::max)(0.1f, activeConfig_.radius);

    if (isManagingTimeScale_) {
        justDodgeRealTimer_ += TimeManager::GetInstance().GetUnscaledDeltaTime();
        float bossLeft = position_.x - r;
        if (bossLeft > playerRight + kJustDodgePassPaddingX || justDodgeRealTimer_ >= kJustDodgeMaxRealSeconds) {
            RestoreTimeScale();
        }
        return;
    }

    if (justDodgeTriggeredThisDash_) {
        return;
    }

    bool inPassZoneX = (position_.x + r >= playerLeft - kJustDodgePassPaddingX) &&
                       (position_.x - r <= playerRight + kJustDodgePassPaddingX);
    if (!inPassZoneX) {
        return;
    }

    float nearRadius = r + kJustDodgeNearMissMargin;
    bool nearMiss = CircleIntersectsAABB(position_.x, position_.y, nearRadius, bodyAABB) ||
                    CircleIntersectsAABB(position_.x, position_.y, nearRadius, headAABB);
    if (nearMiss) {
        justDodgeTriggeredThisDash_ = true;
        isManagingTimeScale_ = true;
        justDodgeRealTimer_ = 0.0f;
        TimeManager::GetInstance().SetTimeScale(kJustDodgeTimeScale);
    }
}

void Boss::CheckPlayerCollision(Player2D* player, GameCamera* camera) {
    if (!player || player->IsDead() || player->IsRespawning() || player->IsGoal()) {
        return;
    }
    IBossState* state = GetCurrentState();
    if (!state || (!state->IsHazardActive() && !(activeConfig_.allowHeadBounce && state->CanBeStomped(this)))) {
        return;
    }

    float r = (std::max)(0.1f, activeConfig_.radius);
    const AABB2D bodyAABB = player->GetBodyAABB();
    const AABB2D headAABB = player->GetHeadAABB();

    bool bodyHit = CircleIntersectsAABB(position_.x, position_.y, r, bodyAABB);
    bool headHit = CircleIntersectsAABB(position_.x, position_.y, r, headAABB);
    if (!bodyHit && !headHit) {
        return;
    }

    // 踏みつけ判定を先に評価し、成立時は同フレームで死亡させない
    if (activeConfig_.allowHeadBounce && state->CanBeStomped(this)) {
        Vector3 pVel = player->GetVelocity();
        bool isFallingOrApex = (pVel.y <= activeConfig_.stompMaxUpwardVel);
        bool isAboveCenter = (bodyAABB.bottom >= position_.y - r * activeConfig_.stompHeightRatio);

        if (isFallingOrApex && isAboveCenter) {
            player->CancelDash();
            player->SetVelocity({pVel.x, activeConfig_.stompBounceVelocityY, 0.0f});
            if (activeConfig_.stompRefillDash) {
                player->RefillDash();
            }
            if (activeConfig_.stompRefillStamina) {
                player->RefillStamina();
            }
            if (activeConfig_.stompHitstopDuration > 0.0f) {
                player->ApplyHitstop(activeConfig_.stompHitstopDuration);
            }
            if (activeConfig_.enableCameraShake && camera) {
                camera->Shake(0.18f, 0.15f);
            }

            ChangeState(std::make_unique<BossStunnedState>());
            return;
        }
    }

    // 突進中など攻撃判定が有効な状態のみダメージ（ミス）を与える
    if (state->IsHazardActive()) {
        player->Kill(false);
    }
}

void Boss::Draw() {
    if (!spherePrim_ || !isVisible_) {
        return;
    }

    if (showLightning_ && lightningPrim_ && !lightningSegments_.empty() && lightningAlpha_ > 0.01f) {
        lightningPrim_->ResetGhostIndex();
        Material auraMat = lightningPrim_->GetMaterial();
        Material coreMat = lightningPrim_->GetMaterial();
        Material branchMat = lightningPrim_->GetMaterial();

        // 見づらさが出ない程度の控えめな発光（淡いシアンオーラ＋細い白芯）
        auraMat.color = {0.45f, 0.82f, 1.0f, 0.20f * lightningAlpha_};
        coreMat.color = {0.90f, 0.96f, 1.0f, 0.65f * lightningAlpha_};
        branchMat.color = {0.55f, 0.88f, 1.0f, 0.36f * lightningAlpha_};

        for (const auto& seg : lightningSegments_) {
            Vector3 diff = seg.end - seg.start;
            float len = std::sqrt(diff.x * diff.x + diff.y * diff.y);
            if (len <= 0.001f) {
                continue;
            }
            float angleZ = std::atan2(diff.y, diff.x);
            EulerTransform t;
            t.translate = {
                (seg.start.x + seg.end.x) * 0.5f,
                (seg.start.y + seg.end.y) * 0.5f,
                seg.start.z
            };
            t.rotate = {0.0f, 0.0f, angleZ};

            if (seg.isBranch) {
                t.scale = {len, 0.022f, 0.022f};
                lightningPrim_->DrawGhost(t, branchMat);
            } else {
                t.scale = {len, 0.085f, 0.085f};
                lightningPrim_->DrawGhost(t, auraMat);
                t.scale = {len, 0.028f, 0.028f};
                lightningPrim_->DrawGhost(t, coreMat);
            }
        }
    }

    spherePrim_->Draw();

    if (activeConfig_.enableTrail && !trailGhosts_.empty()) {
        spherePrim_->ResetGhostIndex();
        for (const auto& ghost : trailGhosts_) {
            float progress = std::clamp(ghost.timer / (std::max)(0.01f, ghost.duration), 0.0f, 1.0f);
            EulerTransform t;
            t.translate = ghost.position;
            t.scale = ghost.scale;
            t.rotate = {0.0f, 0.0f, 0.0f};

            Material m = spherePrim_->GetMaterial();
            m.color = ghost.color;
            m.color.w = ghost.color.w * (1.0f - progress);

            spherePrim_->DrawGhost(t, m);
        }
    }
}

void Boss::DisplayImGui() {
#ifdef USE_IMGUI
    BossConfig& editCfg = linkedMapConfig_ ? *linkedMapConfig_ : activeConfig_;

    if (ImGui::TreeNode("Boss (横突進ボス)")) {
        bool dirty = false;
        dirty |= ImGui::Checkbox("このステージでボスを登場させる", &editCfg.enabled);
        ImGui::SameLine();
        ImGui::TextDisabled("(%s)", editCfg.enabled ? "有効" : "無効");

        if (linkedMapConfig_) {
            activeConfig_ = *linkedMapConfig_;
        }

        const char* stateName = GetCurrentState() ? GetCurrentState()->GetStateName() : "None";
        float stateTimer = GetCurrentState() ? GetCurrentState()->GetTimer() : 0.0f;
        ImGui::Text("現在の状態: %s (%.2f s)", stateName, stateTimer);
        ImGui::Text("座標: (%.2f, %.2f, %.2f) / 画面左基準X: %.2f", position_.x, position_.y, position_.z, GetWaitX());

        if (ImGui::Button("今すぐ突進テスト")) {
            TriggerDashNow();
        }
        ImGui::SameLine();
        if (ImGui::Button("状態をリセット")) {
            Reset(currentCamera_);
        }

        ImGui::Separator();
        if (ImGui::CollapsingHeader("移動・突進パラメータ", ImGuiTreeNodeFlags_DefaultOpen)) {
            dirty |= ImGui::InputInt("対象ルーム番号 (-1=全ルーム)", &editCfg.targetRoomIndex);
            dirty |= ImGui::DragFloat("突進速度 (dashSpeed)", &editCfg.dashSpeed, 0.5f, 1.0f, 100.0f);
            dirty |= ImGui::DragFloat("突進までの待機時間 [秒]", &editCfg.dashIntervalSeconds, 0.1f, 0.2f, 300.0f);
            if (editCfg.dashIntervalSeconds >= 60.0f) {
                int mins = static_cast<int>(editCfg.dashIntervalSeconds) / 60;
                float secs = editCfg.dashIntervalSeconds - static_cast<float>(mins * 60);
                ImGui::TextDisabled("  (約 %d分 %.1f秒)", mins, secs);
            }
            dirty |= ImGui::DragFloat("予兆・溜め時間 [秒]", &editCfg.telegraphDuration, 0.05f, 0.05f, 5.0f);
            dirty |= ImGui::DragFloat("再出現クールダウン [秒]", &editCfg.cooldownDuration, 0.05f, 0.0f, 10.0f);
            dirty |= ImGui::DragFloat("Y軸追従スピード", &editCfg.trackSpeedY, 0.2f, 0.0f, 30.0f);
            dirty |= ImGui::DragFloat("球体半径 (radius)", &editCfg.radius, 0.05f, 0.2f, 5.0f);
            dirty |= ImGui::DragFloat("Z位置 (手前=マイナス)", &editCfg.zPos, 0.1f, -9.0f, 10.0f);
            dirty |= ImGui::DragFloat("画面左端オフセット", &editCfg.waitOffsetFromLeft, 0.1f, -2.0f, 6.0f);
            dirty |= ImGui::DragFloat("画面外マージン", &editCfg.screenExitMargin, 0.1f, 0.0f, 6.0f);
            dirty |= ImGui::DragFloat("予兆時引き距離", &editCfg.telegraphPullback, 0.05f, 0.0f, 3.0f);
        }

        if (ImGui::CollapsingHeader("踏みつけキャンセル設定")) {
            dirty |= ImGui::Checkbox("頭踏みつけを有効にする", &editCfg.allowHeadBounce);
            dirty |= ImGui::Checkbox("突進中も踏みつけ可", &editCfg.allowStompDuringDash);
            dirty |= ImGui::DragFloat("踏みつけ跳ね初速", &editCfg.stompBounceVelocityY, 0.2f, 1.0f, 40.0f);
            dirty |= ImGui::Checkbox("踏みつけでダッシュ回復", &editCfg.stompRefillDash);
            dirty |= ImGui::Checkbox("踏みつけでスタミナ回復", &editCfg.stompRefillStamina);
            dirty |= ImGui::DragFloat("踏みつけ落下初速", &editCfg.stunFallInitialVelY, 0.5f, -30.0f, 5.0f);
            dirty |= ImGui::DragFloat("踏みつけ落下重力", &editCfg.stunFallGravity, 0.5f, -80.0f, -5.0f);
        }

        if (ImGui::CollapsingHeader("見た目・演出設定")) {
            dirty |= ImGui::ColorEdit4("通常色", &editCfg.baseColor.x);
            dirty |= ImGui::ColorEdit4("予兆色", &editCfg.telegraphColor.x);
            dirty |= ImGui::ColorEdit4("スタン色", &editCfg.stunnedColor.x);
            dirty |= ImGui::Checkbox("突進残像を表示", &editCfg.enableTrail);
            dirty |= ImGui::Checkbox("カメラシェイク有効", &editCfg.enableCameraShake);
        }

        if (dirty && linkedMapConfig_) {
            activeConfig_ = *linkedMapConfig_;
        }
        ImGui::TreePop();
    }
#endif
}

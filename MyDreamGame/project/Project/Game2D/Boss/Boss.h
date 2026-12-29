#pragma once
#include "BossConfig.h"
#include "BossStates.h"
#include "Core/Utility/Structs.h"
#include "Core/Utility/Vector3.h"
#include "GameObject/PrimitiveObject.h"
#include "State/StateMachine.h"
#include <memory>
#include <vector>

class GameCamera;
class Player2D;
class MapChip2D;
class PostEffectEditor;

/// <summary>
/// 画面左から右へ突進する白色球体ボス
/// </summary>
class Boss {
public:
    struct ScreenBounds {
        float left = -10.0f;
        float right = 10.0f;
        float bottom = -5.625f;
        float top = 5.625f;
        bool valid = false;
    };

    struct TrailGhost {
        Vector3 position{};
        Vector3 scale{};
        Vector4 color{};
        float timer = 0.0f;
        float duration = 0.25f;
    };

    struct LightningSegment {
        Vector3 start{};
        Vector3 end{};
        bool isBranch = false;
    };

    Boss();
    ~Boss();

    void Initialize();
    void Update(float deltaTime, bool isActive, GameCamera* camera, Player2D* player, MapChip2D* map);
    void UpdateEditor(GameCamera* camera, MapChip2D* map);
    void Draw();
    void DisplayImGui();

    void Reset(GameCamera* camera = nullptr);
    void TriggerDashNow();

    void ChangeState(std::unique_ptr<IBossState> nextState);
    IBossState* GetCurrentState() const;

    // ステートクラスから参照・操作する公開インターフェース
    const BossConfig& GetConfig() const { return activeConfig_; }
    const ScreenBounds& GetScreenBounds() const { return screenBounds_; }
    const Vector3& GetPosition() const { return position_; }
    void SetPosition(const Vector3& pos) { position_ = pos; }
    float GetLockedDashY() const { return lockedDashY_; }
    void SetLockedDashY(float y) { lockedDashY_ = y; }
    float GetPlayerY() const { return playerY_; }
    void SetVisualColor(const Vector4& color) { currentColor_ = color; }
    void SetVisualScaleMultiplier(const Vector3& mult) { scaleMultiplier_ = mult; }
    void SetVisualOffset(const Vector3& offset) { visualOffset_ = offset; }
    void ResetVisualModifiers();

    void SpawnTrailGhost();
    void ClearTrailGhosts() { trailGhosts_.clear(); }
    void TriggerCameraShake(float strength, float duration);

    // ジャスト回避用タイムスケール管理
    void SetJustDodgeTriggeredThisDash(bool triggered) { justDodgeTriggeredThisDash_ = triggered; }
    void RestoreTimeScale();

    // 待機時の画面左端X・左画面外X・右画面外X・下画面外Yの算出
    float GetWaitX() const;
    float GetOffscreenLeftX() const;
    float GetOffscreenRightX() const;
    float GetOffscreenBottomY() const;
    float ClampYToScreen(float y) const;

private:
    ScreenBounds ComputeScreenBounds(GameCamera* camera) const;
    void SyncFromMap(MapChip2D* map);
    void UpdateVisuals(float deltaTime);
    void UpdateLightning(float deltaTime);
    void RebuildLightningSegments(float startX, float endX, float y, float z);
    void CheckPlayerCollision(Player2D* player, GameCamera* camera);
    void UpdateJustDodge(Player2D* player);
    void UpdateJustDodgePostEffect(float unscaledDeltaTime);
    void RestoreJustDodgePostEffect();

private:
    std::unique_ptr<PrimitiveObject> spherePrim_;
    std::unique_ptr<PrimitiveObject> lightningPrim_;
    std::unique_ptr<PostEffectEditor> justDodgePostEffect_;
    StateMachine<Boss> stateMachine_;

    BossConfig activeConfig_{};
    BossConfig* linkedMapConfig_ = nullptr; // マップ設定側のBossConfigと同期する参照

    ScreenBounds screenBounds_{};
    Vector3 position_ = {-12.0f, 0.0f, 0.0f};
    Vector3 visualOffset_ = {0.0f, 0.0f, 0.0f};
    Vector3 scaleMultiplier_ = {1.0f, 1.0f, 1.0f};
    Vector4 currentColor_ = {1.0f, 1.0f, 1.0f, 1.0f};
    float lockedDashY_ = 0.0f;
    float playerY_ = 0.0f;
    float bobTimer_ = 0.0f;

    bool isVisible_ = false;
    bool isRoomAllowed_ = true;
    bool wasActive_ = false;
    bool wasPlayerDeadOrRespawning_ = false;

    GameCamera* currentCamera_ = nullptr;
    std::vector<TrailGhost> trailGhosts_;

    // ジャスト回避状態
    bool isManagingTimeScale_ = false;
    bool justDodgeTriggeredThisDash_ = false;
    float justDodgeRealTimer_ = 0.0f;
    bool hasJustDodgePostEffect_ = false;
    bool isPostEffectActive_ = false;
    float justDodgeEffectWeight_ = 0.0f;

    // 雷型軌道予告線
    bool showLightning_ = false;
    float lightningRefreshTimer_ = 0.0f;
    float lightningAlpha_ = 0.0f;
    std::vector<LightningSegment> lightningSegments_;
};

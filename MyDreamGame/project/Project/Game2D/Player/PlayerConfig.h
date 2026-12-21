#pragma once
#include "Core/Utility/Structs.h"
#include "Effect/BaseEffect/DashDistortionEffect.h"
#include <string>

struct PlayerParams {
    float moveSpeed_ = 5.0f;
    float groundAcceleration_ = 140.0f;
    float groundDeceleration_ = 140.0f;
    float airAcceleration_ = 60.0f;
    float airDeceleration_ = 32.0f;
    float turnDuration_ = 0.15f;
    float jumpPower_ = 17.0f;
    float minJumpDuration_ = 0.08f;
    float jumpCutMultiplier_ = 0.25f;
    float gravity_ = -40.0f;
    float maxFallSpeed_ = -15.0f;
    float dashDuration_ = 0.15f;
    float dashSpeed_ = 15.0f;
    float dashEndUpwardVelocity_ = 10.0f;
    float dashEndInertiaRatio_ = 1.0f;
    float dashInertiaDecayGround_ = 35.0f;
    float dashInertiaDecayAir_ = 16.0f;
    float dashJumpPowerMult_ = 0.75f;
    float dashJumpBonusSpeed_ = 5.0f;
    float dashJumpSpeedMult_ = 1.15f;
    float dashJumpWindow_ = 0.15f;
    bool dashJumpRefreshDash_ = true;
    Vector4 colorNormal_ = { 0.2f, 0.6f, 1.0f, 1.0f };
    Vector4 colorDashed_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    float wallJumpDuration_ = 0.5f;
    Vector2 wallJumpPower_ = { 8.0f, 12.0f };
    float wallJumpDirLockDuration_ = 0.4f;
    float wallSlideSpeed_ = -2.0f;
    float wallClimbSpeed_ = 5.0f;
    float wallClingReleaseDuration_ = 0.5f;
    float climbLandingDuration_ = 0.2f;
    Vector3 vineHoldOffset_ = { -0.35f, -0.10f, 0.0f }; // ツタ掴まり時のモデル位置オフセット (X:前後, Y:上下, Z:奥行き)
    float halfWidth_ = 0.4f;
    float halfHeight_ = 0.8f;
    float bodyHalfWidth_ = 0.28f;
    float bodyHalfHeight_ = 0.38f;
    float bodyOffsetY_ = -0.35f;
    float bodyWallBottomShrink_ = 0.20f;
    float headHalfWidth_ = 0.28f;
    float headHalfHeight_ = 0.28f;
    float headOffsetX_ = 0.0f;
    float headOffsetY_ = 0.31f;
    float headWallOffsetX_ = 0.15f;
    float deathDuration_ = 0.175f;
    std::string deathParticlePath_ = "resources/json/shared/Particle/dethParticle.json";
    float respawnDuration_ = 0.5f;
    float goalWaitTime_ = 2.0f;
    float runDustInterval_ = 0.1f;
    
    float maxStamina_ = 110.0f;
    float staminaConsumeCling_ = 10.0f;
    float staminaConsumeClimb_ = 45.0f;
    float staminaConsumeJump_ = 27.5f;
    Vector4 colorTired_ = { 0.8f, 0.2f, 0.2f, 1.0f };
    DashDistortionConfig dashDistortion_{};
};

class PlayerConfig {
public:
    static void Save(const PlayerParams& params, const std::string& filepath);
    static void Load(PlayerParams& params, const std::string& filepath);
};

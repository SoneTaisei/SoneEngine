#include <d3d12.h>
#pragma once
#include <memory>
#include <vector>
#include "GameObject/PrimitiveObject.h"
#include "PlayerConfig.h"
#include "PlayerState.h"

#include "GameObject/Object3D.h"
#include "Component/AnimatorComponent.h"
#include "Core/MathConstants.h"
#include "Effect/BaseEffect/DashDistortionEffect.h"

class GPUParticleSystem;

struct DustParticle {
    Vector3 position;
    Vector3 velocity;
    float timer;
    float duration;
    float startSize;
    bool active;
};

struct ConfettiParticle {
    Vector3 position;
    Vector3 velocity;
    Vector4 color;
    Vector3 rotation;
    Vector3 rotationSpeed;
    float timer;
    float duration;
    float size;
    bool active;
};

struct DashRingParticle {
    Vector3 position;
    Vector3 rotation;
    float timer;
    float duration;
    float startSize;
    float endSize;
    bool active;
};

class PlayerVisuals {
public:
    PlayerVisuals();
    ~PlayerVisuals();

    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, Primitive* ringPrimitive, uint32_t texHandle, Model* playerModel);
    void ReloadAnimations();
    void Update(const PlayerState& state, const PlayerParams& params, float deltaTime);
    void Draw(const PlayerState& state, const PlayerParams& params);

    void SpawnJumpDust(const Vector3& basePos, float dirX);
    void SpawnRunDust(const Vector3& basePos, float dirX);
    void SpawnConfetti(const Vector3& pos);
    void SpawnDashRing(const Vector3& basePos, const Vector3& dashDir);
    void SpawnDashDistortion(const Vector3& basePos, const DashDistortionConfig& config);
    void LoadDeathParticle(const std::string& filePath);
    void SpawnDeathParticle(const Vector3& position);
    void ClearEffects();

    // 表示制御・カプセル化用メソッド
    void ResetRotation(float facingDirectionX);
    void ResetVisuals(const Vector3& position, const PlayerParams& params);
    void SyncTransform(const Vector3& position, const PlayerParams& params);
    void SetRespawnVisual(const Vector3& position, const PlayerParams& params, float scaleProgress);
    void SetColor(const Vector4& color);
    void SyncSize(const PlayerParams& params);

    const PrimitiveObject* GetPrimitiveObject() const { return primitiveObj_.get(); }
    const Object3D* GetModelObject() const { return modelObj_.get(); }
    const AnimatorComponent* GetAnimator() const { return animator_.get(); }
    const GPUParticleSystem* GetDashAuraParticle() const { return dashAuraParticle_.get(); }

#ifdef USE_IMGUI
    void DisplayImGui();
#endif

private:
    std::unique_ptr<PrimitiveObject> primitiveObj_;
    std::unique_ptr<Object3D> modelObj_;
    std::unique_ptr<AnimatorComponent> animator_;
    Animation idleAnimation_;
    Animation walkAnimation_;
    Animation jumpAnimation_;
    Animation wallClimbAnimation_;
    Animation holdingWallAnimation_;
    Animation holdingWallMoveAnimation_;
    Animation dashAnimation_;
    Animation lvyHoldAnimation_;
    std::unique_ptr<PrimitiveObject> dashRingPrimitive_;
    std::unique_ptr<PrimitiveObject> dustPrimitive_;
    std::unique_ptr<PrimitiveObject> confettiPrimitive_;
    std::unique_ptr<GPUParticleSystem> dashAuraParticle_;
    std::unique_ptr<GPUParticleSystem> deathParticle_;
    std::unique_ptr<DashDistortionEffect> dashDistortionEffect_;

    std::vector<DustParticle> dustParticles_;
    std::vector<ConfettiParticle> confettiParticles_;
    std::vector<DashRingParticle> dashRingParticles_;

    float visualTime_ = 0.0f;
    float currentRotationY_ = -MathConstants::kHalfPi;
    float currentRotationZ_ = 0.0f;
    float climbBlendFactor_ = 0.0f;
    float wallClimbAnimTime_ = 0.0f;
    float holdingWallAnimTime_ = 0.0f;
    float holdingWallMoveAnimTime_ = 0.0f;
    float dashAnimTime_ = 0.0f;
    float lvyHoldAnimTime_ = 0.0f;

    // しがみつき時の腕の調整用パラメータ（親空間での回転：X=ピッチ, Y=ヨー, Z=ロール、ラジアン単位）
    float debugLArmRot_[3] = { -0.200f, -3.140f, 0.262f }; 
    float debugRArmRot_[3] = { -0.200f, 3.140f, -0.262f };
    float debugLForeArmRot_[3] = { -0.334f, 0.0f, 0.0f };
    float debugRForeArmRot_[3] = { -0.334f, 0.0f, 0.0f };
    float debugHipsRot_[3] = { 0.0f, 0.0f, 0.0f };

    float EaseInElastic(float t) const;
};

#include "TitleDirector.h"
#include "Core/MathConstants.h"
#include "Graphics/Camera/GameCamera.h"
#include "Graphics/CameraManager.h"
#include "Graphics/TextureManager.h"
#include "Renderer/DirectXCommon/DirectXCommon.h"
#include "Resource/Model/ModelManager.h"
#include "Resource/Primitive/PrimitiveManager.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

namespace {

float SmoothStep01(float t) {
    float c = std::clamp(t, 0.0f, 1.0f);
    return c * c * (3.0f - 2.0f * c);
}

float LerpFloat(float a, float b, float t) {
    return a + (b - a) * t;
}

Vector3 LerpVec3(const Vector3& a, const Vector3& b, float t) {
    return {
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t,
        a.z + (b.z - a.z) * t
    };
}

float WrapAngleDiff(float from, float to) {
    float diff = std::fmod(to - from, MathConstants::kTwoPi);
    if (diff > MathConstants::kPi) diff -= MathConstants::kTwoPi;
    if (diff < -MathConstants::kPi) diff += MathConstants::kTwoPi;
    return diff;
}

Quaternion MakeRotationZQuaternion(float rad) {
    float half = rad * 0.5f;
    return {0.0f, 0.0f, std::sin(half), std::cos(half)};
}

} // namespace

void TitleDirector::Initialize(ID3D12Device* device, GameCamera* gameCamera) {
    if (!device) return;

    PrimitiveManager::GetInstance()->Initialize(device);
    Primitive* boxPrimitive = PrimitiveManager::GetInstance()->GetPrimitive(PrimitiveType::Box, 1.0f);
    uint32_t movingBlockTexHandle = TextureManager::GetInstance()->Load("resources/Sprite/Original/GameBlock/MovingBlock.png");
    D3D12_GPU_DESCRIPTOR_HANDLE movingBlockGpuHandle = TextureManager::GetInstance()->GetGpuHandle(movingBlockTexHandle);
    uint32_t normalBlockTexHandle = TextureManager::GetInstance()->Load("resources/Sprite/Original/GameBlock/NormalBlockTop.png");
    D3D12_GPU_DESCRIPTOR_HANDLE normalBlockGpuHandle = TextureManager::GetInstance()->GetGpuHandle(normalBlockTexHandle);

    // 1. タイトルロゴ（1ファイル・11ボーン付き3D立体文字モデル）
    Model* logoModel = ModelManager::GetInstance()->GetModel("resources/Object/Original/TitleLogo", "title_logo.gltf");
    if (logoModel) {
        logoObj_ = std::make_unique<Object3D>();
        logoObj_->Initialize(device, logoModel);
        logoObj_->SetName("TitleLogo3D");
        logoObj_->SetLightingType(1);
        logoObj_->SetTranslation(params_.logoPos);
        logoObj_->SetScale(params_.logoScale);

        logoAnimator_ = std::make_unique<AnimatorComponent>();
        logoAnimator_->Initialize();
        logoAnimator_->SetModelData(logoModel->GetModelData());
        logoAnimator_->Stop();
        logoObj_->SetAnimator(logoAnimator_.get());
    }

    // 2. プレイヤーのガイコツモデル（アニメーションは既存のIdle/Walk/Jumpのみを再生）
    Model* skeletonModel = ModelManager::GetInstance()->GetModel("resources/Object/Original/gaikotu", "scene.gltf");
    if (skeletonModel) {
        uint32_t skeletonTex = TextureManager::GetInstance()->Load("resources/Object/Original/gaikotu/textures/mini_simple_material_primary_baseColor.png");
        skeletonModel->SetTextureHandle(TextureManager::GetInstance()->GetGpuHandle(skeletonTex));

        skeletonObj_ = std::make_unique<Object3D>();
        skeletonObj_->Initialize(device, skeletonModel);
        skeletonObj_->SetName("TitleSkeleton");
        skeletonObj_->SetLightingType(1);

        skeletonAnimator_ = std::make_unique<AnimatorComponent>();
        skeletonAnimator_->Initialize();
        skeletonAnimator_->SetModelData(skeletonModel->GetModelData());

        idleAnimation_ = LoadAnimationFile("resources/Object/Original/gaikotu", "scene.gltf", "Idle");
        walkAnimation_ = LoadAnimationFile("resources/Object/Original/gaikotu", "scene.gltf", "Walk");
        jumpAnimation_ = LoadAnimationFile("resources/Object/Original/gaikotu", "scene.gltf", "Jump");

        skeletonObj_->SetAnimator(skeletonAnimator_.get());
    }

    // 3. 動く床（マップのLiftBlockと同じMovingBlockテクスチャ・不透明PSO・ボックスマッピングで統一）
    if (boxPrimitive) {
        liftObj_ = std::make_unique<PrimitiveObject>();
        liftObj_->Initialize(device, boxPrimitive);
        liftObj_->SetName("TitleLift");
        liftObj_->SetBlendMode(BlendMode::kBlendModeNone);
        liftObj_->SetTextureHandle(movingBlockGpuHandle);
        liftObj_->SetColor({1.0f, 1.0f, 1.0f, 1.0f});
        liftObj_->SetLightingType(1);
        liftObj_->SetEnableBoxMapping(3.0f);
        liftObj_->SetUVTransform(TransformFunctions::MakeScaleMatrix(params_.liftScale));
    }

    // 4. Z軸向きのばね（マップのJumpBlockと同じjumpBlockモデル・色）とマップブロックの土台
    Model* springModel = ModelManager::GetInstance()->GetModel("resources/Object/Original/jumpBlock", "jumpBlock.gltf");
    if (springModel) {
        springObj_ = std::make_unique<Object3D>();
        springObj_->Initialize(device, springModel);
        springObj_->SetName("TitleSpring");
        springObj_->SetColor({1.0f, 0.50f, 0.0f, 1.0f});
        springObj_->SetLightingType(1);
    }

    if (boxPrimitive) {
        springBaseObj_ = std::make_unique<PrimitiveObject>();
        springBaseObj_->Initialize(device, boxPrimitive);
        springBaseObj_->SetName("TitleSpringBase");
        springBaseObj_->SetBlendMode(BlendMode::kBlendModeNone);
        springBaseObj_->SetTextureHandle(normalBlockGpuHandle);
        springBaseObj_->SetColor({1.0f, 1.0f, 1.0f, 1.0f});
        springBaseObj_->SetLightingType(1);
        springBaseObj_->SetEnableBoxMapping(3.0f);
        springBaseObj_->SetUVTransform(TransformFunctions::MakeScaleMatrix({1.0f, 1.0f, 1.0f}));
    }

    ApplyInitialTransforms();
    ResetSequence();
    UpdateCameraShake(0.0f, gameCamera);
}

void TitleDirector::ApplyInitialTransforms() {
    if (logoObj_) {
        logoObj_->SetTranslation(params_.logoPos);
        logoObj_->SetRotation({0.0f, 0.0f, 0.0f});
        logoObj_->SetScale(params_.logoScale);
        logoObj_->Update();
    }
    if (logoAnimator_) {
        logoAnimator_->Update();
    }
    if (logoObj_) {
        logoObj_->Update();
    }
}

void TitleDirector::ResetSequence() {
    ApplyInitialTransforms();

    for (auto& s : charSprings_) {
        s = CharSpringState{};
    }
    if (logoAnimator_) {
        logoAnimator_->ClearJointOverrides();
        logoAnimator_->Update();
    }

    liftPos_ = params_.liftStartPos;
    liftBounceY_ = 0.0f;
    liftBounceVel_ = 0.0f;

    springAnimating_ = false;
    springAmount_ = 0.0f;
    springVelocity_ = 0.0f;

    shakeTimer_ = 0.0f;
    shakeDuration_ = 0.0f;
    shakeStrength_ = 0.0f;

    bounceStep_ = 0;
    skeletonPos_ = {params_.entryStartX, params_.entryStartY, 0.0f};
    skeletonRot_ = {0.0f, -MathConstants::kHalfPi, 0.0f}; // 右向き
    skeletonScaleVec_ = {params_.skeletonScale, params_.skeletonScale, params_.skeletonScale};
    jumpStartPos_ = skeletonPos_;

    ChangePhase(Phase::kBounceOnTitle);
    SyncAllVisuals();
}

void TitleDirector::ChangePhase(Phase nextPhase) {
    phase_ = nextPhase;
    phaseTimer_ = 0.0f;

    switch (phase_) {
    case Phase::kBounceOnTitle:
        SetSkeletonAnim(jumpAnimation_.duration > 0.0f ? &jumpAnimation_ : &idleAnimation_, true);
        break;
    case Phase::kDropToLift:
        jumpStartPos_ = skeletonPos_;
        SetSkeletonAnim(jumpAnimation_.duration > 0.0f ? &jumpAnimation_ : &idleAnimation_, true);
        break;
    case Phase::kMoveOnLift:
        SetSkeletonAnim(&idleAnimation_, true);
        break;
    case Phase::kJumpToSpring:
        jumpStartPos_ = skeletonPos_;
        SetSkeletonAnim(jumpAnimation_.duration > 0.0f ? &jumpAnimation_ : &idleAnimation_, true);
        break;
    case Phase::kSpringRecoil:
        SetSkeletonAnim(&idleAnimation_, true);
        break;
    case Phase::kFlyToScreen:
        jumpStartPos_ = skeletonPos_;
        SetSkeletonAnim(jumpAnimation_.duration > 0.0f ? &jumpAnimation_ : &idleAnimation_, true);
        break;
    case Phase::kStickToScreen:
        SetSkeletonAnim(&idleAnimation_, true);
        break;
    }
}

void TitleDirector::SetSkeletonAnim(const Animation* anim, bool loop) {
    if (!skeletonAnimator_ || !anim || anim->duration <= 0.0f) return;
    if (currentSkeletonAnim_ != anim) {
        currentSkeletonAnim_ = anim;
        skeletonAnimator_->SetAnimation(*anim);
        skeletonAnimator_->SetTime(0.0f);
    }
    skeletonAnimator_->SetWrapMode(loop ? AnimationWrapMode::Loop : AnimationWrapMode::Once);
    skeletonAnimator_->Play();
}

void TitleDirector::Update(float deltaTime, GameCamera* gameCamera) {
    float dt = (std::min)(deltaTime, 0.05f);

    if (!isPaused_) {
        phaseTimer_ += dt;

        switch (phase_) {
        case Phase::kBounceOnTitle:
            UpdateBounceOnTitle(dt);
            break;
        case Phase::kDropToLift:
            UpdateDropToLift(dt);
            break;
        case Phase::kMoveOnLift:
            UpdateMoveOnLift(dt);
            break;
        case Phase::kJumpToSpring:
            UpdateJumpToSpring(dt);
            break;
        case Phase::kSpringRecoil:
            UpdateSpringRecoil(dt);
            break;
        case Phase::kFlyToScreen:
            UpdateFlyToScreen(dt);
            break;
        case Phase::kStickToScreen:
            UpdateStickToScreen(dt);
            break;
        }

        UpdateLogoCharSprings(dt);
        UpdateLiftReaction(dt);
        UpdateSpringAnimation(dt);
        UpdateCameraShake(dt, gameCamera);
    }

    SyncAllVisuals();
}

void TitleDirector::UpdateEditor(GameCamera* gameCamera) {
    ApplyInitialTransforms();
    liftPos_ = params_.liftStartPos;
    skeletonPos_ = {params_.entryStartX, params_.entryStartY, 0.0f};
    skeletonRot_ = {0.0f, -MathConstants::kHalfPi, 0.0f};
    skeletonScaleVec_ = {params_.skeletonScale, params_.skeletonScale, params_.skeletonScale};

    if (gameCamera) {
        gameCamera->SetOrthographic(false);
        gameCamera->SetFollowTarget(nullptr);
        gameCamera->SetFollowEnabled(false);
        gameCamera->SetTranslation(params_.cameraBasePos);
        gameCamera->SetRotation({0.0f, 0.0f, 0.0f});
        gameCamera->UpdateMatrix();
    }

    SyncAllVisuals();
}

void TitleDirector::UpdateBounceOnTitle(float dt) {
    (void)dt;
    float duration = (std::max)(0.05f, params_.bounceHopDuration);
    float t = (std::min)(phaseTimer_ / duration, 1.0f);

    int targetCharIdx = params_.bounceCharIndices[bounceStep_];
    Vector3 targetPos = GetLogoCharTopPos(targetCharIdx);
    if (bounceStep_ == 2) {
        targetPos.x += params_.lastBounceExtraX;
    }

    skeletonPos_ = EvalParabola(jumpStartPos_, targetPos, params_.bouncePeakHeight, t);
    skeletonRot_ = {0.0f, -MathConstants::kHalfPi, 0.0f};

    // 着地直前・直後の軽い伸縮でバウンド感を演出
    float s = params_.skeletonScale;
    if (t > 0.88f) {
        float sq = (t - 0.88f) / 0.12f;
        skeletonScaleVec_ = {s * (1.0f + 0.14f * sq), s * (1.0f - 0.16f * sq), s * (1.0f + 0.14f * sq)};
    } else if (t < 0.15f) {
        float st = 1.0f - (t / 0.15f);
        skeletonScaleVec_ = {s * (1.0f - 0.10f * st), s * (1.0f + 0.15f * st), s * (1.0f - 0.10f * st)};
    } else {
        skeletonScaleVec_ = {s, s, s};
    }

    if (t >= 1.0f) {
        // 踏まれた文字単体に沈み・傾きのリアクションを付与
        float tiltImpulse = (bounceStep_ == 1) ? 0.85f : -0.95f;
        TriggerCharBounce(targetCharIdx, -4.4f, tiltImpulse);

        bounceStep_++;
        if (bounceStep_ < 3) {
            jumpStartPos_ = targetPos;
            phaseTimer_ = 0.0f;
            SetSkeletonAnim(jumpAnimation_.duration > 0.0f ? &jumpAnimation_ : &idleAnimation_, true);
        } else {
            // 3回目のバウンドを終えて右側の動く床へ落下
            ChangePhase(Phase::kDropToLift);
        }
    }
}

void TitleDirector::UpdateDropToLift(float dt) {
    (void)dt;
    float duration = (std::max)(0.05f, params_.dropDuration);
    float t = (std::min)(phaseTimer_ / duration, 1.0f);

    liftPos_ = params_.liftStartPos;
    Vector3 liftTop = {liftPos_.x, liftPos_.y + params_.liftScale.y * 0.5f, liftPos_.z};
    skeletonPos_ = EvalParabola(jumpStartPos_, liftTop, params_.dropPeakHeight, t);
    skeletonRot_ = {0.0f, -MathConstants::kHalfPi, 0.0f};

    float s = params_.skeletonScale;
    skeletonScaleVec_ = {s, s, s};

    if (t >= 1.0f) {
        // リフト着地時の軽い沈み反応
        liftBounceVel_ = -2.2f;
        ChangePhase(Phase::kMoveOnLift);
    }
}

void TitleDirector::UpdateMoveOnLift(float dt) {
    (void)dt;
    float waitT = (std::max)(0.0f, params_.liftWaitBeforeMove);
    float moveDur = (std::max)(0.05f, params_.liftMoveDuration);

    float moveElapsed = (std::max)(0.0f, phaseTimer_ - waitT);
    float rawT = (std::min)(moveElapsed / moveDur, 1.0f);
    float easedT = SmoothStep01(rawT);

    // リフトは右（liftStartPos）から左（liftEndPos）へ移動
    liftPos_ = LerpVec3(params_.liftStartPos, params_.liftEndPos, easedT);
    skeletonPos_ = {liftPos_.x, liftPos_.y + params_.liftScale.y * 0.5f + liftBounceY_, liftPos_.z};

    // 移動の前半で左向き、終盤で奥（+Zのばね）向きへ振り返る
    if (rawT < 0.65f) {
        float turnT = SmoothStep01(rawT / 0.25f);
        float startY = -MathConstants::kHalfPi;
        float leftY = MathConstants::kHalfPi;
        skeletonRot_ = {0.0f, startY + WrapAngleDiff(startY, leftY) * turnT, 0.0f};
    } else {
        float turnT = SmoothStep01((rawT - 0.65f) / 0.35f);
        float leftY = MathConstants::kHalfPi;
        float backY = MathConstants::kPi;
        skeletonRot_ = {0.0f, leftY + WrapAngleDiff(leftY, backY) * turnT, 0.0f};
    }

    float s = params_.skeletonScale;
    skeletonScaleVec_ = {s, s, s};

    if (rawT >= 1.0f) {
        ChangePhase(Phase::kJumpToSpring);
    }
}

void TitleDirector::UpdateJumpToSpring(float dt) {
    (void)dt;
    float duration = (std::max)(0.05f, params_.jumpToSpringDuration);
    float t = (std::min)(phaseTimer_ / duration, 1.0f);

    liftPos_ = params_.liftEndPos;
    Vector3 springTarget = GetSpringFrontHitPos();
    skeletonPos_ = EvalParabola(jumpStartPos_, springTarget, params_.jumpToSpringPeakY, t);

    // ジャンプ方向（奥のばね向き）に合わせて体を傾ける
    float dx = springTarget.x - jumpStartPos_.x;
    float dz = springTarget.z - jumpStartPos_.z;
    float yaw = std::atan2(-dx, -dz); // -Z が正面(0)のモデル系に合わせる
    skeletonRot_ = {0.22f * std::sin(t * MathConstants::kPi), yaw, 0.0f};

    float s = params_.skeletonScale;
    skeletonScaleVec_ = {s, s, s};

    if (t >= 1.0f) {
        // Z軸向きばねの頭（手前面 -Z）に衝突！
        TriggerSpringBounce(-0.52f, -2.5f);
        ChangePhase(Phase::kSpringRecoil);
    }
}

void TitleDirector::UpdateSpringRecoil(float dt) {
    (void)dt;
    float duration = (std::max)(0.05f, params_.springRecoilDuration);
    float t = (std::min)(phaseTimer_ / duration, 1.0f);

    // ばねが縮むのに合わせてガイコツも少し奥へ押し込まれ、手前向きに反転する
    Vector3 hitPos = GetSpringFrontHitPos();
    float compressOffsetZ = std::sin(t * MathConstants::kPi) * 0.42f;
    skeletonPos_ = {hitPos.x, hitPos.y, hitPos.z + compressOffsetZ};

    float startYaw = MathConstants::kPi;
    skeletonRot_ = {0.0f, startYaw + WrapAngleDiff(startYaw, 0.0f) * SmoothStep01(t), 0.0f};

    float s = params_.skeletonScale;
    float squashZ = 1.0f - 0.30f * std::sin(t * MathConstants::kPi);
    float stretchXY = 1.0f + 0.16f * std::sin(t * MathConstants::kPi);
    skeletonScaleVec_ = {s * stretchXY, s * stretchXY, s * squashZ};

    if (t >= 1.0f) {
        // 手前側（-Z）へ向けて一気に発射！
        TriggerSpringBounce(0.55f, 8.5f);
        ChangePhase(Phase::kFlyToScreen);
    }
}

void TitleDirector::UpdateFlyToScreen(float dt) {
    (void)dt;
    float duration = (std::max)(0.05f, params_.flyToScreenDuration);
    float t = (std::min)(phaseTimer_ / duration, 1.0f);

    // ゆっくりふんわり手前に向かって飛んでくるイージング（EaseOutSine + SmoothStep寄り）
    float inv = 1.0f - t;
    float flyT = 1.0f - inv * inv * (0.65f + 0.35f * inv);
    flyT = std::clamp(flyT, 0.0f, 1.0f);

    Vector3 pos = LerpVec3(jumpStartPos_, params_.screenStickPos, flyT);
    // ふんわり山なりの弧を描きながら飛んでくる
    pos.y += std::sin(t * MathConstants::kPi) * params_.flyToScreenArcY;
    skeletonPos_ = pos;

    // ゆっくり回転しながら正面を向く
    skeletonRot_ = {
        std::sin(t * MathConstants::kPi) * 0.22f,
        0.0f,
        (1.0f - SmoothStep01(t)) * MathConstants::kTwoPi
    };

    float s = params_.skeletonScale;
    skeletonScaleVec_ = {s, s, s};

    if (t >= 1.0f) {
        // 画面に軽く張り付き（控えめなシェイク）
        shakeStrength_ = params_.shakeStrength;
        shakeDuration_ = params_.shakeDuration;
        shakeTimer_ = params_.shakeDuration;
        ChangePhase(Phase::kStickToScreen);
    }
}

void TitleDirector::UpdateStickToScreen(float dt) {
    (void)dt;
    float s = params_.skeletonScale;

    // ループせず画面下寄りに張り付いたまま待機（顔がしっかり見える向き・サイズを維持）
    float impactT = (std::min)(phaseTimer_ / 0.25f, 1.0f);
    float flatPulse = (1.0f - impactT) * std::cos(impactT * MathConstants::kPi * 1.5f);
    float idleBreath = std::sin(phaseTimer_ * 2.5f) * 0.02f;

    skeletonPos_ = params_.screenStickPos;
    skeletonRot_ = {0.0f, 0.0f, 0.04f * std::sin(phaseTimer_ * 10.0f) * (1.0f - impactT)};
    skeletonScaleVec_ = {
        s * (1.06f + 0.08f * flatPulse),
        s * (1.02f + 0.06f * flatPulse + idleBreath),
        s * 0.55f
    };
}

void TitleDirector::UpdateLogoCharSprings(float dt) {
    if (!logoAnimator_) return;

    constexpr float kStiffness = 260.0f;
    constexpr float kDamping = 14.0f;
    constexpr float kTiltStiffness = 210.0f;
    constexpr float kTiltDamping = 12.0f;
    constexpr float kSquashStiffness = 280.0f;
    constexpr float kSquashDamping = 15.0f;

    char jointName[16]{};

    for (int i = 0; i < kLogoCharCount; ++i) {
        CharSpringState& c = charSprings_[i];

        float forceY = -kStiffness * c.offsetY - kDamping * c.velocityY;
        c.velocityY += forceY * dt;
        c.offsetY += c.velocityY * dt;

        float forceTilt = -kTiltStiffness * c.tiltZ - kTiltDamping * c.tiltVelocityZ;
        c.tiltVelocityZ += forceTilt * dt;
        c.tiltZ += c.tiltVelocityZ * dt;

        float forceSquash = -kSquashStiffness * c.squash - kSquashDamping * c.squashVelocity;
        c.squashVelocity += forceSquash * dt;
        c.squash += c.squashVelocity * dt;

        if (std::abs(c.offsetY) < 0.0005f && std::abs(c.velocityY) < 0.001f &&
            std::abs(c.tiltZ) < 0.0005f && std::abs(c.tiltVelocityZ) < 0.001f &&
            std::abs(c.squash) < 0.0005f && std::abs(c.squashVelocity) < 0.001f) {
            c = CharSpringState{};
        }

        std::snprintf(jointName, sizeof(jointName), "char_%02d", i);
        logoAnimator_->SetJointTranslationOverride(jointName, Vector3{0.0f, c.offsetY, 0.0f});
        logoAnimator_->SetJointRotationOverride(jointName, MakeRotationZQuaternion(c.tiltZ));
        float sx = (std::max)(0.5f, 1.0f - c.squash * 0.45f);
        float sy = (std::max)(0.5f, 1.0f + c.squash);
        logoAnimator_->SetJointScaleOverride(jointName, Vector3{sx, sy, 1.0f});
    }
}

void TitleDirector::UpdateLiftReaction(float dt) {
    constexpr float kLiftStiffness = 220.0f;
    constexpr float kLiftDamping = 14.0f;

    float force = -kLiftStiffness * liftBounceY_ - kLiftDamping * liftBounceVel_;
    liftBounceVel_ += force * dt;
    liftBounceY_ += liftBounceVel_ * dt;

    if (std::abs(liftBounceY_) < 0.0005f && std::abs(liftBounceVel_) < 0.001f) {
        liftBounceY_ = 0.0f;
        liftBounceVel_ = 0.0f;
    }
}

void TitleDirector::UpdateSpringAnimation(float dt) {
    if (!springAnimating_) return;

    constexpr float kSpringStiffness = 240.0f;
    constexpr float kSpringDamping = 10.0f;

    const int subSteps = 2;
    float subDt = dt / static_cast<float>(subSteps);
    for (int i = 0; i < subSteps; ++i) {
        float force = -kSpringStiffness * springAmount_ - kSpringDamping * springVelocity_;
        springVelocity_ += force * subDt;
        springAmount_ += springVelocity_ * subDt;
    }

    if (std::abs(springAmount_) < 0.001f && std::abs(springVelocity_) < 0.005f) {
        springAmount_ = 0.0f;
        springVelocity_ = 0.0f;
        springAnimating_ = false;
    }
}

void TitleDirector::UpdateCameraShake(float dt, GameCamera* gameCamera) {
    Vector3 shakeOffset{0.0f, 0.0f, 0.0f};
    if (shakeTimer_ > 0.0f && shakeDuration_ > 0.0f) {
        shakeTimer_ = (std::max)(0.0f, shakeTimer_ - dt);
        float progress = shakeTimer_ / shakeDuration_;
        float curStrength = shakeStrength_ * progress;
        float rx = ((static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f) * curStrength;
        float ry = ((static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f) * curStrength;
        shakeOffset = {rx, ry, 0.0f};
    }

    Vector3 camPos = {
        params_.cameraBasePos.x + shakeOffset.x,
        params_.cameraBasePos.y + shakeOffset.y,
        params_.cameraBasePos.z + shakeOffset.z
    };

    if (gameCamera) {
        gameCamera->SetOrthographic(false);
        gameCamera->SetFollowTarget(nullptr);
        gameCamera->SetFollowEnabled(false);
        gameCamera->SetTranslation(camPos);
        gameCamera->SetRotation({0.0f, 0.0f, 0.0f});
        gameCamera->SetFov(0.45f);
        gameCamera->SetNearClip(0.1f);
        gameCamera->SetFarClip(1000.0f);
        gameCamera->UpdateMatrix();
    } else {
        auto* dxCommon = DirectXCommon::GetInstance();
        float aspect = (dxCommon && dxCommon->GetWindowHeight() > 0)
                           ? static_cast<float>(dxCommon->GetWindowWidth()) / static_cast<float>(dxCommon->GetWindowHeight())
                           : (1280.0f / 720.0f);
        Matrix4x4 view = TransformFunctions::MakeViewMatrix({0.0f, 0.0f, 0.0f}, camPos);
        Matrix4x4 proj = TransformFunctions::MakePerspectiveFovMatrix(0.45f, aspect, 0.1f, 1000.0f);
        CameraManager::GetInstance()->SetCameraInfo(camPos, view, proj);
    }
}

void TitleDirector::SyncAllVisuals() {
    if (logoAnimator_) {
        logoAnimator_->Update();
    }
    if (logoObj_) {
        logoObj_->SetTranslation(params_.logoPos);
        logoObj_->SetScale(params_.logoScale);
        logoObj_->Update();
    }

    if (skeletonAnimator_) {
        skeletonAnimator_->Update();
    }
    if (skeletonObj_) {
        skeletonObj_->SetTranslation(skeletonPos_);
        skeletonObj_->SetRotation(skeletonRot_);
        skeletonObj_->SetScale(skeletonScaleVec_);
        skeletonObj_->Update();
    }

    if (liftObj_) {
        liftObj_->SetTranslation({liftPos_.x, liftPos_.y + liftBounceY_, liftPos_.z});
        liftObj_->SetRotation({0.0f, 0.0f, 0.0f});
        liftObj_->SetScale(params_.liftScale);
        liftObj_->SetUVTransform(TransformFunctions::MakeScaleMatrix(params_.liftScale));
        liftObj_->Update();
    }

    // Z軸横向きばね: ローカル+Yが-Z（手前）を向くため、ローカルYスケールで前後に伸び縮みする
    float mainFactor = (std::max)(0.25f, 1.0f + springAmount_);
    float crossFactor = (std::max)(0.40f, 1.0f - springAmount_ * 0.35f);
    if (springObj_) {
        float baseS = params_.springScale;
        Vector3 spScale = {baseS * crossFactor, baseS * mainFactor, baseS * crossFactor};
        // 土台側（+Z側）をなるべく固定し、頭（-Z側）が手前に伸縮するように位置補正
        float lengthDeltaZ = (spScale.y - baseS) * 0.85f;
        springObj_->SetTranslation({params_.springPos.x, params_.springPos.y, params_.springPos.z - lengthDeltaZ});
        springObj_->SetRotation({-MathConstants::kHalfPi, 0.0f, 0.0f});
        springObj_->SetScale(spScale);
        springObj_->Update();
    }

    if (springBaseObj_) {
        float baseSize = params_.springScale * 2.0f; // springScale=0.5 のとき 1.0x1.0x1.0（マップ1ブロックと同寸）
        float baseOffsetZ = params_.springScale * 1.0f + baseSize * 0.5f;
        springBaseObj_->SetTranslation({params_.springPos.x, params_.springPos.y, params_.springPos.z + baseOffsetZ});
        springBaseObj_->SetRotation({0.0f, 0.0f, 0.0f});
        springBaseObj_->SetScale({baseSize, baseSize, baseSize});
        springBaseObj_->SetUVTransform(TransformFunctions::MakeScaleMatrix({baseSize, baseSize, baseSize}));
        springBaseObj_->Update();
    }
}

void TitleDirector::TriggerCharBounce(int charIndex, float impulseY, float impulseTiltZ) {
    if (charIndex < 0 || charIndex >= kLogoCharCount) return;

    charSprings_[charIndex].velocityY += impulseY;
    charSprings_[charIndex].tiltVelocityZ += impulseTiltZ;
    charSprings_[charIndex].squashVelocity -= 3.2f;

    // 隣接文字にもごくわずかな連動揺れを伝える
    if (charIndex - 1 >= 0) {
        charSprings_[charIndex - 1].velocityY += impulseY * 0.25f;
    }
    if (charIndex + 1 < kLogoCharCount) {
        charSprings_[charIndex + 1].velocityY += impulseY * 0.25f;
    }
}

void TitleDirector::TriggerSpringBounce(float initialAmount, float initialVelocity) {
    springAnimating_ = true;
    springAmount_ = initialAmount;
    springVelocity_ = initialVelocity;
}

Vector3 TitleDirector::GetLogoCharTopPos(int charIndex) const {
    if (logoObj_) {
        char jointName[16]{};
        std::snprintf(jointName, sizeof(jointName), "char_%02d", std::clamp(charIndex, 0, kLogoCharCount - 1));
        if (auto pos = logoObj_->GetJointWorldPosition(jointName)) {
            return {pos->x, params_.logoPos.y + params_.charTopOffsetY * params_.logoScale.y, pos->z};
        }
    }
    float normalized = (static_cast<float>(charIndex) - 5.0f) * 0.68f;
    return {
        params_.logoPos.x + normalized * params_.logoScale.x,
        params_.logoPos.y + params_.charTopOffsetY * params_.logoScale.y,
        params_.logoPos.z
    };
}

Vector3 TitleDirector::GetSpringFrontHitPos() const {
    // ばねの頭（-Z側先端）の手前側衝突位置
    float headOffsetZ = params_.springScale * 1.45f + 0.30f;
    return {params_.springPos.x, params_.springPos.y - 0.35f, params_.springPos.z - headOffsetZ};
}

Vector3 TitleDirector::EvalParabola(const Vector3& start, const Vector3& end, float arcHeight, float t) const {
    float c = std::clamp(t, 0.0f, 1.0f);
    Vector3 p = LerpVec3(start, end, c);
    p.y += 4.0f * arcHeight * c * (1.0f - c);
    return p;
}

void TitleDirector::Draw() {
    if (logoObj_) {
        logoObj_->Draw();
    }
    if (liftObj_) {
        liftObj_->Draw();
    }
    if (springBaseObj_) {
        springBaseObj_->Draw();
    }
    if (springObj_) {
        springObj_->Draw();
    }
    if (skeletonObj_) {
        skeletonObj_->Draw();
    }
}

std::vector<Object3D*> TitleDirector::GetObjects() const {
    std::vector<Object3D*> list;
    if (logoObj_) list.push_back(logoObj_.get());
    if (skeletonObj_) list.push_back(skeletonObj_.get());
    if (springObj_) list.push_back(springObj_.get());
    return list;
}

void TitleDirector::DisplayImGui() {
#ifdef USE_IMGUI
    if (ImGui::Begin("Title Director")) {
        const char* phaseNames[] = {
            "1: BounceOnTitle",
            "2: DropToLift",
            "3: MoveOnLift",
            "4: JumpToSpring",
            "5: SpringRecoil",
            "6: FlyToScreen",
            "7: StickToScreen"
        };
        int phaseIdx = static_cast<int>(phase_);
        ImGui::Text("Phase: %s (t=%.2fs)", phaseNames[phaseIdx], phaseTimer_);
        ImGui::Checkbox("Pause Sequence", &isPaused_);
        ImGui::SameLine();
        if (ImGui::Button("Restart Sequence")) {
            ResetSequence();
        }

        if (ImGui::TreeNode("Camera & Logo")) {
            ImGui::DragFloat3("Camera Base Pos", &params_.cameraBasePos.x, 0.05f);
            ImGui::DragFloat3("Logo Pos", &params_.logoPos.x, 0.05f);
            ImGui::DragFloat3("Logo Scale", &params_.logoScale.x, 0.02f, 0.1f, 3.0f);
            ImGui::DragFloat("Char Top Offset Y", &params_.charTopOffsetY, 0.02f);
            ImGui::DragInt3("Bounce Char Indices", params_.bounceCharIndices.data(), 0.1f, 0, kLogoCharCount - 1);
            ImGui::DragFloat("Last Bounce Extra X", &params_.lastBounceExtraX, 0.02f, -1.0f, 2.0f);
            if (ImGui::Button("Test Bounce 1")) TriggerCharBounce(params_.bounceCharIndices[0], -4.4f, -0.95f);
            ImGui::SameLine();
            if (ImGui::Button("Test Bounce 2")) TriggerCharBounce(params_.bounceCharIndices[1], -4.4f, 0.85f);
            ImGui::SameLine();
            if (ImGui::Button("Test Bounce 3")) TriggerCharBounce(params_.bounceCharIndices[2], -4.4f, -0.95f);
            ImGui::TreePop();
        }

        if (ImGui::TreeNode("Lift & Spring & Stick")) {
            ImGui::DragFloat("Skeleton Scale", &params_.skeletonScale, 0.02f, 0.1f, 3.0f);
            ImGui::DragFloat3("Lift Start (Right)", &params_.liftStartPos.x, 0.05f);
            ImGui::DragFloat3("Lift End (Left)", &params_.liftEndPos.x, 0.05f);
            ImGui::DragFloat3("Spring Pos", &params_.springPos.x, 0.05f);
            ImGui::DragFloat("Spring Scale", &params_.springScale, 0.02f, 0.1f, 3.0f);
            ImGui::DragFloat3("Screen Stick Pos", &params_.screenStickPos.x, 0.05f);
            ImGui::DragFloat("Fly To Screen Duration", &params_.flyToScreenDuration, 0.02f, 0.1f, 5.0f);
            ImGui::DragFloat("Fly To Screen Arc Y", &params_.flyToScreenArcY, 0.02f, 0.0f, 4.0f);
            ImGui::DragFloat("Shake Strength", &params_.shakeStrength, 0.01f, 0.0f, 2.0f);
            ImGui::TreePop();
        }
    }
    ImGui::End();
#endif
}

#include "Player2D.h"

Player2D::Player2D() = default;
Player2D::~Player2D() = default;
#include "States/PlayerStates.h"
#include "Renderer/DirectXCommon/DirectXCommon.h"
#include "../MapChip2D.h"
#include "Graphics/Camera/GameCamera.h"
#include "Graphics/TextureManager.h"
#include "Editor/Replay/ReplayManager.h"
#include "Resource/Model/ModelManager.h"
#include "Component/ColliderComponent.h"
#include "Core/MathConstants.h"
#include <cmath>
#include <algorithm>
#include <filesystem>
#ifdef USE_IMGUI
#include "../../externals/imgui/imgui.h"
#endif

// -------------------------------------------------------------------
// 通常移動・アクション関連
// -------------------------------------------------------------------
void Player2D::ResetActionFlags() {
    state_.isDead_ = false;
    state_.isGoal_ = false;
    state_.isRespawning_ = false;
    state_.isGrabbingVine_ = false;
    state_.vineAngle_ = 0.0f;
}

void Player2D::UpdateWallJumpTimer(float deltaTime) {
    if (state_.wallJumpTimer_ > 0.0f) {
        state_.wallJumpTimer_ -= deltaTime;
    }
}

void Player2D::UpdatePhysics(float deltaTime) {
    // 内部で保持している state_ や visuals_ を直接渡す
    physics_.Update(state_, params_, currentInput_, visuals_, deltaTime, this);
}

void Player2D::UpdateRunDust(float deltaTime) {
    if (state_.isOnGround_ && std::abs(state_.velocity_.x) > 0.1f) {
        state_.runDustTimer_ += deltaTime;
        if (state_.runDustTimer_ >= params_.runDustInterval_) {
            state_.runDustTimer_ = 0.0f;
            float dirX = (state_.velocity_.x > 0.0f) ? 1.0f : -1.0f;
            visuals_.SpawnRunDust({state_.position_.x - dirX * params_.halfWidth_, state_.position_.y - params_.halfHeight_, 0.0f}, dirX);
        }
    } else {
        state_.runDustTimer_ = 0.0f;
    }
}

void Player2D::UpdateVisualColor() {
    visuals_.SetColor((state_.isDashing_ || !state_.canDash_) ? params_.colorDashed_ : params_.colorNormal_);
}

// -------------------------------------------------------------------
// 死亡演出関連
// -------------------------------------------------------------------
void Player2D::StartDeathSequence(bool isFallDeath) {
    state_.isDead_ = true;
    state_.isRespawning_ = false;
    state_.isGrabbingVine_ = false;
    state_.vineAngle_ = 0.0f;
    state_.deathTimer_ = 0.0f;
    state_.isDashing_ = false;
    state_.hasDashInertia_ = false;
    state_.dashJumpWindowTimer_ = 0.0f;
    state_.lastDashDirX_ = 0.0f;
    state_.jumpBufferTimer_ = 0.0f;
    state_.coyoteTimer_ = 0.0f;
    state_.isJumping_ = false;
    state_.minJumpTimer_ = 0.0f;

    if (isFallDeath) {
        state_.velocity_.y = -5.0f;
        state_.velocity_.x *= 0.2f;
        TimeManager::GetInstance().SetTimeScale(1.0f);
    } else {
        state_.velocity_ = {state_.velocity_.x > 0.0f ? -2.5f : (state_.velocity_.x < 0.0f ? 2.5f : -2.5f), 4.0f, 0.0f};
        TimeManager::GetInstance().SetTimeScale(0.3f); // スローモーション
    }

#ifdef USE_IMGUI
    visuals_.LoadDeathParticle(params_.deathParticlePath_);
#endif
    visuals_.SpawnDeathParticle(state_.position_);
}

void Player2D::UpdateDeathKnockback(float deltaTime) {
    state_.deathTimer_ += deltaTime;
    // ノックバック移動
    state_.velocity_.y += params_.gravity_ * deltaTime;
    state_.position_.x += state_.velocity_.x * deltaTime;
    state_.position_.y += state_.velocity_.y * deltaTime;
}

void Player2D::RespawnAt(const Vector3 &respawnPos) {
    // 死亡時専用のリスポーン初期化（スコア state_.score_ はリセットせず維持！）
    state_.position_ = respawnPos;
    state_.velocity_ = { 0.0f, 0.0f, 0.0f };
    state_.isOnGround_ = false;
    state_.isDead_ = false;
    state_.deathTimer_ = 0.0f;
    state_.canDash_ = true;
    state_.isDashing_ = false;
    state_.dashTimer_ = 0.0f;
    state_.hasDashInertia_ = false;
    state_.dashJumpWindowTimer_ = 0.0f;
    state_.lastDashDirX_ = 0.0f;
    state_.facingDirectionX_ = 1.0f;
    state_.jumpBufferTimer_ = 0.0f;
    state_.coyoteTimer_ = 0.0f;
    state_.isJumping_ = false;
    state_.minJumpTimer_ = 0.0f;
    state_.wallJumpDirLockTimer_ = 0.0f;
    state_.lockedDirectionX_ = 0.0f;
    state_.wallJumpTimer_ = 0.0f;
    state_.isTouchingWallRight_ = false;
    state_.isTouchingWallLeft_ = false;
    state_.wasTouchingWallRight_ = false;
    state_.wasTouchingWallLeft_ = false;
    state_.isWallSliding_ = false;
    state_.isWallClinging_ = false;
    state_.wasWallPose_ = false;
    state_.wallClingReleaseTimer_ = 0.0f;
    RefillStamina();

    // 動く足場の慣性を確実にリセット
    state_.isOnMovingPlatform_ = false;
    state_.standingPlatformCollider_ = nullptr;
    state_.wallPlatformCollider_ = nullptr;
    state_.platformVelocity_ = { 0.0f, 0.0f, 0.0f };
    state_.recentPlatformVelocity_ = { 0.0f, 0.0f, 0.0f };
    state_.wallPlatformVelocity_ = { 0.0f, 0.0f, 0.0f };
    state_.platformInertiaTimer_ = 0.0f;
    state_.externalVelocityX_ = 0.0f;
    state_.externalVelocityTimer_ = 0.0f;
    state_.initialExternalVelocityX_ = 0.0f;
    state_.springControlDisableTimer_ = 0.0f;
    state_.hitstopTimer_ = 0.0f;
    state_.isGrabbingVine_ = false;
    state_.vineAngle_ = 0.0f;
    state_.climbingUpTimer_ = 0.0f;
    state_.climbLandingTimer_ = 0.0f;
    if (camera_) {
        camera_->SetFollowTarget(&state_.position_);
        camera_->SnapToTarget();
    }

    visuals_.ClearEffects();

    // リスポーン演出ステートへ遷移
    ChangeState(std::make_unique<PlayerRespawnState>());
}

// -------------------------------------------------------------------
// リスポーン演出関連
// -------------------------------------------------------------------
void Player2D::StartRespawnSequence() {
    state_.isRespawning_ = true;
    state_.respawnTimer_ = 0.0f;
    RefillStamina();
    visuals_.ResetRotation(state_.facingDirectionX_);
    visuals_.SetRespawnVisual(state_.position_, params_, 0.0f);
}

void Player2D::FinishRespawn() {
    state_.isRespawning_ = false;
    visuals_.SetRespawnVisual(state_.position_, params_, 1.0f);
}

// -------------------------------------------------------------------
// ゴール演出関連
// -------------------------------------------------------------------
void Player2D::StartGoalSequence() {
    state_.isGoal_ = true;
    state_.goalTimer_ = 0.0f;
    state_.velocity_ = {0.0f, 0.0f, 0.0f};
    state_.isDashing_ = false;
    state_.hasDashInertia_ = false;
    state_.dashJumpWindowTimer_ = 0.0f;
    state_.lastDashDirX_ = 0.0f;
    state_.jumpBufferTimer_ = 0.0f;
    state_.coyoteTimer_ = 0.0f;
    state_.isJumping_ = false;
    state_.minJumpTimer_ = 0.0f;
    visuals_.SpawnConfetti(state_.position_);
}

void Player2D::UpdateGoalTimer(float deltaTime) {
    state_.goalTimer_ += deltaTime;
    state_.velocity_ = {0.0f, 0.0f, 0.0f};
}

void Player2D::Initialize() {
    Log("Player2D::Initialize: Start\n");
    PlayerConfig::Load(params_, "resources/json/shared/Player/player_parameters.json");
    RefillStamina();
    Log("Player2D::Initialize: Config loaded\n");

    Microsoft::WRL::ComPtr<ID3D12Device> device;
    device = DirectXCommon::GetInstance()->GetDevice();

    Log("Player2D::Initialize: Getting Primitive\n");
    Primitive* boxPrimitive = PrimitiveManager::GetInstance()->GetPrimitive(PrimitiveType::Box, 1.0f);
    Log("Player2D::Initialize: Loading Texture\n");
    uint32_t texHandle = TextureManager::GetInstance()->Load("resources/Object/School/human/white.png");
    Log("Player2D::Initialize: Getting Ring Primitive\n");
    Primitive* ringPrimitive = PrimitiveManager::GetInstance()->GetRing(0.8f, 1.0f, 32, 0.0f, MathConstants::kTwoPi, {1,1,1,1}, {1,1,1,1}, false);
    
    Log("Player2D::Initialize: Loading Player 3D Model\n");
    Model* playerModel = ModelManager::GetInstance()->GetModel("resources/Object/Original/gaikotu", "scene.gltf");
    if (playerModel) {
        uint32_t playerTexIndex = TextureManager::GetInstance()->Load("resources/Object/Original/gaikotu/textures/mini_simple_material_primary_baseColor.png");
        playerModel->SetTextureHandle(TextureManager::GetInstance()->GetGpuHandle(playerTexIndex));
    }

    Log("Player2D::Initialize: Init Visuals\n");
    visuals_.Initialize(device.Get(), boxPrimitive, ringPrimitive, texHandle, playerModel);
    visuals_.LoadDeathParticle(params_.deathParticlePath_);

    // 初期ステートの設定（ポリモーフィズム）
    ChangeState(std::make_unique<PlayerNormalState>());

    if (GetGameObject()) {
        bodyCollider_ = GetGameObject()->GetComponent<BoxColliderComponent>();
        if (!bodyCollider_) {
            bodyCollider_ = GetGameObject()->AddComponent<BoxColliderComponent>();
        }
        bodyCollider_->SetLayerMask(kLayerPlayer);
        bodyCollider_->SetIsSolid(false);

        headCollider_ = GetGameObject()->AddComponent<BoxColliderComponent>();
        headCollider_->SetLayerMask(kLayerPlayerHead);
        headCollider_->SetIsSolid(false);

        SyncCollider();
    }

    Log("Player2D::Initialize: Finish\n");
}

void Player2D::FindSpawnPoint(const MapChip2D& map) {
    if (map.HasPlayerSpawn()) {
        state_.startPosition_ = map.GetPlayerSpawnWorldPosition(state_.startPosition_);
        state_.position_ = state_.startPosition_;
        state_.lastCheckpointPosition_ = state_.startPosition_;
        state_.checkpointScore_ = 0;
        state_.score_ = 0;
        state_.currentRoomIndex_ = -1;
        RefillStamina();
        if (GetGameObject()) {
            if (auto *tc = GetGameObject()->GetComponent<TransformComponent>()) {
                tc->SetPosition(state_.position_);
            }
        }
    }
}

void Player2D::UpdateWithMap(MapChip2D& map, bool isTransitioning, bool canControl) {
    input_.Update(currentInput_);
    if (!canControl) {
        currentInput_ = InputState{};
        state_.velocity_.x = 0.0f;
    } else if (!isTransitioning && !(ReplayManager::GetInstance()->IsPlaying() && ReplayManager::GetInstance()->IsPaused())) {
        autoPlayBridge_.Update(state_, map, currentInput_, TimeManager::GetInstance().GetDeltaTime());
    }
    // パラメータに基づいてPrimitiveObjectのスケールを常に反映させる（JSONロード時のバグ対策）
    // リプレイ再生中でかつ一時停止中の場合、物理演算や各種タイマー進行を停止する
    if (ReplayManager::GetInstance()->IsPlaying() && ReplayManager::GetInstance()->IsPaused()) {
        state_.stuckTimer_ = 0.0f;
        state_.prevPositionForBugCheck_ = state_.position_;
        visuals_.SyncTransform(state_.position_, params_);
        if (GetGameObject()) {
            if (auto *tc = GetGameObject()->GetComponent<TransformComponent>()) {
                tc->SetPosition(state_.position_);
            }
        }
        return;
    }

    float deltaTime = TimeManager::GetInstance().GetDeltaTime();

    // カメラスライド（ルーム遷移）中の硬直処理
    if (isTransitioning) {
        visuals_.SyncTransform(state_.position_, params_);
        return;
    }

    // ステートマシンによるポリモーフィックな更新処理
    if (currentState_) {
        currentState_->Update(this, map, deltaTime);
    }

    state_.prevPositionForBugCheck_ = state_.position_;

    // パーティクルや見た目のベース更新 (移動・物理計算後の最新ステートを反映)
    visuals_.Update(state_, params_, deltaTime);

    if (GetGameObject()) {
        if (auto *tc = GetGameObject()->GetComponent<TransformComponent>()) {
            tc->SetPosition(state_.position_);
        }
    }
}

void Player2D::Draw() {
    SyncCollider();
    visuals_.Draw(state_, params_);
}

void Player2D::DisplayImGui() {
#ifdef USE_IMGUI
    bool isTreeNodeOpen = ImGui::TreeNode("プレイヤー2D (Player2D)");
    static bool wasTreeNodeOpen = false;

    // ツリーノードが開かれた瞬間にJSONをロードする
    if (isTreeNodeOpen && !wasTreeNodeOpen) {
        PlayerConfig::Load(params_, "resources/json/shared/Player/player_parameters.json");
    }
    wasTreeNodeOpen = isTreeNodeOpen;

    if (isTreeNodeOpen) {
        if (ImGui::Button("パラメータ保存 (Save)")) {
            std::filesystem::create_directories("resources/json/shared/Player");
            PlayerConfig::Save(params_, "resources/json/shared/Player/player_parameters.json");
        }
        ImGui::SameLine();
        if (ImGui::Button("パラメータ読込 (Load)")) {
            PlayerConfig::Load(params_, "resources/json/shared/Player/player_parameters.json");
        }

        ImGui::Separator();
        ImGui::Text("プリセット一時適用 (※ファイル保存はされません)");
        if (ImGui::Button("現実的物理 (リアル志向アクション)")) {
            params_.gravity_ = -15.0f;
            params_.jumpPower_ = 6.5f;
            params_.moveSpeed_ = 4.5f;
            params_.maxFallSpeed_ = -30.0f;
            params_.wallClimbSpeed_ = 2.0f;
            params_.wallSlideSpeed_ = -3.0f;
            params_.wallJumpPower_ = { 4.0f, 5.5f };
            params_.dashSpeed_ = 8.0f;
            params_.dashDuration_ = 0.15f;
            params_.dashInertiaDecayGround_ = 15.0f;
        }
        ImGui::SameLine();
        if (ImGui::Button("完全現実 (人間シミュレーション)")) {
            params_.gravity_ = -9.8f;
            params_.jumpPower_ = 4.2f;
            params_.moveSpeed_ = 3.8f;
            params_.maxFallSpeed_ = -45.0f;
            params_.wallClimbSpeed_ = 1.0f;
            params_.wallSlideSpeed_ = -4.0f;
            params_.wallJumpPower_ = { 2.5f, 3.5f };
            params_.dashSpeed_ = 6.0f;
            params_.dashDuration_ = 0.15f;
            params_.dashInertiaDecayGround_ = 12.0f;
        }
        ImGui::Separator();

        ImGui::DragFloat3("座標", &state_.position_.x, 0.1f);
        ImGui::DragFloat3("速度", &state_.velocity_.x, 0.1f);

        if (currentState_) {
            const Vector4 c = currentState_->GetDebugColor();
            ImGui::TextColored(ImVec4(c.x, c.y, c.z, c.w), "現在の状態: %s", currentState_->GetStateName());
        }
        
        ImGui::Text("接地状態: %s", state_.isOnGround_ ? "True" : "False");
        ImGui::Text("壁スライド: %s", state_.isWallSliding_ ? "True" : "False");
        ImGui::Text("壁しがみつき: %s", state_.isWallClinging_ ? "True" : "False");
        ImGui::Text("右壁接触: %s", state_.isTouchingWallRight_ ? "True" : "False");
        ImGui::Text("左壁接触: %s", state_.isTouchingWallLeft_ ? "True" : "False");
        
        ImGui::Text("現在のスタミナ: %.1f / %.1f", state_.stamina_, params_.maxStamina_);
        if (state_.isExhausted_) {
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "(疲労状態)");
        }

        if (ImGui::TreeNode("基本移動")) {
            ImGui::DragFloat("移動速度", &params_.moveSpeed_, 0.1f, 0.0f, 30.0f);
            ImGui::DragFloat("地上加速度 (慣性)", &params_.groundAcceleration_, 1.0f, 0.0f, 1000.0f);
            ImGui::DragFloat("地上減速度 (慣性)", &params_.groundDeceleration_, 1.0f, 0.0f, 1000.0f);
            ImGui::DragFloat("空中加速度 (慣性)", &params_.airAcceleration_, 1.0f, 0.0f, 1000.0f);
            ImGui::DragFloat("空中減速度 (慣性)", &params_.airDeceleration_, 1.0f, 0.0f, 1000.0f);
            ImGui::DragFloat("振り返り回転時間 (秒)", &params_.turnDuration_, 0.01f, 0.0f, 1.0f);
            ImGui::DragFloat("ジャンプ力", &params_.jumpPower_, 0.1f, 0.0f, 30.0f);
            ImGui::DragFloat("最低ジャンプ時間 (秒)", &params_.minJumpDuration_, 0.005f, 0.0f, 0.5f);
            ImGui::DragFloat("ジャンプ離し時速度倍率", &params_.jumpCutMultiplier_, 0.01f, 0.0f, 1.0f);
            ImGui::DragFloat("重力", &params_.gravity_, 0.1f, -100.0f, 0.0f);
            ImGui::DragFloat("最大落下速度", &params_.maxFallSpeed_, 0.1f, -100.0f, 0.0f);
            ImGui::TreePop();
        }
        
        if (ImGui::TreeNode("ダッシュ")) {
            ImGui::DragFloat("ダッシュ継続時間", &params_.dashDuration_, 0.01f, 0.0f, 2.0f);
            ImGui::DragFloat("ダッシュ速度", &params_.dashSpeed_, 0.1f, 0.0f, 50.0f);
            ImGui::DragFloat("ダッシュ終了時の上向き速度", &params_.dashEndUpwardVelocity_, 0.1f, 0.0f, 30.0f);
            ImGui::DragFloat("ダッシュ慣性保持率", &params_.dashEndInertiaRatio_, 0.05f, 0.0f, 2.0f);
            ImGui::DragFloat("ダッシュ慣性減速率(地上)", &params_.dashInertiaDecayGround_, 0.5f, 0.0f, 100.0f);
            ImGui::DragFloat("ダッシュ慣性減速率(空中)", &params_.dashInertiaDecayAir_, 0.5f, 0.0f, 100.0f);
            ImGui::Separator();
            ImGui::Text("ダッシュジャンプ (スーパージャンプ)");
            ImGui::DragFloat("ダッシュジャンプ力倍率", &params_.dashJumpPowerMult_, 0.05f, 0.1f, 3.0f);
            ImGui::DragFloat("ダッシュジャンプ追加速度", &params_.dashJumpBonusSpeed_, 0.1f, 0.0f, 30.0f);
            ImGui::DragFloat("ダッシュジャンプ速度倍率", &params_.dashJumpSpeedMult_, 0.05f, 0.5f, 3.0f);
            ImGui::DragFloat("ダッシュジャンプ受付猶予時間", &params_.dashJumpWindow_, 0.01f, 0.0f, 1.0f);
            ImGui::Checkbox("ダッシュジャンプ時ダッシュ回復", &params_.dashJumpRefreshDash_);
            ImGui::Separator();
            ImGui::Text("ダッシュ歪みシェーダー (Dash Distortion)");
            DisplayDashDistortionImGui();
            ImGui::TreePop();
        }

        if (ImGui::TreeNode("壁アクション")) {
            ImGui::DragFloat("壁ジャンプ後の速度補間時間", &params_.wallJumpDuration_, 0.01f, 0.0f, 2.0f);
            ImGui::DragFloat2("壁ジャンプの力 (X,Y)", &params_.wallJumpPower_.x, 0.1f, 0.0f, 50.0f);
            ImGui::DragFloat("壁ジャンプ後の壁方向入力制限時間", &params_.wallJumpDirLockDuration_, 0.01f, 0.0f, 2.0f);
            ImGui::DragFloat("壁ずり落ち時の落下速度", &params_.wallSlideSpeed_, 0.1f, -50.0f, 0.0f);
            ImGui::DragFloat("崖登り着地停止時間", &params_.climbLandingDuration_, 0.01f, 0.0f, 1.0f);
            ImGui::TreePop();
        }

        if (ImGui::TreeNode("スタミナ (Stamina)")) {
            ImGui::DragFloat("最大スタミナ", &params_.maxStamina_, 1.0f, 0.0f, 500.0f);
            ImGui::DragFloat("壁張り付き時消費量/秒", &params_.staminaConsumeCling_, 0.5f, 0.0f, 100.0f);
            ImGui::DragFloat("壁登り時消費量/秒", &params_.staminaConsumeClimb_, 0.5f, 0.0f, 100.0f);
            ImGui::DragFloat("壁ジャンプ時消費量", &params_.staminaConsumeJump_, 0.5f, 0.0f, 100.0f);
            ImGui::TreePop();
        }

        if (ImGui::TreeNode("演出・ゲームルール")) {
            ImGui::DragFloat("死亡演出時間", &params_.deathDuration_, 0.01f, 0.0f, 5.0f);
            ImGui::DragFloat("リスポーン時間", &params_.respawnDuration_, 0.01f, 0.0f, 5.0f);
            ImGui::DragFloat("ゴール待機時間", &params_.goalWaitTime_, 0.01f, 0.0f, 10.0f);
            ImGui::DragFloat3("ツタ掴まりオフセット (前後/上下/奥行)", &params_.vineHoldOffset_.x, 0.01f, -3.0f, 3.0f);
            ImGui::Separator();
            DisplayDeathParticleImGui();
            ImGui::TreePop();
        }

        if (ImGui::TreeNode("色")) {
            ImGui::ColorEdit4("通常カラー", &params_.colorNormal_.x);
            ImGui::ColorEdit4("ダッシュカラー", &params_.colorDashed_.x);
            ImGui::ColorEdit4("疲労カラー", &params_.colorTired_.x);
            ImGui::TreePop();
        }

        if (ImGui::TreeNode("サイズ")) {
            bool sizeChanged = false;
            if (ImGui::DragFloat("基準の半幅 (見た目用)", &params_.halfWidth_, 0.01f, 0.05f, 5.0f)) {
                sizeChanged = true;
            }
            if (ImGui::DragFloat("基準の半高 (足元位置)", &params_.halfHeight_, 0.01f, 0.05f, 5.0f)) {
                sizeChanged = true;
            }
            if (sizeChanged) {
                visuals_.SyncSize(params_);
            }

            ImGui::Separator();
            ImGui::Text("胴体コライダー (Body / 黄枠)");
            bool partChanged = false;
            if (ImGui::DragFloat("胴体 半幅", &params_.bodyHalfWidth_, 0.01f, 0.05f, 5.0f)) partChanged = true;
            if (ImGui::DragFloat("胴体 半高", &params_.bodyHalfHeight_, 0.01f, 0.05f, 5.0f)) partChanged = true;
            if (ImGui::DragFloat("胴体 Yオフセット", &params_.bodyOffsetY_, 0.01f, -3.0f, 3.0f)) partChanged = true;
            if (ImGui::DragFloat("胴体 壁掴み時足縮み", &params_.bodyWallBottomShrink_, 0.01f, 0.0f, 0.5f)) partChanged = true;

            ImGui::Separator();
            ImGui::Text("頭コライダー (Head / ピンク枠)");
            if (ImGui::DragFloat("頭 半幅", &params_.headHalfWidth_, 0.01f, 0.05f, 5.0f)) partChanged = true;
            if (ImGui::DragFloat("頭 半高", &params_.headHalfHeight_, 0.01f, 0.05f, 5.0f)) partChanged = true;
            if (ImGui::DragFloat("頭 Xオフセット (向き連動)", &params_.headOffsetX_, 0.01f, -2.0f, 2.0f)) partChanged = true;
            if (ImGui::DragFloat("頭 Yオフセット", &params_.headOffsetY_, 0.01f, -3.0f, 3.0f)) partChanged = true;
            if (ImGui::DragFloat("頭 壁掴み時X逃がし", &params_.headWallOffsetX_, 0.01f, 0.0f, 1.0f)) partChanged = true;

            if (sizeChanged || partChanged) {
                SyncCollider();
            }
            ImGui::TreePop();
        }

        if (ImGui::TreeNode("モデルしがみつきポーズ調整 (Cling Debug)")) {
            visuals_.DisplayImGui();
            ImGui::TreePop();
        }

        autoPlayBridge_.DisplayImGui();

        ImGui::TreePop();
    }
#endif
}

#ifdef USE_IMGUI
void Player2D::DisplayDashDistortionImGui() {
    ImGui::PushID("DashDistortion");
    ImGui::Checkbox("歪みエフェクト有効", &params_.dashDistortion_.enabled);
    ImGui::SliderFloat("歪み強度 (Strength)", &params_.dashDistortion_.strength, -0.20f, 0.20f, "%.3f");
    ImGui::Checkbox("プレイヤーに追従", &params_.dashDistortion_.followPlayer);
    ImGui::SliderFloat("歪み継続時間 (秒)", &params_.dashDistortion_.duration, 0.05f, 1.50f, "%.2f");
    ImGui::SliderFloat("開始半径", &params_.dashDistortion_.startRadius, 0.0f, 0.30f, "%.3f");
    ImGui::SliderFloat("終了半径", &params_.dashDistortion_.endRadius, 0.05f, 0.80f, "%.3f");
    ImGui::SliderFloat("リング幅", &params_.dashDistortion_.thickness, 0.01f, 0.30f, "%.3f");
    if (ImGui::Button("歪み設定を保存 (Save)")) {
        std::filesystem::create_directories("resources/json/shared/Player");
        PlayerConfig::Save(params_, "resources/json/shared/Player/player_parameters.json");
    }
    ImGui::PopID();
}

void Player2D::DisplayDeathParticleImGui() {
    ImGui::PushID("DeathParticle");

    static std::vector<std::string> sParticleFiles;
    static bool sScannedOnce = false;
    auto scanFiles = [&]() {
        sParticleFiles.clear();
        namespace fs = std::filesystem;
        try {
            const std::string particleDir = "resources/json/shared/Particle";
            if (fs::exists(particleDir)) {
                for (const auto& entry : fs::directory_iterator(particleDir)) {
                    if (entry.is_regular_file() && entry.path().extension() == ".json") {
                        sParticleFiles.push_back(entry.path().generic_string());
                    }
                }
            }
            if (fs::exists("resources")) {
                for (const auto& entry : fs::recursive_directory_iterator("resources")) {
                    if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
                    std::string pathStr = entry.path().generic_string();
                    if (pathStr.find("Particle") != std::string::npos || pathStr.find("particle") != std::string::npos) {
                        if (std::find(sParticleFiles.begin(), sParticleFiles.end(), pathStr) == sParticleFiles.end()) {
                            sParticleFiles.push_back(pathStr);
                        }
                    }
                }
            }
        } catch (...) {}
        std::sort(sParticleFiles.begin(), sParticleFiles.end());
        sScannedOnce = true;
    };

    if (!sScannedOnce) {
        scanFiles();
    }

    std::string previewName = std::filesystem::path(params_.deathParticlePath_).stem().string();
    if (previewName.empty()) previewName = params_.deathParticlePath_;

    if (ImGui::BeginCombo("死亡時パーティクル", previewName.c_str())) {
        if (ImGui::IsWindowAppearing()) {
            scanFiles();
        }
        for (const auto& filePath : sParticleFiles) {
            std::string stem = std::filesystem::path(filePath).stem().string();
            bool isSelected = (params_.deathParticlePath_ == filePath);
            if (ImGui::Selectable(stem.c_str(), isSelected)) {
                params_.deathParticlePath_ = filePath;
                visuals_.LoadDeathParticle(params_.deathParticlePath_);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", filePath.c_str());
            }
            if (isSelected) ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }

    char pathBuf[256];
    strncpy_s(pathBuf, params_.deathParticlePath_.c_str(), sizeof(pathBuf) - 1);
    if (ImGui::InputText("パーティクルJSONパス", pathBuf, sizeof(pathBuf))) {
        params_.deathParticlePath_ = pathBuf;
    }

    if (ImGui::Button("一覧更新##DeathParticle")) {
        scanFiles();
    }
    ImGui::SameLine();
    if (ImGui::Button("テスト再生##DeathParticle")) {
        visuals_.LoadDeathParticle(params_.deathParticlePath_);
        visuals_.SpawnDeathParticle(state_.position_);
    }
    ImGui::SameLine();
    if (ImGui::Button("死亡設定を保存 (Save)##DeathParticle")) {
        std::filesystem::create_directories("resources/json/shared/Player");
        PlayerConfig::Save(params_, "resources/json/shared/Player/player_parameters.json");
    }

    ImGui::PopID();
}
#endif

void Player2D::ResetState(const Vector3& initPos) {
    state_.position_ = initPos;
    state_.startPosition_ = initPos;
    state_.lastCheckpointPosition_ = initPos;
    state_.checkpointScore_ = 0;
    state_.currentRoomIndex_ = -1;
    state_.velocity_ = { 0.0f, 0.0f, 0.0f };
    state_.isOnGround_ = false;
    state_.isJumping_ = false;
    state_.minJumpTimer_ = 0.0f;
    state_.jumpBufferTimer_ = 0.0f;
    state_.coyoteTimer_ = 0.0f;
    state_.canDash_ = true;
    state_.facingDirectionX_ = 1.0f;
    state_.isDashing_ = false;
    state_.dashTimer_ = 0.0f;
    state_.dashVelocity_ = { 0.0f, 0.0f, 0.0f };
    state_.hasDashInertia_ = false;
    state_.dashJumpWindowTimer_ = 0.0f;
    state_.lastDashDirX_ = 0.0f;
    state_.isTouchingWallRight_ = false;
    state_.isTouchingWallLeft_ = false;
    state_.wasTouchingWallRight_ = false;
    state_.wasTouchingWallLeft_ = false;
    state_.wallJumpDirLockTimer_ = 0.0f;
    state_.lockedDirectionX_ = 0.0f;
    state_.wallJumpTimer_ = 0.0f;
    state_.isWallSliding_ = false;
    state_.isWallClinging_ = false;
    state_.wasWallPose_ = false;
    state_.wallClingReleaseTimer_ = 0.0f;
    state_.isOnMovingPlatform_ = false;
    state_.standingPlatformCollider_ = nullptr;
    state_.wallPlatformCollider_ = nullptr;
    state_.platformVelocity_ = { 0.0f, 0.0f, 0.0f };
    state_.recentPlatformVelocity_ = { 0.0f, 0.0f, 0.0f };
    state_.wallPlatformVelocity_ = { 0.0f, 0.0f, 0.0f };
    state_.platformInertiaTimer_ = 0.0f;
    state_.externalVelocityX_ = 0.0f;
    state_.externalVelocityTimer_ = 0.0f;
    state_.initialExternalVelocityX_ = 0.0f;
    RefillStamina();
    state_.isDead_ = false;
    state_.deathTimer_ = 0.0f;
    state_.isRespawning_ = false;
    state_.respawnTimer_ = 0.0f;
    state_.isGoal_ = false;
    state_.goalTimer_ = 0.0f;
    state_.score_ = 0;
    state_.runDustTimer_ = 0.0f;
    state_.stuckTimer_ = 0.0f;
    state_.inWallTimer_ = 0.0f;
    state_.springControlDisableTimer_ = 0.0f;
    state_.hitstopTimer_ = 0.0f;
    state_.climbingUpTimer_ = 0.0f;
    state_.climbLandingTimer_ = 0.0f;
    if (camera_) {
        camera_->SetFollowTarget(&state_.position_);
        camera_->SnapToTarget();
    }
    state_.isGrabbingVine_ = false;
    state_.vineAngle_ = 0.0f;
    
    visuals_.ResetVisuals(state_.position_, params_);
    visuals_.ClearEffects();

    // 状態を通常ステートへリセット（ポリモーフィズム）
    ChangeState(std::make_unique<PlayerNormalState>());
}

void Player2D::Kill(bool isFallDeath) {
    if (!state_.isDead_) {
        ChangeState(std::make_unique<PlayerDeadState>(isFallDeath));
    }
}

void Player2D::ReachGoal() {
    if (!state_.isGoal_) {
        ChangeState(std::make_unique<PlayerGoalState>());
    }
}

void Player2D::ChangeState(std::unique_ptr<IPlayerState> nextState) {
    if (currentState_) {
        currentState_->Exit(this);
    }
    currentState_ = std::move(nextState);
    if (currentState_) {
        currentState_->Enter(this);
    }
}

AABB2D Player2D::GetAABB() const {
    return physics_.GetAABB(state_, params_);
}

AABB2D Player2D::GetBodyAABB() const {
    return physics_.GetBodyAABB(state_, params_);
}

AABB2D Player2D::GetHeadAABB() const {
    return physics_.GetHeadAABB(state_, params_);
}

void Player2D::SyncCollider() {
    if (!GetGameObject()) return;
    if (bodyCollider_) {
        bodyCollider_->SetCustomAABB(GetBodyAABB());
    } else if (auto* cc = GetGameObject()->GetComponent<ColliderComponent>()) {
        cc->SetCustomAABB(GetBodyAABB());
    }
    if (headCollider_) {
        headCollider_->SetCustomAABB(GetHeadAABB());
    }
}

void Player2D::Update() {
    // IComponentとしてのUpdateは現在使用せず、UpdateWithMapを使用する
}

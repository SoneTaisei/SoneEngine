#pragma once
#include "BaseMovingBlock.h"
#include "Core/TimeManager.h"
#include "State/StateMachine.h"
#include "LiftBlockStates.h"
#include <memory>

class LiftBlock : public BaseMovingBlock {
public:
    LiftBlock(MapChip2D* map, int chipX, int chipY) : BaseMovingBlock(map, chipX, chipY) {}

    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;
    void Update() override;

    bool IsSolid() const override { return true; }
    void OnPlayerStand() override { isPlayerStandingThisFrame_ = true; }
    void OnPlayerTouch() override { isPlayerStandingThisFrame_ = true; }

    void SetProperties(const nlohmann::json& properties) override;
    void Reset() override;

    Vector3 GetVelocity() const override { return velocity_; }
    float GetInertiaTime() const override { return inertiaTime_; }

    // ステートマシン管理
    void ChangeState(std::unique_ptr<ILiftBlockState> nextState) {
        stateMachine_.ChangeState(std::move(nextState), this);
    }
    bool IsPlayerStandingThisFrame() const { return isPlayerStandingThisFrame_; }

    // --- 各ステートから呼び出される状態処理ヘルパー ---
    void EnterIdleAtStartState();
    void UpdateMovingForwardState(float dt);
    void EnterWaitingAtEndState();
    void UpdateWaitingAtEndState(float dt);
    void UpdateMovingBackwardState(float dt);

private:
    float GetMoveDistance() const;
    Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
    Vector3 direction_ = { 0.0f, 0.0f, 0.0f };
    float speedForward_ = 6.0f;
    float speedBackward_ = 3.0f;

    float waitTime_ = 1.0f;
    float acceleration_ = 2.0f;
    float maxSpeedForward_ = 10.0f;
    float maxSpeedBackward_ = 5.0f;
    float inertiaTime_ = 0.5f;
    
    float currentSpeed_ = 0.0f;
    float shakeTimer_ = 0.0f;
    
    float minRailWorldX_ = 0.0f;
    float maxRailWorldX_ = 0.0f;
    float minRailWorldY_ = 0.0f;
    float maxRailWorldY_ = 0.0f;

    Vector3 startPos_;
    Vector3 endPos_;

    bool isPlayerStandingThisFrame_ = false;
    float currentT_ = 0.0f; // 端から端までの進行度 (0.0=初期位置, 1.0=終点)

    StateMachine<LiftBlock> stateMachine_;
    float waitTimer_ = 0.0f;
};

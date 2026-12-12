#include "FallBlockStates.h"
#include "FallBlock.h"
#include <memory>

// ===================================================================
// FallBlockIdleState (待機状態)
// ===================================================================
void FallBlockIdleState::Enter(FallBlock* owner) {
    owner->EnterIdleState();
}

void FallBlockIdleState::Update(FallBlock* owner, float deltaTime) {
    (void)deltaTime;
    owner->UpdateIdleState();
}

// ===================================================================
// FallBlockShakingState (予兆揺れ状態)
// ===================================================================
void FallBlockShakingState::Enter(FallBlock* owner) {
    owner->EnterShakingState();
}

void FallBlockShakingState::Update(FallBlock* owner, float deltaTime) {
    owner->UpdateShakingState(deltaTime);
    if (owner->IsShakeFinished()) {
        owner->ChangeState(std::make_unique<FallBlockFallingState>());
    }
}

void FallBlockShakingState::Exit(FallBlock* owner) {
    owner->ExitShakingState();
}

// ===================================================================
// FallBlockFallingState (自由落下状態)
// ===================================================================
void FallBlockFallingState::Enter(FallBlock* owner) {
    owner->EnterFallingState();
}

void FallBlockFallingState::Update(FallBlock* owner, float deltaTime) {
    owner->UpdateFallingState(deltaTime);
}

// ===================================================================
// FallBlockLandedState (着地停止状態)
// ===================================================================
void FallBlockLandedState::Enter(FallBlock* owner) {
    owner->EnterLandedState();
}

void FallBlockLandedState::Update(FallBlock* owner, float deltaTime) {
    owner->UpdateLandedState(deltaTime);
}

// ===================================================================
// FallBlockRespawningState (リスポーン待機状態)
// ===================================================================
void FallBlockRespawningState::Enter(FallBlock* owner) {
    owner->EnterRespawningState();
}

void FallBlockRespawningState::Update(FallBlock* owner, float deltaTime) {
    owner->UpdateRespawningState(deltaTime);
}

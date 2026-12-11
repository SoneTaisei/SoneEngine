#include "LiftBlockStates.h"
#include "LiftBlock.h"
#include <memory>

// ===================================================================
// LiftIdleAtStartState (始点待機状態)
// ===================================================================
void LiftIdleAtStartState::Enter(LiftBlock* owner) {
    owner->EnterIdleAtStartState();
}

void LiftIdleAtStartState::Update(LiftBlock* owner, float deltaTime) {
    (void)deltaTime;
    if (owner->IsPlayerStandingThisFrame()) {
        owner->ChangeState(std::make_unique<LiftMovingForwardState>());
    }
}

// ===================================================================
// LiftMovingForwardState (往路移動状態)
// ===================================================================
void LiftMovingForwardState::Update(LiftBlock* owner, float deltaTime) {
    owner->UpdateMovingForwardState(deltaTime);
}

// ===================================================================
// LiftWaitingAtEndState (終点待機状態)
// ===================================================================
void LiftWaitingAtEndState::Enter(LiftBlock* owner) {
    owner->EnterWaitingAtEndState();
}

void LiftWaitingAtEndState::Update(LiftBlock* owner, float deltaTime) {
    owner->UpdateWaitingAtEndState(deltaTime);
}

// ===================================================================
// LiftMovingBackwardState (復路移動状態)
// ===================================================================
void LiftMovingBackwardState::Update(LiftBlock* owner, float deltaTime) {
    owner->UpdateMovingBackwardState(deltaTime);
}

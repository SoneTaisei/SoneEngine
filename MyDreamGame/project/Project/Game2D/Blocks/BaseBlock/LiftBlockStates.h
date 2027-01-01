#pragma once
#include "State/IState.h"

class LiftBlock;

/// <summary>
/// LiftBlock用ステートの共通基底クラス
/// </summary>
class ILiftBlockState : public IState<LiftBlock> {
public:
    virtual ~ILiftBlockState() = default;

    /// <summary>
    /// デバッグ表示用のステート名を取得する
    /// </summary>
    virtual const char* GetStateName() const = 0;
};

/// <summary>
/// 始点待機状態
/// </summary>
class LiftIdleAtStartState : public ILiftBlockState {
public:
    void Enter(LiftBlock* owner) override;
    void Update(LiftBlock* owner, float deltaTime) override;
    const char* GetStateName() const override { return "IdleAtStart"; }
};

/// <summary>
/// 往路移動状態
/// </summary>
class LiftMovingForwardState : public ILiftBlockState {
public:
    void Update(LiftBlock* owner, float deltaTime) override;
    const char* GetStateName() const override { return "MovingForward"; }
};

/// <summary>
/// 終点待機状態
/// </summary>
class LiftWaitingAtEndState : public ILiftBlockState {
public:
    void Enter(LiftBlock* owner) override;
    void Update(LiftBlock* owner, float deltaTime) override;
    const char* GetStateName() const override { return "WaitingAtEnd"; }
};

/// <summary>
/// 復路移動状態
/// </summary>
class LiftMovingBackwardState : public ILiftBlockState {
public:
    void Update(LiftBlock* owner, float deltaTime) override;
    const char* GetStateName() const override { return "MovingBackward"; }
};

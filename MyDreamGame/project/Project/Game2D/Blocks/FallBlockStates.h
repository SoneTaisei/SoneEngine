#pragma once
#include "State/IState.h"

class FallBlock;

/// <summary>
/// FallBlock用ステートの共通基底クラス
/// </summary>
class IFallBlockState : public IState<FallBlock> {
public:
    virtual ~IFallBlockState() = default;

    /// <summary>
    /// このステートでブロックのソリッド当たり判定を有効にするか
    /// </summary>
    virtual bool IsSolid() const { return true; }

    /// <summary>
    /// プレイヤー接触によって落下をトリガーできるステートか
    /// </summary>
    virtual bool CanTriggerFall() const { return false; }

    /// <summary>
    /// 待機状態かどうか
    /// </summary>
    virtual bool IsIdle() const { return false; }

    /// <summary>
    /// 予兆揺れ状態かどうか
    /// </summary>
    virtual bool IsShaking() const { return false; }

    /// <summary>
    /// 着地停止状態かどうか
    /// </summary>
    virtual bool IsLanded() const { return false; }

    /// <summary>
    /// デバッグ表示用のステート名を取得する
    /// </summary>
    virtual const char* GetStateName() const = 0;
};

/// <summary>
/// 待機状態
/// </summary>
class FallBlockIdleState : public IFallBlockState {
public:
    void Enter(FallBlock* owner) override;
    void Update(FallBlock* owner, float deltaTime) override;
    bool CanTriggerFall() const override { return true; }
    bool IsIdle() const override { return true; }
    const char* GetStateName() const override { return "Idle (待機)"; }
};

/// <summary>
/// 落下前の予兆揺れ状態
/// </summary>
class FallBlockShakingState : public IFallBlockState {
public:
    void Enter(FallBlock* owner) override;
    void Update(FallBlock* owner, float deltaTime) override;
    void Exit(FallBlock* owner) override;
    bool IsShaking() const override { return true; }
    const char* GetStateName() const override { return "Shaking (予兆揺れ)"; }
};

/// <summary>
/// 自由落下状態
/// </summary>
class FallBlockFallingState : public IFallBlockState {
public:
    void Enter(FallBlock* owner) override;
    void Update(FallBlock* owner, float deltaTime) override;
    const char* GetStateName() const override { return "Falling (自由落下中)"; }
};

/// <summary>
/// 着地停止状態
/// </summary>
class FallBlockLandedState : public IFallBlockState {
public:
    void Enter(FallBlock* owner) override;
    void Update(FallBlock* owner, float deltaTime) override;
    bool IsLanded() const override { return true; }
    const char* GetStateName() const override { return "Landed (着地)"; }
};

/// <summary>
/// リスポーン待機状態
/// </summary>
class FallBlockRespawningState : public IFallBlockState {
public:
    void Enter(FallBlock* owner) override;
    void Update(FallBlock* owner, float deltaTime) override;
    bool IsSolid() const override { return false; }
    const char* GetStateName() const override { return "Respawning (リスポーン中)"; }
};

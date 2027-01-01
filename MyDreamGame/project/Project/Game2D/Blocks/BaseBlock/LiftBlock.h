#pragma once
#include "BaseMovingBlock.h"
#include "Core/TimeManager.h"
#include "State/StateMachine.h"
#include "LiftBlockStates.h"
#include <memory>

/// <summary>
/// 隣接するレールに沿って始点と終点の間を往復する移動リフトブロック
/// </summary>
class LiftBlock : public BaseMovingBlock {
public:
    LiftBlock(MapChip2D* map, int chipX, int chipY) : BaseMovingBlock(map, chipX, chipY) {}

    /// <summary>
    /// 見た目・レール範囲探索・移動コライダー・初期ステートを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    /// <summary>
    /// ステートマシン更新・位置補間・シェイク演出・速度更新を行う
    /// </summary>
    void Update() override;

    bool IsSolid() const override { return true; }
    void OnPlayerStand() override { isPlayerStandingThisFrame_ = true; }
    void OnPlayerTouch() override { isPlayerStandingThisFrame_ = true; }

    /// <summary>
    /// JSONプロパティから移動速度・待機時間・慣性時間などを読み込む
    /// </summary>
    void SetProperties(const nlohmann::json& properties) override;

    /// <summary>
    /// 位置・速度・ステートを始点待機状態へリセットする
    /// </summary>
    void Reset() override;

    Vector3 GetVelocity() const override { return velocity_; }
    float GetInertiaTime() const override { return inertiaTime_; }

    // --- ステートマシン管理 ---
    /// <summary>
    /// 現在のステートを指定したステートへ切り替える
    /// </summary>
    void ChangeState(std::unique_ptr<ILiftBlockState> nextState) {
        stateMachine_.ChangeState(std::move(nextState), this);
    }
    bool IsPlayerStandingThisFrame() const { return isPlayerStandingThisFrame_; }

    // --- 各ステートから呼び出される状態処理ヘルパー ---
    /// <summary>
    /// 始点待機状態への入場時リセットを行う
    /// </summary>
    void EnterIdleAtStartState();

    /// <summary>
    /// 往路移動中の加速・進行度更新を行う
    /// </summary>
    /// <param name="dt">経過時間（秒）</param>
    void UpdateMovingForwardState(float dt);

    /// <summary>
    /// 終点待機状態への入場処理（到達シェイク開始など）を行う
    /// </summary>
    void EnterWaitingAtEndState();

    /// <summary>
    /// 終点での折り返し待機タイマーを更新する
    /// </summary>
    /// <param name="dt">経過時間（秒）</param>
    void UpdateWaitingAtEndState(float dt);

    /// <summary>
    /// 復路移動中の加速・進行度更新を行う
    /// </summary>
    /// <param name="dt">経過時間（秒）</param>
    void UpdateMovingBackwardState(float dt);

private:
    float GetMoveDistance() const;

    // 現在のワールド移動速度（ワールド単位/秒）
    Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
    // 移動軸方向ベクトル（水平時は(1,0,0)、垂直時は(0,1,0)、レール無しは(0,0,0)）
    Vector3 direction_ = { 0.0f, 0.0f, 0.0f };
    // 往路の基本移動速度（ワールド単位/秒）
    float speedForward_ = 6.0f;
    // 復路の基本移動速度（ワールド単位/秒）
    float speedBackward_ = 3.0f;

    // 終点到達後の待機時間（秒）
    float waitTime_ = 1.0f;
    // 加速時の加速度（ワールド単位/秒^2）
    float acceleration_ = 2.0f;
    // 往路の最大移動速度（ワールド単位/秒）
    float maxSpeedForward_ = 10.0f;
    // 復路の最大移動速度（ワールド単位/秒）
    float maxSpeedBackward_ = 5.0f;
    // 離脱時にプレイヤーへ付与する慣性時間（秒）
    float inertiaTime_ = 0.5f;
    
    // 現在の移動スカラー速度（ワールド単位/秒）
    float currentSpeed_ = 0.0f;
    // 到達時の振動演出残り時間（秒）
    float shakeTimer_ = 0.0f;
    
    // レール左端のワールドX座標
    float minRailWorldX_ = 0.0f;
    // レール右端のワールドX座標
    float maxRailWorldX_ = 0.0f;
    // レール下端のワールドY座標
    float minRailWorldY_ = 0.0f;
    // レール上端のワールドY座標
    float maxRailWorldY_ = 0.0f;

    // 往復移動の始点ワールド座標
    Vector3 startPos_;
    // 往復移動の終点ワールド座標
    Vector3 endPos_;

    // このフレームでプレイヤーがリフトに接触・搭乗しているか
    bool isPlayerStandingThisFrame_ = false;
    // 始点から終点までの正規化進行度（0.0: 始点, 1.0: 終点）
    float currentT_ = 0.0f;

    // 移動状態を管理するステートマシン
    StateMachine<LiftBlock> stateMachine_;
    // 終点での待機経過タイマー（秒）
    float waitTimer_ = 0.0f;
};

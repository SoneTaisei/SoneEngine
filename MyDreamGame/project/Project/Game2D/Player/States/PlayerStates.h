#pragma once
#include "IPlayerState.h"

/// <summary>
/// プレイヤー通常状態（移動・ジャンプ・ダッシュ・壁登り等の操作可能）
/// </summary>
class PlayerNormalState : public IPlayerState {
public:
    PlayerNormalState() = default;
    ~PlayerNormalState() override = default;

    /// <summary>
    /// アクション状態フラグを初期化して通常状態を開始する
    /// </summary>
    void Enter(Player2D* player) override;

    /// <summary>
    /// 物理演算・ルーム判定・落下死判定・見た目更新を行う
    /// </summary>
    void Update(Player2D* player, MapChip2D& map, float deltaTime) override;

    /// <summary>
    /// 通常状態終了時の後処理を行う
    /// </summary>
    void Exit(Player2D* player) override;
    const char* GetStateName() const override { return "通常 (PlayerNormalState)"; }
    Vector4 GetDebugColor() const override { return { 0.2f, 1.0f, 0.2f, 1.0f }; }
};

/// <summary>
/// プレイヤー死亡演出状態（スローモーション・ノックバック・ディゾルブ演出）
/// </summary>
class PlayerDeadState : public IPlayerState {
public:
    explicit PlayerDeadState(bool isFallDeath = false) : isFallDeath_(isFallDeath) {}
    ~PlayerDeadState() override = default;

    /// <summary>
    /// 死亡演出およびノックバックを開始する
    /// </summary>
    void Enter(Player2D* player) override;

    /// <summary>
    /// ノックバック・フェード制御・チェックポイントへのリスポーン移行を行う
    /// </summary>
    void Update(Player2D* player, MapChip2D& map, float deltaTime) override;

    /// <summary>
    /// スローモーションのタイムスケールを元に戻して死亡状態を終了する
    /// </summary>
    void Exit(Player2D* player) override;
    const char* GetStateName() const override { return "死亡演出 (PlayerDeadState)"; }
    Vector4 GetDebugColor() const override { return { 1.0f, 0.2f, 0.2f, 1.0f }; }

private:
    // 落下死による死亡か（falseの場合はトゲ等の接触死）
    bool isFallDeath_ = false;
    // 死亡暗転フェードを既に再生開始したか
    bool fadeTriggered_ = false;
    // リスポーン処理への移行準備が完了したか
    bool respawnCompleted_ = false;
};

/// <summary>
/// プレイヤーリスポーン演出状態（ポップアップ拡大演出）
/// </summary>
class PlayerRespawnState : public IPlayerState {
public:
    PlayerRespawnState() = default;
    ~PlayerRespawnState() override = default;

    /// <summary>
    /// リスポーン演出を開始し、タイマーと見た目を初期化する
    /// </summary>
    void Enter(Player2D* player) override;

    /// <summary>
    /// ポップアップ拡大アニメーションを進め、完了後に通常状態へ戻す
    /// </summary>
    void Update(Player2D* player, MapChip2D& map, float deltaTime) override;

    /// <summary>
    /// リスポーン演出完了フラグを確定させる
    /// </summary>
    void Exit(Player2D* player) override;
    const char* GetStateName() const override { return "リスポーン演出 (PlayerRespawnState)"; }
    Vector4 GetDebugColor() const override { return { 0.4f, 0.8f, 1.0f, 1.0f }; }
};

/// <summary>
/// プレイヤーゴール演出状態（停止・紙吹雪演出）
/// </summary>
class PlayerGoalState : public IPlayerState {
public:
    PlayerGoalState() = default;
    ~PlayerGoalState() override = default;

    /// <summary>
    /// ゴール演出を開始し、紙吹雪を発生させる
    /// </summary>
    void Enter(Player2D* player) override;

    /// <summary>
    /// ゴール待機タイマーを進め、見た目と演出を更新する
    /// </summary>
    void Update(Player2D* player, MapChip2D& map, float deltaTime) override;

    /// <summary>
    /// ゴール演出状態終了時の後処理を行う
    /// </summary>
    void Exit(Player2D* player) override;
    const char* GetStateName() const override { return "ゴール演出 (PlayerGoalState)"; }
    Vector4 GetDebugColor() const override { return { 1.0f, 0.8f, 0.2f, 1.0f }; }
};

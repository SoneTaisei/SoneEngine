#pragma once
#include "State/IState.h"

class Boss;

/// <summary>
/// ボス用ステートの共通基底クラス
/// </summary>
class IBossState : public IState<Boss> {
public:
    virtual ~IBossState() = default;

    /// <summary>
    /// プレイヤーへの攻撃（接触死亡）判定が有効か
    /// </summary>
    virtual bool IsHazardActive() const { return false; }

    /// <summary>
    /// プレイヤーによる頭上踏みつけキャンセルが可能か
    /// </summary>
    virtual bool CanBeStomped(const Boss* owner) const {
        (void)owner;
        return false;
    }

    /// <summary>
    /// 描画対象として表示するか
    /// </summary>
    virtual bool IsVisible() const { return true; }

    /// <summary>
    /// 雷型の攻撃予告線を表示するか（攻撃開始0.5秒前から・攻撃中は非表示）
    /// </summary>
    virtual bool ShouldShowLightning(const Boss* owner) const {
        (void)owner;
        return false;
    }

    /// <summary>
    /// 雷予告線を描画するワールドY座標を取得する
    /// </summary>
    virtual float GetLightningTargetY(const Boss* owner) const;

    /// <summary>
    /// デバッグ表示用のステート名を取得する
    /// </summary>
    virtual const char* GetStateName() const = 0;

    /// <summary>
    /// 現在のステート経過タイマー（秒）を取得する（デバッグ表示用）
    /// </summary>
    virtual float GetTimer() const { return 0.0f; }
};

/// <summary>
/// 画面左端で待機しつつプレイヤーY座標に追従する状態
/// </summary>
class BossWaitTrackState : public IBossState {
public:
    void Enter(Boss* owner) override;
    void Update(Boss* owner, float deltaTime) override;
    bool IsHazardActive() const override { return false; }
    bool CanBeStomped(const Boss* owner) const override {
        (void)owner;
        return true;
    }
    bool ShouldShowLightning(const Boss* owner) const override;
    float GetLightningTargetY(const Boss* owner) const override;
    const char* GetStateName() const override { return "WaitTrack (画面左待機・追従)"; }
    float GetTimer() const override { return timer_; }

private:
    // 待機ステート経過タイマー（秒）
    float timer_ = 0.0f;
};

/// <summary>
/// 突進前のY座標ロック・左引き予兆・警告状態
/// </summary>
class BossTelegraphState : public IBossState {
public:
    void Enter(Boss* owner) override;
    void Update(Boss* owner, float deltaTime) override;
    bool IsHazardActive() const override { return false; }
    bool CanBeStomped(const Boss* owner) const override {
        (void)owner;
        return true;
    }
    bool ShouldShowLightning(const Boss* owner) const override;
    float GetLightningTargetY(const Boss* owner) const override { return lockedY_; }
    const char* GetStateName() const override { return "Telegraph (予兆・溜め)"; }
    float GetTimer() const override { return timer_; }

private:
    // 予兆ステート経過タイマー（秒）
    float timer_ = 0.0f;
    // 突進時に固定されるワールドY座標
    float lockedY_ = 0.0f;
};

/// <summary>
/// 左から右の画面外まで高速突進する状態
/// </summary>
class BossDashState : public IBossState {
public:
    void Enter(Boss* owner) override;
    void Update(Boss* owner, float deltaTime) override;
    void Exit(Boss* owner) override;
    bool IsHazardActive() const override { return true; }
    bool CanBeStomped(const Boss* owner) const override;
    const char* GetStateName() const override { return "Dash (右へ高速突進)"; }
    float GetTimer() const override { return timer_; }

private:
    // 突進ステート経過タイマー（秒）
    float timer_ = 0.0f;
    // 残像生成の経過タイマー（秒）
    float trailTimer_ = 0.0f;
};

/// <summary>
/// 頭踏みつけで攻撃がキャンセルされた時の潰れ＆下方向落下状態
/// </summary>
class BossStunnedState : public IBossState {
public:
    void Enter(Boss* owner) override;
    void Update(Boss* owner, float deltaTime) override;
    void Exit(Boss* owner) override;
    bool IsHazardActive() const override { return false; }
    bool CanBeStomped(const Boss* owner) const override { return false; }
    const char* GetStateName() const override { return "Stunned (踏みつけ潰れ・落下)"; }
    float GetTimer() const override { return timer_; }

private:
    // 気絶ステート経過タイマー（秒）
    float timer_ = 0.0f;
    // 落下時のY軸速度（ワールド単位/秒）
    float fallVelocityY_ = 0.0f;
};

/// <summary>
/// 右画面外離脱後／退避後のインターバル待機状態
/// </summary>
class BossCooldownState : public IBossState {
public:
    void Enter(Boss* owner) override;
    void Update(Boss* owner, float deltaTime) override;
    bool IsHazardActive() const override { return false; }
    bool CanBeStomped(const Boss* owner) const override { return false; }
    bool IsVisible() const override { return false; }
    const char* GetStateName() const override { return "Cooldown (再出現待機)"; }
    float GetTimer() const override { return timer_; }

private:
    // クールダウンステート経過タイマー（秒）
    float timer_ = 0.0f;
};

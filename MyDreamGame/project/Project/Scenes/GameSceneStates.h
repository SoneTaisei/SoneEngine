#pragma once
#include "State/IState.h"

class GameScene;

/// <summary>
/// GameScene用ステートの共通基底クラス
/// </summary>
class IGameSceneState : public IState<GameScene> {
public:
    virtual ~IGameSceneState() = default;

    /// <summary>
    /// 状態ごとの2D UI描画（StartReady / Pause / Clear 等）を行う
    /// </summary>
    /// <param name="owner">親となるGameScene（非所有）</param>
    virtual void Draw2D(GameScene *owner) {}

    /// <summary>
    /// この状態中にゲーム本体の更新を一時停止するか判定する
    /// </summary>
    virtual bool IsPaused() const { return false; }

    /// <summary>
    /// この状態中にプレイヤーの操作入力を許可するか判定する
    /// </summary>
    /// <param name="owner">親となるGameScene（非所有）</param>
    virtual bool CanControl(GameScene *owner) const { return true; }

    /// <summary>
    /// ステージクリア状態か判定する（カメラ追従解除の判定用）
    /// </summary>
    virtual bool IsClear() const { return false; }
};

// --- 具体的なゲームシーンステート ---

/// <summary>
/// ステージ開始直後のReady/Goカウントダウン演出ステート
/// </summary>
class GameStartReadyState : public IGameSceneState {
public:
    /// <summary>
    /// ReadyGoUIの演出を開始する
    /// </summary>
    void Enter(GameScene *owner) override;

    /// <summary>
    /// ReadyGoUIを更新し、終了後（またはリプレイ再生時）にプレイ中ステートへ遷移する
    /// </summary>
    void Update(GameScene *owner, float deltaTime) override;

    /// <summary>
    /// ReadyGoUIの表示状態をリセットする
    /// </summary>
    void Exit(GameScene *owner) override;

    /// <summary>
    /// Ready/Goスプライトを描画する
    /// </summary>
    void Draw2D(GameScene *owner) override;

    /// <summary>
    /// Ready待機ディレイ経過後にプレイヤー操作を許可する
    /// </summary>
    bool CanControl(GameScene *owner) const override;
};

/// <summary>
/// 通常ゲームプレイ中のステート（ポーズ入力・クリア到達を監視）
/// </summary>
class GamePlayingState : public IGameSceneState {
public:
    /// <summary>
    /// ポーズボタン押下やゴール完了を監視し、対応するステートへ遷移する
    /// </summary>
    void Update(GameScene *owner, float deltaTime) override;
};

/// <summary>
/// ポーズメニュー表示・ゲーム進行停止ステート
/// </summary>
class GamePauseState : public IGameSceneState {
public:
    /// <summary>
    /// ポーズメニューの選択状態を初期化する
    /// </summary>
    void Enter(GameScene *owner) override;

    /// <summary>
    /// ポーズメニューを更新し、再開またはステージセレクトへの遷移を実行する
    /// </summary>
    void Update(GameScene *owner, float deltaTime) override;

    /// <summary>
    /// ポーズメニューのオーバーレイおよび選択肢を描画する
    /// </summary>
    void Draw2D(GameScene *owner) override;
    bool IsPaused() const override { return true; }
};

/// <summary>
/// ステージクリア演出およびステージセレクト遷移待ちステート
/// </summary>
class GameClearState : public IGameSceneState {
public:
    /// <summary>
    /// ClearUIへカメラを渡し、クリア演出を開始する
    /// </summary>
    void Enter(GameScene *owner) override;

    /// <summary>
    /// ClearUIを更新し、決定入力時にステージセレクトシーンへ遷移する
    /// </summary>
    void Update(GameScene *owner, float deltaTime) override;

    /// <summary>
    /// ClearUIおよび変更したカメラ設定をリセットする
    /// </summary>
    void Exit(GameScene *owner) override;

    /// <summary>
    /// クリアロゴを描画する
    /// </summary>
    void Draw2D(GameScene *owner) override;
    bool CanControl(GameScene *owner) const override { return false; }
    bool IsClear() const override { return true; }
};
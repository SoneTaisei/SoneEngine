#pragma once
#include "Renderer/DirectXCommon/DirectXCommon.h"
#include "Effect/ParticleCommon.h"  // これが必要
#include "Effect/ParticleManager.h" // これが必要
#include "Game2D/Effect/GameEffectManager.h"
#include "Scene/IScene.h"
#include "Core/Utility/TransformFunctions.h" // 行列計算用
#include <memory>
#include <vector>

// 2Dゲーム用クラス
#include "Game2D/Player/Player2D.h"
#include "Game2D/MapChip2D.h"
#include "Game2D/UI/CoinHUD.h"
#include "Game2D/UI/StaminaHUD.h"
#include "Game2D/UI/PauseMenu.h"
#include "Game2D/UI/ReadyGoUI.h"
#include "Game2D/UI/ClearUI.h"
#include "Game2D/Replay/GameReplayController.h"
#include "Game2D/Replay/ReplayGhostRenderer.h"
#include "Game2D/Camera/GameCameraController.h"
#include "Resource/Sprite/Sprite.h"
#include "GameObject/PrimitiveObject.h"
#include "Resource/Primitive/PrimitiveManager.h"
#include "State/StateMachine.h"
#include "Game2D/IGameUI.h"

class GameCamera;
class IGameSceneState;
class Skybox;
class Boss;


/// <summary>
/// 2Dスクロールアクションのインゲーム全体（マップ・プレイヤー・カメラ・ボス・UI・リプレイ）を統括するシーン
/// </summary>
class GameScene : public IScene {
public:
    GameScene();
    ~GameScene() override;

    static void SetTargetMapFilePath(const std::string &path) { s_TargetMapFilePath = path; }
    static const std::string &GetTargetMapFilePath() { return s_TargetMapFilePath; }

    /// <summary>
    /// Skybox・エフェクト・マップ・プレイヤー・カメラ・UI・ボス等を初期化する
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// シーン遷移時に選択ステージパスの受け取りとカメラ・プレイヤー初期配置を行う
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void OnEnter(SceneManager *sceneManager) override;

    /// <summary>
    /// シーン終了時に最終スコアの受け渡しと残留エフェクトのクリアを行う
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void OnExit(SceneManager *sceneManager) override;

    /// <summary>
    /// ゲームステート・マップ・プレイヤー・ボス・カメラ・UI・リプレイを毎フレーム更新する
    /// </summary>
    /// <param name="sceneManager">シーン遷移管理クラス（非所有）</param>
    void Update(SceneManager *sceneManager) override;

    /// <summary>
    /// Skybox・マップ・プレイヤー・ボス・エフェクト・3Dゴーストを描画する
    /// </summary>
    void Draw(const Matrix4x4 &viewProjectionMatrix) override;

    /// <summary>
    /// プレイ中HUDおよび現在ステート固有の2D UIを描画する
    /// </summary>
    void Draw2D() override;

    /// <summary>
    /// 選択オブジェクトに応じたデバッグ用ImGuiパネルを描画する
    /// </summary>
    /// <param name="selectedPrimitive">ヒエラルキーで選択中のプリミティブ（非所有、nullptr許容）</param>
    void DisplayImGui(PrimitiveObject* selectedPrimitive = nullptr) override;

    /// <summary>
    /// エディタビュー上にリプレイ軌跡やAI探索ルート等の2Dオーバーレイを描画する
    /// </summary>
    void DrawEditorOverlay(const Matrix4x4 &viewProjectionMatrix) override;

    /// <summary>
    /// エディタ停止中のマップ・プレイヤー・カメラ・エフェクト・ボスの同期更新を行う
    /// </summary>
    void UpdateEditor() override;

    // --- ヒエラルキー取得 ---
    std::vector<Object3D *> GetObjects() override;
    std::vector<ParticleManager *> GetParticles() override;
    std::vector<PrimitiveObject *> GetPrimitives() override;

    MapChip2D* GetMapChip() override { return map_.get(); }

    Player2D* GetPlayer() override { return player_; }

    /// <summary>
    /// 現在のターゲットマップに対応する3DレベルデータJSONパスを解決して返す
    /// </summary>
    std::string GetLevelDataJsonPath() const override;

    /// <summary>
    /// ゲームシーンの状態ステートを切り替える
    /// </summary>
    /// <param name="nextState">遷移先ステート（所有権を移譲）</param>
    void ChangeState(std::unique_ptr<IState<GameScene>> nextState);
    IGameSceneState *GetCurrentState() const;

    // --- ステート用ゲッター ---
    ReadyGoUI *GetReadyGoUI() const { return readyGoUI_.get(); }
    ClearUI *GetClearUI() const { return clearUI_.get(); }
    PauseMenu *GetPauseMenu() const { return pauseMenu_.get(); }
    GameCameraController *GetCameraController() const { return cameraController_.get(); }
    SceneManager *GetSceneManager() const { return activeSceneManager_; }

private:
    // --- ステート・シーン管理 ---
    // StartReady / Playing / Pause / Clear を管理するステートマシン
    StateMachine<GameScene> stateMachine_;
    // ステート遷移やシーン切替に利用する現在のシーンマネージャー（非所有、Update前はnullptr）
    SceneManager *activeSceneManager_ = nullptr;

    // --- 3D・エフェクト関連 ---
    // ステージの環境エフェクト・コイン取得エフェクト等の管理クラス
    std::unique_ptr<GameEffectManager> effectManager_;

    // 更新処理で参照するビュープロジェクション行列
    Matrix4x4 viewProjection_ = TransformFunctions::MakeIdentity4x4();
    // 更新処理で参照するカメラワールド行列
    Matrix4x4 cameraMatrix_ = TransformFunctions::MakeIdentity4x4();

    // --- 2Dゲーム用オブジェクト ---
    // プレイヤーコンポーネントを保持するルートゲームオブジェクト
    std::unique_ptr<GameObject> playerObj_;
    // playerObj_にアタッチされたプレイヤー本体コンポーネント（所有権はplayerObj_）
    Player2D* player_ = nullptr;
    // 2Dステージのマップチップおよびギミックブロック管理クラス
    std::unique_ptr<MapChip2D> map_;

    // コイン取得エフェクトの発生判定用に記憶する前フレームのスコア
    int previousScore_ = 0;

    // エディタ上のプレイ開始フレームを検知するための前フレーム再生状態フラグ
    bool wasCurrentlyPlaying_ = false;
    // リスポーン開始フレームを検知するための前フレームリスポーン状態フラグ
    bool wasRespawning_ = false;

    // 背景空描画用のSkyboxインスタンス
    std::unique_ptr<Skybox> skybox_;
    // Skyboxキューブマップのテクスチャハンドル
    uint32_t skyboxTextureHandle_ = 0;

    // --- UI・カメラ・ボス・リプレイ ---
    // 開始カウントダウンUI
    std::unique_ptr<ReadyGoUI> readyGoUI_;
    // クリア演出UI
    std::unique_ptr<ClearUI> clearUI_;
    // ポーズ画面メニューUI
    std::unique_ptr<PauseMenu> pauseMenu_;
    // コイン取得数表示HUD
    std::unique_ptr<CoinHUD> coinHUD_;
    // スタミナゲージ表示HUD
    std::unique_ptr<StaminaHUD> staminaHUD_;

    // プレイヤー追従・部屋遷移・見渡しを制御するカメラコントローラー
    std::unique_ptr<GameCameraController> cameraController_;

    // ステージ固有設定に応じて動作するボス本体
    std::unique_ptr<Boss> boss_;

    // リプレイ録画・再生同期コントローラー
    std::unique_ptr<GameReplayController> replayController_;
    // エディタ用リプレイ残像およびAIゴースト描画クラス
    std::unique_ptr<ReplayGhostRenderer> ghostRenderer_;

    // 次に読み込むステージマップファイルのパス
    static std::string s_TargetMapFilePath;

    // 一括初期化対象となる全UIの非所有ポインタ配列（所有権は各unique_ptr）
    std::vector<IGameUI *> allUIs_;
    // 通常プレイ中に常時更新・描画するHUDの非所有ポインタ配列（所有権は各unique_ptr）
    std::vector<IGameUI *> hudUIs_;
};
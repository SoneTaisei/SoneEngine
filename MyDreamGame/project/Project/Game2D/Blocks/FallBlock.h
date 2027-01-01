#pragma once
#include "BaseBlock/BaseMovingBlock.h"
#include "State/StateMachine.h"
#include "FallBlockStates.h"
#include <memory>
#include <vector>

/// <summary>
/// プレイヤーが上から乗った時、または側面につかまった時に予兆揺れの後で落下するブロック
/// </summary>
class FallBlock : public BaseMovingBlock {
public:
    using BaseMovingBlock::BaseMovingBlock;

    /// <summary>
    /// モデル・マテリアル・移動コライダー・初期ステートを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    /// <summary>
    /// 状態遷移・物理落下・揺れ演出を更新する
    /// </summary>
    void Update() override;

    /// <summary>
    /// 現在のステートに応じてソリッド判定が有効かどうかを返す
    /// </summary>
    bool IsSolid() const override {
        auto* s = GetCurrentState();
        return isSolid_ && (s ? s->IsSolid() : true);
    }
    bool IsOneWay() const override { return false; }

    Vector3 GetVelocity() const override { return velocity_; }

    /// <summary>
    /// プレイヤーが接触した瞬間の処理
    /// </summary>
    void OnCollision(Player2D* player) override;

    /// <summary>
    /// プレイヤーがブロックの上に乗っている時の毎フレーム処理
    /// </summary>
    void OnPlayerStand() override;

    /// <summary>
    /// プレイヤーが横や下から触れた時の処理
    /// </summary>
    void OnPlayerTouch() override;

    /// <summary>
    /// JSONプロパティからパラメータを読み込む
    /// </summary>
    void SetProperties(const nlohmann::json& properties) override;

    /// <summary>
    /// 現在のパラメータをJSONプロパティへ書き出す
    /// </summary>
    void GetProperties(nlohmann::json& properties) const override;

    /// <summary>
    /// ステージ再開時・リトライ時の状態リセット処理
    /// </summary>
    void Reset() override;

    /// <summary>
    /// 落下シーケンス（予兆揺れ状態）を開始する
    /// </summary>
    void TriggerFall();

    /// <summary>
    /// 連動して落下・着地する隣接ブロックを追加する
    /// </summary>
    /// <param name="block">連結対象の落下ブロック（非所有、nullptr・自身は無視）</param>
    void AddConnectedBlock(FallBlock* block);

    /// <summary>
    /// 連結ブロックの登録をクリアする
    /// </summary>
    void ClearConnectedBlocks();
    const std::vector<FallBlock*>& GetConnectedBlocks() const { return connectedFallBlocks_; }

    // --- ステートマシン管理 ---
    /// <summary>
    /// 現在のステートを指定したステートへ切り替える
    /// </summary>
    void ChangeState(std::unique_ptr<IFallBlockState> nextState) {
        stateMachine_.ChangeState(std::move(nextState), this);
    }
    IFallBlockState* GetCurrentState() const {
        return static_cast<IFallBlockState*>(stateMachine_.GetCurrentState());
    }
    bool IsLanded() const {
        auto* s = GetCurrentState();
        return s && s->IsLanded();
    }

    // --- 各ステートから呼び出される状態処理ヘルパー ---
    /// <summary>
    /// 待機状態への入場処理を行う
    /// </summary>
    void EnterIdleState();

    /// <summary>
    /// 待機状態の更新処理（プレイヤー接触時の落下開始判定など）を行う
    /// </summary>
    void UpdateIdleState();

    /// <summary>
    /// 予兆揺れ状態への入場処理（予兆色変更・タイマー初期化など）を行う
    /// </summary>
    void EnterShakingState();

    /// <summary>
    /// 予兆揺れ状態の更新処理を行う
    /// </summary>
    /// <param name="dt">経過時間（秒）</param>
    void UpdateShakingState(float dt);

    /// <summary>
    /// 予兆揺れ状態からの退場処理を行う
    /// </summary>
    void ExitShakingState();
    bool IsShakeFinished() const { return fallDelayTimer_ >= shakeDuration_; }

    /// <summary>
    /// 自由落下状態への入場処理を行う
    /// </summary>
    void EnterFallingState();

    /// <summary>
    /// 自由落下状態の物理更新・着地判定を行う
    /// </summary>
    /// <param name="dt">経過時間（秒）</param>
    void UpdateFallingState(float dt);

    /// <summary>
    /// 着地停止状態への入場処理を行う
    /// </summary>
    void EnterLandedState();

    /// <summary>
    /// 着地停止状態の更新処理を行う
    /// </summary>
    /// <param name="dt">経過時間（秒）</param>
    void UpdateLandedState(float dt);

    /// <summary>
    /// リスポーン待機状態への入場処理を行う
    /// </summary>
    void EnterRespawningState();

    /// <summary>
    /// リスポーン待機状態のタイマー更新を行う
    /// </summary>
    /// <param name="dt">経過時間（秒）</param>
    void UpdateRespawningState(float dt);

    /// <summary>
    /// 通常時のデフォルトカラーを設定し、予兆色も合わせて更新する
    /// </summary>
    void SetDefaultColor(const Vector4& color);
    void SetBaseColor(const Vector4& color) override { SetDefaultColor(color); }
    const Vector4& GetDefaultColor() const { return defaultColor_; }

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiによるリアルタイムパラメータ調整・デバッグ用UIを描画する
    /// </summary>
    void DrawImGui() override;
#endif // USE_IMGUI

private:
    // 地面（Solidブロック）との衝突判定と接地処理
    bool CheckGroundCollision(float nextY, float& outGroundY);

    // 接続グループの全ブロックを相対位置を保ったまま一斉に着地させる
    void LandConnectedGroup(float offsetY);

    // デフォルト色から予兆色（警告色）を自動生成
    void UpdateShakeColor();

private:
    // 落下ブロックの状態遷移を管理するステートマシン
    StateMachine<FallBlock> stateMachine_;
    // 予兆振動による現在の描画オフセット（ワールド単位）
    Vector3 currentShakeOffset_{ 0.0f, 0.0f, 0.0f };

    // --- 位置・速度・サイズ ---
    // リセット復帰用の初期ワールド座標
    Vector3 initialPos_{ 0.0f, 0.0f, 0.0f };
    // 現在のワールド座標
    Vector3 currentPos_{ 0.0f, 0.0f, 0.0f };
    // 現在のワールド移動速度（ワールド単位/秒）
    Vector3 velocity_{ 0.0f, 0.0f, 0.0f };
    // ブロックの幅（ワールド単位）
    float width_ = 1.0f;
    // ブロックの高さ（ワールド単位）
    float height_ = 1.0f;

    // --- 接触検知用フラグ ---
    // このフレームでプレイヤーが上面に乗っているか
    bool isPlayerStanding_ = false;
    // このフレームでプレイヤーが側面に接触しているか
    bool isPlayerTouchingSide_ = false;
    // ブロックのソリッド判定有効フラグ
    bool isSolid_ = true;
    // 連結ブロック間の再帰リセットによる無限ループ防止フラグ
    bool isResetting_ = false;

    // マップチップ上で接続されている隣接FallBlock一覧（非所有）
    std::vector<FallBlock*> connectedFallBlocks_;

    // --- 物理・演出パラメータ ---
    // 落下前の揺れ・予兆時間（秒）
    float shakeDuration_ = 0.28f;
    // 左右の揺れの強さ（ワールド単位）
    float shakeIntensity_ = 0.08f;
    // プレイヤーが乗ったときの沈み込み量（ワールド単位）
    float sinkAmount_ = 0.12f;
    // 重力加速度（ワールド単位/秒^2）
    float gravity_ = -32.0f;
    // 終端速度（最大落下速度、ワールド単位/秒）
    float terminalVelocity_ = -28.0f;
    // 地面（Solidブロック）に着地したら停止するか
    bool stopOnGround_ = true;
    // リスポーンまでの時間（秒、0以下ならリスポーンしない）
    float respawnTime_ = 0.0f;
    // 予兆揺れの経過タイマー（秒）
    float fallDelayTimer_ = 0.0f;
    // リスポーン待機の経過タイマー（秒）
    float respawnTimer_ = 0.0f;
    // 各状態での経過時間（秒）
    float stateTimer_ = 0.0f;

    // --- 外見演出用 ---
    // 通常カラー（RGBA、JSON/エディタ保存色と同期）
    Vector4 defaultColor_{ 1.0f, 1.0f, 1.0f, 1.0f };
    // 予兆時カラー（RGBA）
    Vector4 shakeColor_{ 0.85f, 0.45f, 0.20f, 1.0f };
    // エディタ上で設定された初期色をキャプチャ済みかのフラグ
    bool colorInitialized_ = false;
};

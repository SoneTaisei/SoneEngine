#pragma once
#include "Game2D/Blocks/BaseBlock.h"
#include <memory>

#include "Effect/GPUParticle/GPUParticleSystem.h"

/// <summary>
/// プレイヤーが接触するとダッシュ回数を即座に回復し、GPUパーティクルエフェクトを再生する回復ブロック
/// </summary>
class DashRecovery : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;
    ~DashRecovery() override;

    /// <summary>
    /// モデル・マテリアル・コライダー・GPUパーティクルを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    /// <summary>
    /// 浮遊アニメーション・リスポーン管理・GPUパーティクルを更新する
    /// </summary>
    void Update() override;

    /// <summary>
    /// 本体およびGPUパーティクルを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 足場として衝突するか（デフォルトはすり抜けアイテム、設定で足場化可能）
    /// </summary>
    bool IsSolid() const override { return isSolid_ && isActive_; }
    bool IsOneWay() const override { return false; }

    /// <summary>
    /// プレイヤー接触時にダッシュ回復とエフェクト発動を行う
    /// </summary>
    void OnCollision(Player2D* player) override;

    /// <summary>
    /// プレイヤーがブロックの上に乗っている時の処理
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
    /// JSONやエディタ定義のベースカラーを反映する
    /// </summary>
    void SetBaseColor(const Vector4& color) override;
    void SetBaseScale(const Vector3& scale) override { baseScale_ = scale; }
    const Vector4& GetColor() const { return color_; }

    /// <summary>
    /// ステージ再開時・リトライ時の状態リセット処理
    /// </summary>
    void Reset() override;

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiによるリアルタイムパラメータ調整・デバッグ用UIを描画する
    /// </summary>
    void DrawImGui() override;
#endif // USE_IMGUI

    /// <summary>
    /// ダッシュ回復・アイテム取得およびパーティクル再生処理を実行する
    /// </summary>
    /// <param name="player">取得したプレイヤー（非所有、nullptrの可能性あり）</param>
    void Collect(Player2D* player);

    /// <summary>
    /// クールダウン後に再取得可能な状態へ復活させる
    /// </summary>
    void Respawn();

private:
    // --- 配置・外観パラメータ ---
    // 配置基準のワールド座標
    Vector3 basePosition_{ 0.0f, 0.0f, 0.0f };
    // 配置基準のスケール
    Vector3 baseScale_{ 1.0f, 1.0f, 1.0f };
    // 本体の描画カラー（RGBA、初期値はシアン）
    Vector4 color_{ 0.35f, 0.85f, 1.0f, 1.0f };
    // クールダウン中のゴースト表示透明度 (0.0〜1.0)
    float inactiveAlpha_ = 0.25f;

    // --- アニメーション用 ---
    // 浮遊・回転アニメーション用の経過タイマー（秒）
    float hoverTimer_ = 0.0f;
    // 上下浮遊の周波数係数（rad/s）
    float hoverSpeed_ = 3.0f;
    // 上下浮遊の振幅（ワールド単位）
    float hoverAmplitude_ = 0.12f;
    // Y軸回転速度（rad/s）
    float rotationSpeed_ = 1.8f;
    // 復活時ポップアップ演出の残りタイマー（秒）
    float respawnAnimTimer_ = 0.0f;
    // 復活時ポップアップ演出の総時間（秒）
    const float respawnAnimDuration_ = 0.35f;

    // --- ゲームプレイパラメータ ---
    // 足場として乗れるようにするか（falseですり抜けアイテム）
    bool isSolid_ = false;
    // 現在取得可能かどうかのフラグ
    bool isActive_ = true;
    // 取得後の復活待機時間（秒）
    float respawnTime_ = 2.5f;
    // 復活待ちクールダウンタイマー（秒）
    float respawnTimer_ = 0.0f;
    // 取得時のヒットストップ時間（秒）
    float hitstopDuration_ = 0.03f;
    // 取得時の微小なカメラ揺れの強さ
    float cameraShakePower_ = 0.15f;

    // --- エフェクト調整パラメータ ---
    // バースト強制全放出モード（false時はエフェクト定義通りの自然な発生）
    bool useBurstTrigger_ = false;

    // GPUパーティクルエフェクト (DashRecaveryEffect)
    std::unique_ptr<GPUParticleSystem> gpuParticleSystem_;

    // --- デバッグ統計 ---
    // デバッグ表示用の累計取得回数
    static int sTotalCollectCount_;
};

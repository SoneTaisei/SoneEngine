#pragma once
#include "Game2D/Blocks/BaseBlock.h"
#include <vector>
#include <memory>

/// <summary>
/// 通常時は足場・壁として機能し、ダッシュで激突した時のみ破壊されるブロッククラス
/// </summary>
class BreakableBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// モデル・マテリアル・コライダー・破片演出を初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    /// <summary>
    /// 毎フレームの更新処理（破片アニメーション・復活タイマーなど）
    /// </summary>
    void Update() override;

    /// <summary>
    /// 描画処理（壊れていない時は本体、壊れている時は破片を描画）
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 当たり判定が有効かどうか（壊れていない時は通常ブロックと同じソリッド）
    /// </summary>
    bool IsSolid() const override { return !isBroken_; }
    bool IsOneWay() const override { return false; }

    /// <summary>
    /// プレイヤーが接触した瞬間の処理（ダッシュ中なら破壊する）
    /// </summary>
    /// <param name="player">接触したプレイヤー（非所有、nullptrの可能性あり）</param>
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
    /// ブロックの破壊処理を実行する
    /// </summary>
    /// <param name="player">破壊のきっかけとなったプレイヤー（非所有、nullptr許容）</param>
    /// <param name="triggerChain">隣接する破壊可能ブロックも連鎖破壊するか</param>
    void Break(Player2D* player = nullptr, bool triggerChain = true);

    /// <summary>
    /// 単体ブロックの内部破壊処理（破片の飛散演出など）
    /// </summary>
    /// <param name="player">破壊のきっかけとなったプレイヤー（非所有、nullptr許容）</param>
    /// <param name="inheritedDashDir">破片に引き継ぐダッシュ方向ベクトル</param>
    void BreakInternal(Player2D* player, const Vector3& inheritedDashDir = { 1.0f, 0.0f, 0.0f });

    /// <summary>
    /// 破壊されたブロックを元の状態へ復活させる
    /// </summary>
    void Respawn();

    /// <summary>
    /// JSONプロパティからパラメータを読み込む
    /// </summary>
    void SetProperties(const nlohmann::json& properties) override;

    /// <summary>
    /// 現在のパラメータをJSONプロパティへ書き出す
    /// </summary>
    void GetProperties(nlohmann::json& properties) const override;

    /// <summary>
    /// ベースカラーを設定し、本体と破片の色を同期する
    /// </summary>
    void SetBaseColor(const Vector4& color) override;
    void SetBaseScale(const Vector3& scale) override { baseScale_ = scale; }
    const Vector4& GetBlockColor() const { return blockColor_; }

    /// <summary>
    /// ステージ再開時・リトライ時の状態リセット処理
    /// </summary>
    void Reset() override;

    bool IsBroken() const { return isBroken_; }
    bool IsBreakConnected() const { return breakConnected_; }
    void SetBreakConnected(bool enable) { breakConnected_ = enable; }

    /// <summary>
    /// 接触面とダッシュ方向から破壊すべきかを判定する
    /// </summary>
    /// <param name="player">判定対象のプレイヤー（非所有、nullptr時はfalse）</param>
    bool ShouldBreakFromContact(Player2D* player) const;

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiによるリアルタイムパラメータ調整・デバッグ用UIを描画する
    /// </summary>
    void DrawImGui() override;
#endif // USE_IMGUI

private:
    /// <summary>
    /// 破壊時に飛散する破片パーティクル1片のデータ
    /// </summary>
    struct Debris {
        // 破片のGameObject
        std::unique_ptr<GameObject> gameObject;
        // 初期スケール
        Vector3 initialScale{ 0.3f, 0.3f, 0.3f };
        // ワールド速度ベクトル
        Vector3 velocity{ 0.0f, 0.0f, 0.0f };
        // 各軸の回転角速度（rad/s）
        Vector3 rotationVelocity{ 0.0f, 0.0f, 0.0f };
        // 経過時間（秒）
        float timer = 0.0f;
        // 生存時間（秒）
        float lifetime = 0.6f;
        // 表示・更新中フラグ
        bool active = false;
    };

    // --- 破壊・復活状態 ---
    // 破壊状態フラグ
    bool isBroken_ = false;
    // 接触面に応じた方向のダッシュのみで壊れるか
    bool requireDirectionalDash_ = true;
    // 連結しているブロックをまとめて破壊するか
    bool breakConnected_ = true;
    // 自動復活カウントタイマー（秒）
    float respawnTimer_ = 0.0f;
    // 自動復活までの秒数（0以下なら復活しない）
    float respawnTime_ = 0.0f;
    
    // --- 演出パラメータ ---
    // ブロックの色（壊れやすい岩・レンガ調）
    Vector4 blockColor_ = { 0.72f, 0.48f, 0.34f, 1.0f };
    // 破壊時のヒットストップ時間（秒）
    float hitstopDuration_ = 0.06f;
    // 破壊時のカメラ揺れの強さ
    float cameraShakePower_ = 0.25f;
    // 破壊時のカメラ揺れ時間（秒）
    float cameraShakeDuration_ = 0.15f;

    // --- 初期配置情報 ---
    // 配置基準のワールド座標
    Vector3 basePosition_{ 0.0f, 0.0f, 0.0f };
    // 配置基準のスケール
    Vector3 baseScale_{ 1.0f, 1.0f, 1.0f };

    // 破片パーティクルリスト
    std::vector<Debris> debrisList_;
};

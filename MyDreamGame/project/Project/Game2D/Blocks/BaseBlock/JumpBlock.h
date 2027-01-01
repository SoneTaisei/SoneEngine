#pragma once
#include "Game2D/Blocks/BaseBlock.h"

/// <summary>
/// プレイヤーが触れると指定方向へ大きく跳ね上げるジャンプ台ブロック
/// </summary>
class JumpBlock : public BaseMapObject {
public:
    /// <summary>
    /// 周囲ブロックの配置に応じたジャンプ台の向き
    /// </summary>
    enum class BounceDirection {
        kUp,     // 上向き
        kDown,   // 下向き
        kLeft,   // 左向き
        kRight,  // 右向き
        kCenter  // 浮遊（全方向対応）
    };

    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// 向き判定・見た目・固定AABBコライダーを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;
    
    /// <summary>
    /// 当たり判定がソリッドかどうか（すり抜け防止）
    /// </summary>
    bool IsSolid() const override { return true; }

    /// <summary>
    /// 毎フレームの更新（バウンド時のばねアニメーション計算）
    /// </summary>
    void Update() override;

    /// <summary>
    /// アニメーション状態とTransformを初期状態へ戻す
    /// </summary>
    void Reset() override;

    /// <summary>
    /// 判定用の固定ワールドAABBを取得する（アニメーション変形の影響を受けない）
    /// </summary>
    AABB2D GetAABB() const override;

    /// <summary>
    /// プレイヤーが上に乗った際の処理
    /// </summary>
    void OnPlayerStand() override;

    /// <summary>
    /// プレイヤーと接触した際に跳ね上げ処理を実行する
    /// </summary>
    void OnCollision(Player2D* player) override;

    /// <summary>
    /// JSONプロパティから跳ね上げ初速などを読み込む
    /// </summary>
    void SetProperties(const nlohmann::json& properties) override;
    void SetBaseScale(const Vector3& scale) override { baseScale_ = scale; }

    /// <summary>
    /// 周囲のブロック配置からばねの向きを自動判定する
    /// </summary>
    BounceDirection DetermineFacingDirection() const;

    /// <summary>
    /// 指定された向きに応じたZ軸回転角（ラジアン）を取得する
    /// </summary>
    float GetRotationZForDirection(BounceDirection dir) const;

    /// <summary>
    /// 指定方向のバウンドアニメーションを開始する
    /// </summary>
    void TriggerBounce(BounceDirection dir);

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiによるジャンプ台パラメータ調整用UIを描画する
    /// </summary>
    void DrawImGui() override;
#endif // USE_IMGUI

private:
    // --- ジャンプ初速パラメータ ---
    // 縦方向の跳ね上げ初速（ワールド単位/秒）
    float jumpVelocityVertical_ = 15.0f;
    // 横方向の跳ね上げ初速（ワールド単位/秒）
    float jumpVelocityHorizontal_ = 15.0f;

    // --- バウンドアニメーション用変数（物理スプリングシミュレーション） ---
    // バウンドアニメーション再生中フラグ
    bool isBouncing_ = false;
    // 主軸のスケール変位量（負で縮み、正で伸び）
    float bounceAmount_ = 0.0f;
    // 主軸変位の時間変化速度（1/秒）
    float bounceVelocity_ = 0.0f;
    // 現在のバウンド方向
    BounceDirection bounceDir_ = BounceDirection::kUp;

    // --- ベースTransform（初期配置基準） ---
    // 基準ワールド座標
    Vector3 basePosition_ = {0.0f, 0.0f, 0.0f};
    // 基準スケール
    Vector3 baseScale_ = {1.0f, 1.0f, 1.0f};
    // 基準回転角（ラジアン）
    Vector3 baseRotation_ = {0.0f, 0.0f, 0.0f};
    // アニメーション中も不変の当たり判定用ワールドAABB
    AABB2D baseAABB_{};
    // 基準Transform・AABBを初期化済みかどうかのフラグ
    bool baseCaptured_ = false;

    // --- アニメーション設定パラメータ ---
    // ばね定数（硬さ・復元周波数）
    float stiffness_ = 280.0f;
    // 減衰係数（余韻の収束速さ）
    float damping_ = 14.0f;
    // 発動直後の初期縮み変位量
    float initialSquash_ = -0.42f;
    // 発動時の伸び方向初速（1/秒）
    float initialVelocity_ = 12.0f;
    // 垂直軸の逆拡縮比（Squash & Stretch用）
    float crossScaleRatio_ = 0.35f;
};

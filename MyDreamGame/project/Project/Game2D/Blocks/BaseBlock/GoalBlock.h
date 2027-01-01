#pragma once
#include "Game2D/Blocks/BaseBlock.h"

/// <summary>
/// プレイヤーが接触するとステージクリア（ゴール到達）になるブロック
/// </summary>
class GoalBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// 見た目・初期座標・コライダーを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    /// <summary>
    /// 上下浮遊アニメーションを更新する
    /// </summary>
    void Update() override;

    /// <summary>
    /// 浮遊タイマーと位置を初期状態へ戻す
    /// </summary>
    void Reset() override;

    /// <summary>
    /// プレイヤー接触時にゴール到達を通知する
    /// </summary>
    void OnCollision(Player2D* player) override;

    /// <summary>
    /// JSONプロパティから浮遊パラメータを読み込む
    /// </summary>
    void SetProperties(const nlohmann::json& properties) override;

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiによるゴール設定用UIを描画する
    /// </summary>
    void DrawImGui() override;
#endif // USE_IMGUI

private:
    // 配置基準のワールド座標
    Vector3 basePosition_ = { 0.0f, 0.0f, 0.0f };
    // 上下浮遊の振幅（ワールド単位）
    float floatAmplitude_ = 0.25f;
    // 浮遊の角周波数（rad/s）
    float floatSpeed_ = 2.0f;
    // 浮遊アニメーション用の累積位相（ラジアン）
    float floatTimer_ = 0.0f;
};

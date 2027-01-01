#pragma once
#include "BaseBlock.h"

/// <summary>
/// マップ上にUIや装飾を表示するためのブロッククラス（当たり判定なし）
/// </summary>
class MapUI : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// 見た目のみの初期化を行う（コライダーは生成しない）
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    /// <summary>
    /// 毎フレームの更新処理
    /// </summary>
    void Update() override;

    // --- 当たり判定を持たない純粋な表示用ブロック ---
    bool IsSolid() const override { return false; }
    bool IsOneWay() const override { return false; }
    bool IsHazard() const override { return false; }

    /// <summary>
    /// JSONプロパティからZオフセットと回転角を読み込む
    /// </summary>
    void SetProperties(const nlohmann::json& properties) override;

    /// <summary>
    /// Zオフセットと回転角をJSONプロパティへ書き出す
    /// </summary>
    void GetProperties(nlohmann::json& properties) const override;

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiによる表示・配置調整用UIを描画する
    /// </summary>
    void DrawImGui() override;
#endif // USE_IMGUI

private:
    void ApplyTransform();

    // 奥行き（Z軸）のワールドオフセット
    float zOffset_ = 0.0f;
    // Z軸回転角度（度数法）
    float rotationDeg_ = 0.0f;
};

#pragma once
#include "BaseBlock.h"

/// <summary>
/// MapUI - マップ上にUIや装飾を表示するためのブロッククラス（当たり判定なし）
/// </summary>
class MapUI : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    // 初期化処理（見た目のみのセットアップ・コライダーは生成しない）
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    // 毎フレームの更新処理
    void Update() override;

    // 当たり判定を持たない純粋な表示用ブロック
    bool IsSolid() const override { return false; }
    bool IsOneWay() const override { return false; }
    bool IsHazard() const override { return false; }

    // JSONプロパティの読み込み・保存
    void SetProperties(const nlohmann::json& properties) override;
    void GetProperties(nlohmann::json& properties) const override;

#ifdef USE_IMGUI
    // ImGuiによるデバッグ・配置調整用UI
    void DrawImGui() override;
#endif

private:
    void ApplyTransform();

    float zOffset_ = 0.0f;      // 奥行き（Z軸）のオフセット
    float rotationDeg_ = 0.0f;  // Z軸回転角度（度数法）
};

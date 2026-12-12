#include "MapUI.h"
#include "BlockFactory.h"
#include "Core/MathConstants.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif

// BlockFactoryへの自動登録マクロ（プロジェクト起動時に登録されます）
REGISTER_BLOCK_CLASS(MapUI);

namespace {
    using MathConstants::kDegToRad;
}

void MapUI::ApplyTransform() {
    if (auto* go = GetGameObject()) {
        if (auto* tc = go->GetComponent<TransformComponent>()) {
            Vector3 pos = tc->GetPosition();
            pos.z = zOffset_;
            tc->SetPosition(pos);

            Vector3 rot = tc->GetRotation();
            rot.z = rotationDeg_ * kDegToRad;
            tc->SetRotation(rot);
        }
    }
}

void MapUI::Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) {
    SetGameObject(std::make_unique<GameObject>("MapUI"));
    auto* tc = GetGameObject()->AddComponent<TransformComponent>();
    auto* prc = GetGameObject()->AddComponent<PrimitiveRendererComponent>();

    prc->Initialize(device, boxPrimitive);
    prc->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    tc->SetScale({ width, height, 1.0f });
    tc->SetPosition({ worldX, worldY, zOffset_ });
    tc->SetRotation({ 0.0f, 0.0f, rotationDeg_ * kDegToRad });
    prc->SetLightingType(1);

    // UI表示専用のためコライダー（SetupCollider）は追加しない
}

void MapUI::Update() {
    // 基底クラスの更新（GameObjectの更新と描画キューへの登録）
    BaseMapObject::Update();
}

void MapUI::SetProperties(const nlohmann::json& properties) {
    bool changed = false;
    if (properties.contains("zOffset") && properties["zOffset"].is_number()) {
        zOffset_ = properties["zOffset"].get<float>();
        changed = true;
    }
    if (properties.contains("rotationDeg") && properties["rotationDeg"].is_number()) {
        rotationDeg_ = properties["rotationDeg"].get<float>();
        changed = true;
    } else if (properties.contains("rotationZ") && properties["rotationZ"].is_number()) {
        rotationDeg_ = properties["rotationZ"].get<float>();
        changed = true;
    }
    if (changed) {
        ApplyTransform();
    }
}

void MapUI::GetProperties(nlohmann::json& properties) const {
    properties["zOffset"] = zOffset_;
    properties["rotationDeg"] = rotationDeg_;
}

#ifdef USE_IMGUI
void MapUI::DrawImGui() {
    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "[MapUI 表示設定]");
    bool changed = false;
    if (ImGui::DragFloat("Zオフセット (zOffset)", &zOffset_, 0.05f, -5.0f, 5.0f)) {
        changed = true;
    }
    if (ImGui::DragFloat("回転角度 (度)", &rotationDeg_, 1.0f, -360.0f, 360.0f)) {
        changed = true;
    }
    if (ImGui::Button("90度回転 (+90°)")) {
        rotationDeg_ += 90.0f;
        if (rotationDeg_ >= 360.0f) rotationDeg_ -= 360.0f;
        changed = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("0°")) { rotationDeg_ = 0.0f; changed = true; }
    ImGui::SameLine();
    if (ImGui::Button("90°")) { rotationDeg_ = 90.0f; changed = true; }
    ImGui::SameLine();
    if (ImGui::Button("180°")) { rotationDeg_ = 180.0f; changed = true; }
    ImGui::SameLine();
    if (ImGui::Button("270°")) { rotationDeg_ = 270.0f; changed = true; }

    if (changed) {
        ApplyTransform();
    }
}
#endif

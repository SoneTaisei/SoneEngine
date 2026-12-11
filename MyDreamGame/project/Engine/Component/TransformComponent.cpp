#include "TransformComponent.h"
#include "Core/Utility/TransformFunctions.h"
#ifdef USE_IMGUI
#include "imgui.h"
#endif

void TransformComponent::Initialize() {
    // 初回フレームから正しいワールド行列を参照できるよう初期化時に計算しておく
    UpdateMatrix();
}

void TransformComponent::Update() {
    // 値が変更されたフレームだけ再計算し、毎フレームの不要な行列演算を防ぐ
    if (isDirty_) {
        UpdateMatrix();
    }
}

void TransformComponent::UpdateMatrix() {
    worldMatrix_ = TransformFunctions::MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);

    // 親が設定されている場合は、ローカル行列に親のワールド行列を掛けて階層変換を適用する
    if (parent_) {
        worldMatrix_ = TransformFunctions::Multiply(worldMatrix_, parent_->GetWorldMatrix());
    }

    // 最新の状態になったためダーティフラグを下ろす
    isDirty_ = false;
}

void TransformComponent::DisplayImGui() {
#ifdef USE_IMGUI
    // インスペクタ上のトランスフォーム編集UI（値が変わったら行列を更新対象にする）
    if (ImGui::TreeNode("TransformComponent")) {
        if (ImGui::DragFloat3("Position", &transform_.translate.x, 0.1f)) isDirty_ = true;
        if (ImGui::DragFloat3("Rotation", &transform_.rotate.x, 0.01f)) isDirty_ = true;
        if (ImGui::DragFloat3("Scale", &transform_.scale.x, 0.1f)) isDirty_ = true;

        // 対称化（鏡映反転に合わせて、反転軸以外の2軸の回転角も符号反転させる）
        ImGui::Spacing();
        ImGui::Text("対称化 (Symmetry Flip):");

        // X軸（左右）反転
        if (ImGui::Button("Flip X (左右)")) {
            transform_.translate.x = -transform_.translate.x;
            transform_.rotate.y = -transform_.rotate.y;
            transform_.rotate.z = -transform_.rotate.z;
            transform_.scale.x = -transform_.scale.x;
            isDirty_ = true;
        }
        ImGui::SameLine();

        // Y軸（上下）反転
        if (ImGui::Button("Flip Y (上下)")) {
            transform_.translate.y = -transform_.translate.y;
            transform_.rotate.x = -transform_.rotate.x;
            transform_.rotate.z = -transform_.rotate.z;
            transform_.scale.y = -transform_.scale.y;
            isDirty_ = true;
        }
        ImGui::SameLine();

        // Z軸（前後）反転
        if (ImGui::Button("Flip Z (前後)")) {
            transform_.translate.z = -transform_.translate.z;
            transform_.rotate.x = -transform_.rotate.x;
            transform_.rotate.y = -transform_.rotate.y;
            transform_.scale.z = -transform_.scale.z;
            isDirty_ = true;
        }

        ImGui::TreePop();
    }
#endif // USE_IMGUI
}

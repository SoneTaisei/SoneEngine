#pragma once
#ifdef USE_IMGUI
#include "../externals/imgui/imgui.h" // ImGuiを使うため
#endif // USE_IMGUI
#include "GameObject/Object3D.h"
#include <string>

/// <summary>
/// 指定したObject3Dの編集用ImGuiウィンドウを表示する（USE_IMGUI有効時のみ動作）
/// </summary>
/// <param name="name">ImGui上に表示するラベル名</param>
/// <param name="object">表示対象のObject3Dポインタ（nullptr時は何もしない）</param>
inline void ShowObject3DGui(const std::string &name, Object3D *object) {
    if (object == nullptr)
        return;

#ifdef USE_IMGUI
    ImGui::PushID(object);
    object->DisplayImGui(name);
    ImGui::PopID();
#endif // USE_IMGUI
}

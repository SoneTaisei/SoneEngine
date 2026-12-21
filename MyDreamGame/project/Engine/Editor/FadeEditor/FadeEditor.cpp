#ifdef USE_IMGUI
#include "FadeEditor.h"
#include "Effect/Fade/FadeController.h"
#include <algorithm>
#include <cstring>

void FadeEditor::Initialize() {
    selectedIndex_ = 0;
    manualPreview_ = false;
    manualProgress_ = 0.5f;
}

void FadeEditor::SetStatusMessage(const std::string& msg, float duration) {
    statusMessage_ = msg;
    statusTimer_ = duration;
}

void FadeEditor::Update(float deltaTime) {
    if (statusTimer_ > 0.0f) {
        statusTimer_ -= deltaTime;
        if (statusTimer_ <= 0.0f) {
            statusMessage_.clear();
        }
    }
}

void FadeEditor::DrawEasingCurveGraph(const char* label, EasingType type, float width, float height, ImU32 lineColor, float highlightT) {
    ImGui::BeginGroup();
    ImGui::TextDisabled("%s (%s)", label, Easing::GetName(type));

    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize(width, height);
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    // 背景と枠線
    drawList->AddRectFilled(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), IM_COL32(24, 26, 32, 255), 4.0f);
    drawList->AddRect(canvasPos, ImVec2(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y), IM_COL32(80, 85, 95, 255), 4.0f);

    float pad = 8.0f;
    float plotW = canvasSize.x - pad * 2.0f;
    float plotH = canvasSize.y - pad * 2.0f;
    float baseX = canvasPos.x + pad;
    float baseY = canvasPos.y + pad + plotH;

    // 0 と 1 の基準ガイド線
    drawList->AddLine(ImVec2(baseX, baseY), ImVec2(baseX + plotW, baseY), IM_COL32(65, 68, 75, 180));
    drawList->AddLine(ImVec2(baseX, canvasPos.y + pad), ImVec2(baseX + plotW, canvasPos.y + pad), IM_COL32(65, 68, 75, 180));

    // イージング曲線プロット
    constexpr int kSegments = 32;
    ImVec2 prevPt;
    for (int i = 0; i <= kSegments; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(kSegments);
        float yVal = Easing::Evaluate(type, t);
        ImVec2 pt(baseX + t * plotW, baseY - yVal * plotH);
        if (i > 0) {
            drawList->AddLine(prevPt, pt, lineColor, 2.0f);
        }
        prevPt = pt;
    }

    // 再生中ハイライト点
    if (highlightT >= 0.0f && highlightT <= 1.0f) {
        float yVal = Easing::Evaluate(type, highlightT);
        ImVec2 dotPt(baseX + highlightT * plotW, baseY - yVal * plotH);
        drawList->AddCircleFilled(dotPt, 4.5f, IM_COL32(255, 220, 80, 255));
    }

    ImGui::Dummy(canvasSize);
    ImGui::EndGroup();
}

void FadeEditor::DrawUI(bool* pOpen) {
    auto* presetMgr = FadePresetManager::GetInstance();
    auto* fadeCtrl = FadeController::GetInstance();

    if (!ImGui::Begin("フェードエディター", pOpen)) {
        if (manualPreview_) {
            manualPreview_ = false;
            fadeCtrl->SetManualPreview(false, FadePreset{}, 0.0f);
        }
        ImGui::End();
        return;
    }

    auto& presets = presetMgr->GetPresets();
    if (presets.empty()) {
        selectedIndex_ = -1;
    } else {
        selectedIndex_ = std::clamp(selectedIndex_, 0, static_cast<int>(presets.size()) - 1);
    }

    // =========================================================================
    // 1. 上部ツールバー（保存・再読込・テスト再生・死亡切替モード）
    // =========================================================================
    if (ImGui::Button("保存 (Save)", ImVec2(95, 26))) {
        if (presetMgr->SaveToFile()) {
            SetStatusMessage("JSONに保存しました");
        } else {
            SetStatusMessage("保存に失敗しました");
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("再読込 (Load)", ImVec2(105, 26))) {
        if (presetMgr->LoadFromFile()) {
            SetStatusMessage("JSONを再読込しました");
        } else {
            SetStatusMessage("読込に失敗しました");
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("初期プリセット復元", ImVec2(130, 26))) {
        presetMgr->ResetToDefaults();
        selectedIndex_ = 0;
        SetStatusMessage("初期プリセットを復元しました");
    }

    const char* pickModeItems[] = { "順番に切替", "ランダム", "先頭で固定" };

    ImGui::SameLine();
    ImGui::Text("| シーン:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(110.0f);
    int scenePickIdx = static_cast<int>(presetMgr->GetScenePickMode());
    if (ImGui::Combo("##ScenePickMode", &scenePickIdx, pickModeItems, 3)) {
        presetMgr->SetScenePickMode(static_cast<FadePickMode>(scenePickIdx));
    }

    ImGui::SameLine();
    ImGui::Text("死亡:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(110.0f);
    int deathPickIdx = static_cast<int>(presetMgr->GetDeathPickMode());
    if (ImGui::Combo("##DeathPickMode", &deathPickIdx, pickModeItems, 3)) {
        presetMgr->SetDeathPickMode(static_cast<FadePickMode>(deathPickIdx));
    }

    if (!statusMessage_.empty()) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.35f, 0.9f, 0.45f, 1.0f), "%s", statusMessage_.c_str());
    }

    ImGui::Separator();

    // =========================================================================
    // 2. プレビュー操作バー
    // =========================================================================
    bool hasSelection = (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(presets.size()));
    ImGui::BeginDisabled(!hasSelection);
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.52f, 0.30f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.24f, 0.65f, 0.38f, 1.0f));
    if (ImGui::Button("▶ テスト再生 (Out→Hold→In)", ImVec2(200, 26))) {
        manualPreview_ = false;
        fadeCtrl->PlayPreview(presets[selectedIndex_]);
    }
    ImGui::PopStyleColor(2);
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("■ 停止", ImVec2(70, 26))) {
        manualPreview_ = false;
        fadeCtrl->Stop();
    }

    ImGui::SameLine();
    if (ImGui::Button("シーンタグテスト", ImVec2(125, 26))) {
        manualPreview_ = false;
        fadeCtrl->PlayByTag("Scene", presetMgr->GetScenePickMode());
    }

    ImGui::SameLine();
    if (ImGui::Button("死亡タグテスト", ImVec2(115, 26))) {
        manualPreview_ = false;
        fadeCtrl->PlayByTag("Death", presetMgr->GetDeathPickMode());
    }

    ImGui::SameLine();
    if (ImGui::Checkbox("手動スクラブ", &manualPreview_)) {
        if (!manualPreview_) {
            fadeCtrl->SetManualPreview(false, FadePreset{}, 0.0f);
        }
    }

    if (manualPreview_ && hasSelection) {
        ImGui::SameLine();
        ImGui::SetNextItemWidth(160.0f);
        ImGui::SliderFloat("##ManualProgress", &manualProgress_, 0.0f, 1.0f, "進行度: %.2f");
        fadeCtrl->SetManualPreview(true, presets[selectedIndex_], manualProgress_);
    } else if (manualPreview_) {
        manualPreview_ = false;
        fadeCtrl->SetManualPreview(false, FadePreset{}, 0.0f);
    }

    // 現在の再生ステータス表示
    if (fadeCtrl->IsFading()) {
        ImGui::SameLine();
        const char* stateStr = fadeCtrl->IsFadingOut() ? "FadeOut" : (fadeCtrl->IsHolding() ? "Hold" : "FadeIn");
        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "[%s: %.2f]", stateStr, fadeCtrl->GetProgress());
    }

    ImGui::Separator();

    // =========================================================================
    // 3. 左右2ペイン（左: プリセット一覧 / 右: 詳細インスペクター）
    // =========================================================================
    float leftWidth = 240.0f;
    ImGui::BeginChild("FadePresetListPane", ImVec2(leftWidth, 0), true);

    const char* filterItems[] = { "すべて", "Scene", "Death" };
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##TagFilter", &tagFilterIndex_, filterItems, 3);

    if (ImGui::Button("＋ 追加", ImVec2(72, 24))) {
        FadePreset newPreset;
        newPreset.name = "NewFade";
        newPreset.tag = (tagFilterIndex_ == 2) ? "Death" : "Scene";
        presetMgr->AddPreset(newPreset);
        selectedIndex_ = static_cast<int>(presetMgr->GetPresets().size()) - 1;
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!hasSelection);
    if (ImGui::Button("複製", ImVec2(64, 24))) {
        presetMgr->DuplicatePreset(selectedIndex_);
        selectedIndex_++;
    }
    ImGui::SameLine();
    if (ImGui::Button("削除", ImVec2(64, 24))) {
        if (presetMgr->RemovePreset(selectedIndex_)) {
            if (selectedIndex_ >= static_cast<int>(presetMgr->GetPresets().size())) {
                selectedIndex_ = static_cast<int>(presetMgr->GetPresets().size()) - 1;
            }
            hasSelection = (selectedIndex_ >= 0);
        }
    }
    ImGui::EndDisabled();

    ImGui::Separator();

    for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
        const auto& p = presets[i];
        if (tagFilterIndex_ == 1 && p.tag != "Scene") continue;
        if (tagFilterIndex_ == 2 && p.tag != "Death") continue;

        ImGui::PushID(i);
        // カラーアイコン
        ImVec4 colVec(p.color[0], p.color[1], p.color[2], 1.0f);
        ImGui::ColorButton("##Swatch", colVec, ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop, ImVec2(14, 14));
        ImGui::SameLine();

        std::string label = "[" + p.tag + "] " + p.name;
        bool isSelected = (selectedIndex_ == i);
        if (ImGui::Selectable(label.c_str(), isSelected)) {
            selectedIndex_ = i;
        }
        ImGui::PopID();
    }

    ImGui::EndChild();

    ImGui::SameLine();

    // 右ペイン: プリセット編集
    ImGui::BeginChild("FadeInspectorPane", ImVec2(0, 0), true);
    if (hasSelection) {
        FadePreset& p = presets[selectedIndex_];

        strcpy_s(nameBuf_, sizeof(nameBuf_), p.name.c_str());
        if (ImGui::InputText("プリセット名", nameBuf_, sizeof(nameBuf_))) {
            p.name = nameBuf_;
        }

        strcpy_s(tagBuf_, sizeof(tagBuf_), p.tag.c_str());
        if (ImGui::InputText("タグ (Scene / Death)", tagBuf_, sizeof(tagBuf_))) {
            p.tag = tagBuf_;
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Scene")) p.tag = "Scene";
        ImGui::SameLine();
        if (ImGui::SmallButton("Death")) p.tag = "Death";

        ImGui::Separator();

        // フェード種別
        const char* typeLabels[] = {
            "SolidColor (単色フェード)",
            "Iris (円形アイリス)",
            "Wipe (リニアワイプ)",
            "ClockWipe (時計回りワイプ)",
            "BlockDissolve (ブロックディゾルブ)"
        };
        int typeIdx = static_cast<int>(p.type);
        if (ImGui::Combo("フェード種別", &typeIdx, typeLabels, static_cast<int>(FadeType::Count))) {
            p.type = static_cast<FadeType>(typeIdx);
        }

        // カラー
        ImGui::ColorEdit4("ベースカラー", p.color.data());
        if (p.type != FadeType::SolidColor) {
            ImGui::ColorEdit4("エッジ発光カラー (Alpha=0で無効)", p.edgeColor.data());
            ImGui::DragFloat("エッジ発光幅", &p.edgeWidth, 0.002f, 0.0f, 0.25f, "%.3f");
        }

        ImGui::Separator();
        ImGui::Text("タイミング設定");
        ImGui::DragFloat("閉じる時間 (FadeOut秒)", &p.fadeOutDuration, 0.01f, 0.0f, 5.0f, "%.2f");
        ImGui::DragFloat("暗転維持時間 (Hold秒)", &p.holdDuration, 0.01f, 0.0f, 3.0f, "%.2f");
        ImGui::DragFloat("開く時間 (FadeIn秒)", &p.fadeInDuration, 0.01f, 0.0f, 5.0f, "%.2f");
        ImGui::Checkbox("TimeScaleを無視する (実時間)", &p.useUnscaledTime);

        ImGui::Separator();
        ImGui::Text("イージング設定");

        auto drawEasingCombo = [](const char* comboLabel, EasingType& target) {
            int idx = static_cast<int>(target);
            if (ImGui::BeginCombo(comboLabel, Easing::GetName(target))) {
                for (int k = 0; k < static_cast<int>(EasingType::Count); ++k) {
                    EasingType eType = static_cast<EasingType>(k);
                    bool sel = (k == idx);
                    if (ImGui::Selectable(Easing::GetName(eType), sel)) {
                        target = eType;
                    }
                    if (sel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }
        };

        drawEasingCombo("FadeOut イージング", p.fadeOutEasing);
        drawEasingCombo("FadeIn イージング", p.fadeInEasing);

        float dotOut = fadeCtrl->IsFadingOut() ? fadeCtrl->GetNormalizedPhaseTime() : -1.0f;
        float dotIn = fadeCtrl->IsFadingIn() ? fadeCtrl->GetNormalizedPhaseTime() : -1.0f;
        DrawEasingCurveGraph("FadeOutカーブ", p.fadeOutEasing, 150.0f, 85.0f, IM_COL32(100, 200, 255, 255), dotOut);
        ImGui::SameLine();
        DrawEasingCurveGraph("FadeInカーブ", p.fadeInEasing, 150.0f, 85.0f, IM_COL32(120, 240, 150, 255), dotIn);

        if (p.type != FadeType::SolidColor) {
            ImGui::Separator();
            ImGui::Text("形状・固有パラメータ");
            ImGui::DragFloat("境界ぼかし幅 (Smoothness)", &p.smoothness, 0.002f, 0.001f, 0.3f, "%.3f");

            if (p.type == FadeType::Iris || p.type == FadeType::ClockWipe) {
                ImGui::DragFloat2("基準中心 (UV 0~1)", p.center.data(), 0.01f, 0.0f, 1.0f, "%.2f");
            }
            if (p.type == FadeType::Wipe || p.type == FadeType::ClockWipe) {
                ImGui::SliderFloat("角度 (度)", &p.angleDeg, -180.0f, 180.0f, "%.1f");
            }
            if (p.type == FadeType::BlockDissolve) {
                ImGui::DragFloat("ブロック分割数 (横)", &p.patternScale, 0.5f, 2.0f, 80.0f, "%.1f");
            }
        }
    } else {
        ImGui::TextDisabled("プリセットを選択するか、「＋ 追加」で作成してください。");
    }
    ImGui::EndChild();

    ImGui::End();
}
#endif

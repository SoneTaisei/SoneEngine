#include "FadePreset.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <nlohmann/json.hpp>

namespace {

constexpr const char* kPickModeNames[] = {
    "Sequential",
    "Random",
    "First",
};

const char* PickModeToString(FadePickMode mode) {
    int idx = static_cast<int>(mode);
    if (idx >= 0 && idx < static_cast<int>(std::size(kPickModeNames))) {
        return kPickModeNames[idx];
    }
    return kPickModeNames[0];
}

FadePickMode PickModeFromString(const std::string& str) {
    for (int i = 0; i < static_cast<int>(std::size(kPickModeNames)); ++i) {
        if (str == kPickModeNames[i]) {
            return static_cast<FadePickMode>(i);
        }
    }
    return FadePickMode::Sequential;
}

nlohmann::json PresetToJson(const FadePreset& p) {
    nlohmann::json j;
    j["name"] = p.name;
    j["tag"] = p.tag;
    j["type"] = FadePresetManager::GetFadeTypeName(p.type);
    j["color"] = { p.color[0], p.color[1], p.color[2], p.color[3] };
    j["edgeColor"] = { p.edgeColor[0], p.edgeColor[1], p.edgeColor[2], p.edgeColor[3] };
    j["fadeOutDuration"] = p.fadeOutDuration;
    j["holdDuration"] = p.holdDuration;
    j["fadeInDuration"] = p.fadeInDuration;
    j["fadeOutEasing"] = Easing::GetName(p.fadeOutEasing);
    j["fadeInEasing"] = Easing::GetName(p.fadeInEasing);
    j["smoothness"] = p.smoothness;
    j["center"] = { p.center[0], p.center[1] };
    j["angleDeg"] = p.angleDeg;
    j["patternScale"] = p.patternScale;
    j["edgeWidth"] = p.edgeWidth;
    j["useUnscaledTime"] = p.useUnscaledTime;
    return j;
}

FadePreset PresetFromJson(const nlohmann::json& j) {
    FadePreset p;
    if (j.contains("name") && j["name"].is_string()) p.name = j["name"].get<std::string>();
    if (j.contains("tag") && j["tag"].is_string()) p.tag = j["tag"].get<std::string>();
    if (j.contains("type") && j["type"].is_string()) p.type = FadePresetManager::FadeTypeFromName(j["type"].get<std::string>());

    if (j.contains("color") && j["color"].is_array() && j["color"].size() >= 4) {
        for (int i = 0; i < 4; ++i) p.color[i] = j["color"][i].get<float>();
    }
    if (j.contains("edgeColor") && j["edgeColor"].is_array() && j["edgeColor"].size() >= 4) {
        for (int i = 0; i < 4; ++i) p.edgeColor[i] = j["edgeColor"][i].get<float>();
    }

    if (j.contains("fadeOutDuration") && j["fadeOutDuration"].is_number()) p.fadeOutDuration = j["fadeOutDuration"].get<float>();
    if (j.contains("holdDuration") && j["holdDuration"].is_number()) p.holdDuration = j["holdDuration"].get<float>();
    if (j.contains("fadeInDuration") && j["fadeInDuration"].is_number()) p.fadeInDuration = j["fadeInDuration"].get<float>();

    if (j.contains("fadeOutEasing") && j["fadeOutEasing"].is_string()) p.fadeOutEasing = Easing::FromName(j["fadeOutEasing"].get<std::string>());
    if (j.contains("fadeInEasing") && j["fadeInEasing"].is_string()) p.fadeInEasing = Easing::FromName(j["fadeInEasing"].get<std::string>());

    if (j.contains("smoothness") && j["smoothness"].is_number()) p.smoothness = j["smoothness"].get<float>();
    if (j.contains("center") && j["center"].is_array() && j["center"].size() >= 2) {
        p.center[0] = j["center"][0].get<float>();
        p.center[1] = j["center"][1].get<float>();
    }
    if (j.contains("angleDeg") && j["angleDeg"].is_number()) p.angleDeg = j["angleDeg"].get<float>();
    if (j.contains("patternScale") && j["patternScale"].is_number()) p.patternScale = j["patternScale"].get<float>();
    if (j.contains("edgeWidth") && j["edgeWidth"].is_number()) p.edgeWidth = j["edgeWidth"].get<float>();
    if (j.contains("useUnscaledTime") && j["useUnscaledTime"].is_boolean()) p.useUnscaledTime = j["useUnscaledTime"].get<bool>();

    return p;
}

} // namespace

FadePresetManager* FadePresetManager::GetInstance() {
    static FadePresetManager instance;
    return &instance;
}

void FadePresetManager::Initialize(const std::string& filePath) {
    if (!filePath.empty()) {
        currentFilePath_ = filePath;
    }

    if (std::filesystem::exists(currentFilePath_)) {
        if (LoadFromFile(currentFilePath_) && !presets_.empty()) {
            return;
        }
    }

    CreateDefaultPresets();
    SaveToFile(currentFilePath_);
}

void FadePresetManager::CreateDefaultPresets() {
    presets_.clear();

    // 1. シーン遷移用: 標準黒フェード
    {
        FadePreset p;
        p.name = "DefaultBlack";
        p.tag = "Scene";
        p.type = FadeType::SolidColor;
        p.color = { 0.0f, 0.0f, 0.0f, 1.0f };
        p.fadeOutDuration = 0.4f;
        p.holdDuration = 0.05f;
        p.fadeInDuration = 0.4f;
        p.fadeOutEasing = EasingType::OutQuad;
        p.fadeInEasing = EasingType::InQuad;
        presets_.push_back(p);
    }

    // 2. シーン遷移用: ステージ開始アイリス
    {
        FadePreset p;
        p.name = "SceneIris";
        p.tag = "Scene";
        p.type = FadeType::Iris;
        p.color = { 0.02f, 0.02f, 0.05f, 1.0f };
        p.edgeColor = { 0.4f, 0.8f, 1.0f, 0.5f };
        p.fadeOutDuration = 0.45f;
        p.holdDuration = 0.08f;
        p.fadeInDuration = 0.5f;
        p.fadeOutEasing = EasingType::InOutCubic;
        p.fadeInEasing = EasingType::OutCubic;
        p.smoothness = 0.02f;
        p.edgeWidth = 0.02f;
        presets_.push_back(p);
    }

    // 3. 死亡演出用: アイリス（死亡位置へ閉じる）
    {
        FadePreset p;
        p.name = "DeathIris";
        p.tag = "Death";
        p.type = FadeType::Iris;
        p.color = { 0.0f, 0.0f, 0.0f, 1.0f };
        p.edgeColor = { 1.0f, 0.25f, 0.25f, 0.85f };
        p.fadeOutDuration = 0.35f;
        p.holdDuration = 0.08f;
        p.fadeInDuration = 0.35f;
        p.fadeOutEasing = EasingType::InCubic;
        p.fadeInEasing = EasingType::OutCubic;
        p.smoothness = 0.015f;
        p.edgeWidth = 0.025f;
        presets_.push_back(p);
    }

    // 4. 死亡演出用: 横ワイプ
    {
        FadePreset p;
        p.name = "DeathWipe";
        p.tag = "Death";
        p.type = FadeType::Wipe;
        p.color = { 0.05f, 0.0f, 0.05f, 1.0f };
        p.edgeColor = { 1.0f, 0.35f, 0.5f, 0.9f };
        p.fadeOutDuration = 0.30f;
        p.holdDuration = 0.06f;
        p.fadeInDuration = 0.30f;
        p.fadeOutEasing = EasingType::InOutQuad;
        p.fadeInEasing = EasingType::OutQuad;
        p.smoothness = 0.04f;
        p.angleDeg = 15.0f;
        p.edgeWidth = 0.04f;
        presets_.push_back(p);
    }

    // 5. 死亡演出用: クロックワイプ
    {
        FadePreset p;
        p.name = "DeathClock";
        p.tag = "Death";
        p.type = FadeType::ClockWipe;
        p.color = { 0.0f, 0.0f, 0.02f, 1.0f };
        p.edgeColor = { 1.0f, 0.6f, 0.2f, 0.8f };
        p.fadeOutDuration = 0.35f;
        p.holdDuration = 0.06f;
        p.fadeInDuration = 0.35f;
        p.fadeOutEasing = EasingType::InOutCubic;
        p.fadeInEasing = EasingType::OutCubic;
        p.smoothness = 0.015f;
        p.angleDeg = -90.0f;
        p.edgeWidth = 0.02f;
        presets_.push_back(p);
    }

    // 6. 死亡演出用: ブロックディゾルブ
    {
        FadePreset p;
        p.name = "DeathBlock";
        p.tag = "Death";
        p.type = FadeType::BlockDissolve;
        p.color = { 0.02f, 0.02f, 0.04f, 1.0f };
        p.edgeColor = { 0.9f, 0.2f, 0.4f, 0.9f };
        p.fadeOutDuration = 0.35f;
        p.holdDuration = 0.06f;
        p.fadeInDuration = 0.35f;
        p.fadeOutEasing = EasingType::OutQuad;
        p.fadeInEasing = EasingType::InQuad;
        p.smoothness = 0.02f;
        p.patternScale = 20.0f;
        p.edgeWidth = 0.05f;
        presets_.push_back(p);
    }
}

void FadePresetManager::ResetToDefaults() {
    CreateDefaultPresets();
    lastPickedIndices_.clear();
}

bool FadePresetManager::SaveToFile(const std::string& filePath) {
    std::string targetPath = filePath.empty() ? currentFilePath_ : filePath;
    if (targetPath.empty()) return false;

    std::filesystem::path p(targetPath);
    if (p.has_parent_path()) {
        std::filesystem::create_directories(p.parent_path());
    }

    nlohmann::json root;
    root["version"] = 1;
    root["scenePickMode"] = PickModeToString(scenePickMode_);
    root["deathPickMode"] = PickModeToString(deathPickMode_);
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& preset : presets_) {
        arr.push_back(PresetToJson(preset));
    }
    root["presets"] = arr;

    std::ofstream ofs(targetPath);
    if (!ofs.is_open()) {
        return false;
    }
    ofs << root.dump(4) << std::endl;
    currentFilePath_ = targetPath;
    return true;
}

bool FadePresetManager::LoadFromFile(const std::string& filePath) {
    std::string targetPath = filePath.empty() ? currentFilePath_ : filePath;
    if (targetPath.empty() || !std::filesystem::exists(targetPath)) {
        return false;
    }

    std::ifstream ifs(targetPath);
    if (!ifs.is_open()) {
        return false;
    }

    try {
        nlohmann::json root;
        ifs >> root;

        if (root.contains("scenePickMode") && root["scenePickMode"].is_string()) {
            scenePickMode_ = PickModeFromString(root["scenePickMode"].get<std::string>());
        }
        if (root.contains("deathPickMode") && root["deathPickMode"].is_string()) {
            deathPickMode_ = PickModeFromString(root["deathPickMode"].get<std::string>());
        }

        if (!root.contains("presets") || !root["presets"].is_array()) {
            return false;
        }

        std::vector<FadePreset> loaded;
        for (const auto& item : root["presets"]) {
            if (item.is_object()) {
                loaded.push_back(PresetFromJson(item));
            }
        }

        if (loaded.empty()) {
            return false;
        }

        presets_ = std::move(loaded);
        currentFilePath_ = targetPath;
        lastPickedIndices_.clear();
        return true;
    } catch (...) {
        return false;
    }
}

std::string FadePresetManager::MakeUniqueName(const std::string& baseName) const {
    if (!FindByName(baseName)) {
        return baseName;
    }
    int suffix = 1;
    while (true) {
        std::string candidate = baseName + "_" + std::to_string(suffix);
        if (!FindByName(candidate)) {
            return candidate;
        }
        ++suffix;
    }
}

void FadePresetManager::AddPreset(const FadePreset& preset) {
    FadePreset copy = preset;
    copy.name = MakeUniqueName(copy.name.empty() ? "NewFade" : copy.name);
    presets_.push_back(std::move(copy));
}

void FadePresetManager::DuplicatePreset(int index) {
    if (index < 0 || index >= static_cast<int>(presets_.size())) return;
    FadePreset copy = presets_[index];
    copy.name = MakeUniqueName(copy.name + "_Copy");
    presets_.insert(presets_.begin() + index + 1, std::move(copy));
}

bool FadePresetManager::RemovePreset(int index) {
    if (index < 0 || index >= static_cast<int>(presets_.size())) return false;
    presets_.erase(presets_.begin() + index);
    return true;
}

FadePreset* FadePresetManager::FindByName(const std::string& name) {
    for (auto& p : presets_) {
        if (p.name == name) return &p;
    }
    return nullptr;
}

const FadePreset* FadePresetManager::FindByName(const std::string& name) const {
    for (const auto& p : presets_) {
        if (p.name == name) return &p;
    }
    return nullptr;
}

std::vector<const FadePreset*> FadePresetManager::GetByTag(const std::string& tag) const {
    std::vector<const FadePreset*> result;
    for (const auto& p : presets_) {
        if (p.tag == tag) {
            result.push_back(&p);
        }
    }
    return result;
}

const FadePreset* FadePresetManager::PickByTag(const std::string& tag, FadePickMode mode) {
    std::vector<const FadePreset*> candidates = GetByTag(tag);
    if (candidates.empty()) {
        if (presets_.empty()) return nullptr;
        return &presets_.front();
    }

    int count = static_cast<int>(candidates.size());
    auto it = lastPickedIndices_.find(tag);
    if (it == lastPickedIndices_.end()) {
        it = lastPickedIndices_.emplace(tag, -1).first;
    }
    int& lastIdx = it->second;

    if (mode == FadePickMode::First || count == 1) {
        lastIdx = 0;
        return candidates[0];
    }

    if (mode == FadePickMode::Sequential) {
        lastIdx = (lastIdx + 1) % count;
        return candidates[lastIdx];
    }

    // Random: 直前と異なるインデックスを優先選択
    static std::mt19937 rng{ std::random_device{}() };
    std::uniform_int_distribution<int> dist(0, count - 1);
    int picked = dist(rng);
    if (picked == lastIdx) {
        picked = (picked + 1) % count;
    }
    lastIdx = picked;
    return candidates[picked];
}

const char* FadePresetManager::GetFadeTypeName(FadeType type) {
    static constexpr const char* kFadeTypeNames[] = {
        "SolidColor",
        "Iris",
        "Wipe",
        "ClockWipe",
        "BlockDissolve",
    };
    static_assert(std::size(kFadeTypeNames) == static_cast<size_t>(FadeType::Count));

    int idx = static_cast<int>(type);
    if (idx >= 0 && idx < static_cast<int>(std::size(kFadeTypeNames))) {
        return kFadeTypeNames[idx];
    }
    return kFadeTypeNames[0];
}

FadeType FadePresetManager::FadeTypeFromName(const std::string& name) {
    for (int i = 0; i < static_cast<int>(FadeType::Count); ++i) {
        FadeType type = static_cast<FadeType>(i);
        if (name == GetFadeTypeName(type)) {
            return type;
        }
    }
    return FadeType::SolidColor;
}

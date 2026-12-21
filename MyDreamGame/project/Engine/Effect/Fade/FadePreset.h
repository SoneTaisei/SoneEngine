#pragma once
#include <string>
#include <vector>
#include <array>
#include <unordered_map>
#include "Core/Utility/Easing.h"

/// <summary>
/// フェード演出の表現種別
/// </summary>
enum class FadeType {
    SolidColor = 0, // 単色フェード
    Iris,           // 円形アイリス
    Wipe,           // 角度指定リニアワイプ
    ClockWipe,      // 時計回りワイプ
    BlockDissolve,  // ブロックディゾルブ
    Count
};

/// <summary>
/// タグ指定でフェードを選ぶ際の選択モード
/// </summary>
enum class FadePickMode {
    Sequential = 0, // 順番にローテーション
    Random,         // ランダム（可能な限り連続重複を避ける）
    First           // 先頭のプリセットを固定で使用
};

/// <summary>
/// 1つのフェード演出プリセット設定
/// </summary>
struct FadePreset {
    std::string name = "DefaultBlack";
    std::string tag = "Scene"; // 用途タグ（例: "Scene", "Death"）

    FadeType type = FadeType::SolidColor;

    std::array<float, 4> color = { 0.0f, 0.0f, 0.0f, 1.0f };
    std::array<float, 4> edgeColor = { 1.0f, 0.4f, 0.2f, 0.0f };

    float fadeOutDuration = 0.4f;
    float holdDuration = 0.05f;
    float fadeInDuration = 0.4f;

    EasingType fadeOutEasing = EasingType::OutQuad;
    EasingType fadeInEasing = EasingType::InQuad;

    float smoothness = 0.03f;
    std::array<float, 2> center = { 0.5f, 0.5f };
    float angleDeg = 0.0f;
    float patternScale = 18.0f;
    float edgeWidth = 0.04f;

    bool useUnscaledTime = true; // true の場合 TimeScale の影響を受けない
};

/// <summary>
/// フェードプリセットの保存・読込・検索を行うシングルトン管理クラス
/// </summary>
class FadePresetManager {
public:
    static FadePresetManager* GetInstance();

    FadePresetManager(const FadePresetManager&) = delete;
    FadePresetManager& operator=(const FadePresetManager&) = delete;

    /// <summary>
    /// JSONファイルの読み込み（無ければデフォルトプリセットを生成・保存）
    /// </summary>
    void Initialize(const std::string& filePath = "resources/json/shared/Fade/fade_presets.json");

    bool SaveToFile(const std::string& filePath = "");
    bool LoadFromFile(const std::string& filePath = "");
    void ResetToDefaults();

    // プリセットCRUD
    void AddPreset(const FadePreset& preset);
    void DuplicatePreset(int index);
    bool RemovePreset(int index);

    FadePreset* FindByName(const std::string& name);
    const FadePreset* FindByName(const std::string& name) const;
    std::vector<const FadePreset*> GetByTag(const std::string& tag) const;

    /// <summary>
    /// 指定タグを持つプリセットを順番またはランダムで1つ取得する
    /// </summary>
    const FadePreset* PickByTag(const std::string& tag, FadePickMode mode = FadePickMode::Sequential);

    std::vector<FadePreset>& GetPresets() { return presets_; }
    const std::vector<FadePreset>& GetPresets() const { return presets_; }

    const std::string& GetCurrentFilePath() const { return currentFilePath_; }
    void SetCurrentFilePath(const std::string& path) { currentFilePath_ = path; }

    FadePickMode GetScenePickMode() const { return scenePickMode_; }
    void SetScenePickMode(FadePickMode mode) { scenePickMode_ = mode; }

    FadePickMode GetDeathPickMode() const { return deathPickMode_; }
    void SetDeathPickMode(FadePickMode mode) { deathPickMode_ = mode; }

    static const char* GetFadeTypeName(FadeType type);
    static FadeType FadeTypeFromName(const std::string& name);

private:
    FadePresetManager() = default;
    ~FadePresetManager() = default;

    void CreateDefaultPresets();
    std::string MakeUniqueName(const std::string& baseName) const;

    std::vector<FadePreset> presets_;
    std::string currentFilePath_ = "resources/json/shared/Fade/fade_presets.json";
    FadePickMode scenePickMode_ = FadePickMode::First;
    FadePickMode deathPickMode_ = FadePickMode::Sequential;

    // タグごとの前回選択インデックス（連続重複防止・ローテーション用）
    std::unordered_map<std::string, int> lastPickedIndices_;
};

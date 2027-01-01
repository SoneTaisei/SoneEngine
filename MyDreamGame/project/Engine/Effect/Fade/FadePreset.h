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
    // プリセット識別名
    std::string name = "DefaultBlack";
    // 用途タグ（例: "Scene", "Death"）
    std::string tag = "Scene";

    // 演出タイプ
    FadeType type = FadeType::SolidColor;

    // フェード本体カラー（RGBA 0.0〜1.0）
    std::array<float, 4> color = { 0.0f, 0.0f, 0.0f, 1.0f };
    // 境界エッジカラー（RGBA 0.0〜1.0）
    std::array<float, 4> edgeColor = { 1.0f, 0.4f, 0.2f, 0.0f };

    // フェードアウト所要時間（秒）
    float fadeOutDuration = 0.4f;
    // 暗転維持時間（秒）
    float holdDuration = 0.05f;
    // フェードイン所要時間（秒）
    float fadeInDuration = 0.4f;

    // フェードアウト時のイージング種別
    EasingType fadeOutEasing = EasingType::OutQuad;
    // フェードイン時のイージング種別
    EasingType fadeInEasing = EasingType::InQuad;

    // 境界のぼかし幅（正規化値）
    float smoothness = 0.03f;
    // アイリス等の中心位置（スクリーンUV座標 0.0〜1.0）
    std::array<float, 2> center = { 0.5f, 0.5f };
    // ワイプの回転角度（度数法）
    float angleDeg = 0.0f;
    // ディゾルブパターン等の分割スケール
    float patternScale = 18.0f;
    // 境界エッジの発光幅（正規化値）
    float edgeWidth = 0.04f;

    // true の場合 TimeScale の影響を受けずに進行する
    bool useUnscaledTime = true;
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

    /// <summary>
    /// 現在のプリセット一覧とピックモード設定をJSONファイルへ保存する
    /// </summary>
    bool SaveToFile(const std::string& filePath = "");

    /// <summary>
    /// JSONファイルからプリセット一覧とピックモード設定を読み込む
    /// </summary>
    bool LoadFromFile(const std::string& filePath = "");

    /// <summary>
    /// プリセット一覧を初期デフォルト構成へ戻す
    /// </summary>
    void ResetToDefaults();

    // --- プリセットCRUD ---
    /// <summary>
    /// 重複しない名前を付与してプリセットを追加する
    /// </summary>
    void AddPreset(const FadePreset& preset);

    /// <summary>
    /// 指定インデックスのプリセットを複製して追加する
    /// </summary>
    void DuplicatePreset(int index);

    /// <summary>
    /// 指定インデックスのプリセットを削除する
    /// </summary>
    bool RemovePreset(int index);

    /// <summary>
    /// 名前が一致するプリセットを検索する（見つからない場合はnullptr）
    /// </summary>
    FadePreset* FindByName(const std::string& name);

    /// <summary>
    /// 名前が一致するプリセットを検索する（const版、見つからない場合はnullptr）
    /// </summary>
    const FadePreset* FindByName(const std::string& name) const;

    /// <summary>
    /// 指定タグを持つ全プリセットへのポインタ一覧を取得する
    /// </summary>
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

    /// <summary>
    /// FadeType を表示用文字列へ変換する
    /// </summary>
    static const char* GetFadeTypeName(FadeType type);

    /// <summary>
    /// 文字列から FadeType へ変換する
    /// </summary>
    static FadeType FadeTypeFromName(const std::string& name);

private:
    FadePresetManager() = default;
    ~FadePresetManager() = default;

    void CreateDefaultPresets();
    std::string MakeUniqueName(const std::string& baseName) const;

    // 登録済みプリセット一覧
    std::vector<FadePreset> presets_;
    // 現在読み書き対象としているJSONファイルパス
    std::string currentFilePath_ = "resources/json/shared/Fade/fade_presets.json";
    // "Scene" タグ再生時の選択モード
    FadePickMode scenePickMode_ = FadePickMode::First;
    // "Death" タグ再生時の選択モード
    FadePickMode deathPickMode_ = FadePickMode::Sequential;

    // タグごとの前回選択インデックス（連続重複防止・ローテーション用）
    std::unordered_map<std::string, int> lastPickedIndices_;
};

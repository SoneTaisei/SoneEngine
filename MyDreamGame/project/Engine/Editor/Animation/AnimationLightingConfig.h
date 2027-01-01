#pragma once
#ifdef USE_IMGUI
#include "Core/Utility/Vector3.h"
#include "Core/Utility/Vector4.h"
#include "Core/Utility/TransformFunctions.h"
#include "Core/MathConstants.h"
#include <string>
#include <fstream>
#include <filesystem>
#include <cmath>
#include <iterator>
#include <nlohmann/json.hpp>

/// <summary>
/// アニメーションエディター専用のスタジオライティング設定
/// </summary>
struct AnimationLightingConfig {
    // --- モード切替 ---

    // ゲームシーン本番のライティングを使用するか（false: 専用スタジオライティング, true: ゲーム本番）
    bool useGameLighting = false;

    // --- 直感操作パラメータ ---

    // 全体の明るさスケール（0.2〜3.0）
    float brightness = 1.0f;
    // キーライトの水平回転角度（度、0〜360）
    float horizontalAngleDeg = 45.0f;
    // キーライトの仰角・高さ（度、10〜80）
    float elevationDeg = 45.0f;
    // 現在適用中のライティングプリセットインデックス
    int currentPresetIndex = 0;

    // --- 1. キーライト (Directional Light / 平行光源) ---

    // キーライトの有効フラグ
    bool enableKeyLight = true;
    // キーライトの色（RGBA）
    Vector4 keyLightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    // キーライトの照射方向（正規化ベクトル）
    Vector3 keyLightDirection = { 0.45f, -0.75f, 0.48f };
    // キーライトの輝度
    float keyLightIntensity = 1.2f;

    // --- 2. リムライト / フィルライト (Point Light / 点光源) ---

    // リムライトの有効フラグ
    bool enableRimLight = true;
    // リムライトの色（RGBA）
    Vector4 rimLightColor = { 0.85f, 0.92f, 1.0f, 1.0f };
    // リムライトのワールド座標
    Vector3 rimLightPos = { -2.0f, 3.5f, -3.0f };
    // リムライトの輝度
    float rimLightIntensity = 1.0f;
    // リムライトの届く最大距離
    float rimLightRadius = 15.0f;
    // リムライトの距離減衰率
    float rimLightDecay = 1.0f;

    // --- 3. 環境光 (Ambient Intensity) ---

    // 環境光の強さ（0.0〜1.0）
    float ambientIntensity = 0.55f;

    /// <summary>
    /// 水平角と仰角からキーライトの照射方向ベクトルを再計算する
    /// </summary>
    void RecalculateDirection() {
        float radH = horizontalAngleDeg * MathConstants::kDegToRad;
        float radE = elevationDeg * MathConstants::kDegToRad;
        float cosE = std::cos(radE);
        float sinE = std::sin(radE);

        // 球面座標から光の方向（光源からモデルへ向かうベクトル）を算出
        // 光源位置: (cosE * sinH, sinE, cosE * cosH) -> モデル(0,0,0)へ向かう向きは反転
        Vector3 dir = {
            -cosE * std::sin(radH),
            -sinE,
            -cosE * std::cos(radH)
        };
        keyLightDirection = TransformFunctions::Normalize(dir);
    }

    /// <summary>
    /// 指定したIDのスタジオライティングプリセットを適用する
    /// </summary>
    /// <param name="presetId">プリセットID（0: 標準, 1: 全体光, 2: クッキリ陰影, 3: 正面, 4: シルエット）</param>
    void ApplyPreset(int presetId) {
        /// <summary>
        /// プリセット1件分のライティングパラメータ定義
        /// </summary>
        struct LightingPreset {
            // キーライト有効フラグ
            bool enableKeyLight;
            // キーライト色（RGBA）
            Vector4 keyLightColor;
            // 水平回転角度（度）
            float horizontalAngleDeg;
            // 仰角（度）
            float elevationDeg;
            // キーライト輝度
            float keyLightIntensity;
            // リムライト有効フラグ
            bool enableRimLight;
            // リムライト色（RGBA）
            Vector4 rimLightColor;
            // リムライト座標
            Vector3 rimLightPos;
            // リムライト輝度
            float rimLightIntensity;
            // リムライト有効半径
            float rimLightRadius;
            // 環境光強度
            float ambientIntensity;
        };

        static constexpr LightingPreset kPresets[] = {
            // 0: [スタジオ標準] (自然な陰影と輪郭リムライト)
            { true, { 1.0f, 1.0f, 1.0f, 1.0f },  45.0f, 45.0f, 1.2f, true,  { 0.85f, 0.92f, 1.0f, 1.0f }, { -2.0f, 3.5f, -3.0f }, 1.0f, 15.0f, 0.55f },
            // 1: [明るい全体光] (全体が均一に明るく細部が見やすい)
            { true, { 1.0f, 1.0f, 1.0f, 1.0f },  30.0f, 50.0f, 1.5f, true,  { 0.9f,  0.95f, 1.0f, 1.0f }, {  0.0f, 4.0f, -2.5f }, 1.2f, 20.0f, 0.85f },
            // 2: [クッキリ陰影] (コントラスト強めでポーズ・凹凸強調)
            { true, { 1.0f, 1.0f, 1.0f, 1.0f },  75.0f, 30.0f, 1.6f, true,  { 0.8f,  0.88f, 1.0f, 1.0f }, { -3.0f, 2.5f, -3.0f }, 0.6f, 12.0f, 0.35f },
            // 3: [正面ライト] (正面から照らし影を最小限にする)
            { true, { 1.0f, 1.0f, 1.0f, 1.0f },   0.0f, 15.0f, 1.3f, false, { 0.0f,  0.0f,  0.0f, 0.0f }, {  0.0f, 0.0f,  0.0f }, 0.0f,  0.0f, 0.65f },
            // 4: [輪郭シルエット] (暗めの背景で輪郭エッジを強調)
            { true, { 0.7f, 0.7f, 0.75f, 1.0f }, 180.0f, 30.0f, 0.3f, true, { 0.6f,  0.85f, 1.0f, 1.0f }, {  0.0f, 3.5f, -4.0f }, 2.2f, 18.0f, 0.20f },
        };

        currentPresetIndex = presetId;
        if (presetId >= 0 && presetId < static_cast<int>(std::size(kPresets))) {
            const LightingPreset& p = kPresets[presetId];
            enableKeyLight = p.enableKeyLight;
            keyLightColor = p.keyLightColor;
            horizontalAngleDeg = p.horizontalAngleDeg;
            elevationDeg = p.elevationDeg;
            keyLightIntensity = p.keyLightIntensity;
            enableRimLight = p.enableRimLight;
            if (p.enableRimLight) {
                rimLightColor = p.rimLightColor;
                rimLightPos = p.rimLightPos;
                rimLightIntensity = p.rimLightIntensity;
                rimLightRadius = p.rimLightRadius;
            }
            ambientIntensity = p.ambientIntensity;
        }
        RecalculateDirection();
    }

    /// <summary>
    /// ライティング設定を初期値（標準プリセット）へリセットする
    /// </summary>
    void ResetToDefault() {
        useGameLighting = false;
        brightness = 1.0f;
        ApplyPreset(0);
    }

    /// <summary>
    /// ローカル保存先のJSONファイルパスを取得する
    /// </summary>
    static const char* GetLocalFilePath() {
        return "resources/json/local/animation_lighting.json";
    }

    /// <summary>
    /// JSONファイルからライティング設定を読み込む（旧shared設定の移行にも対応）
    /// </summary>
    /// <param name="filePath">読み込み元ファイルパス（空文字列時はローカル既定パスを使用）</param>
    /// <returns>読み込みに成功した場合はtrue</returns>
    bool LoadFromFile(const std::string& filePath = "") {
        std::string targetPath = filePath.empty() ? GetLocalFilePath() : filePath;
        
        // ローカル設定がない場合、旧sharedパスがあれば読み込んで移行
        if (!std::filesystem::exists(targetPath)) {
            std::string oldSharedPath = "resources/json/shared/Animation/animation_lighting.json";
            if (std::filesystem::exists(oldSharedPath)) {
                targetPath = oldSharedPath;
            } else {
                ResetToDefault();
                return false;
            }
        }

        std::ifstream ifs(targetPath);
        if (!ifs.is_open()) return false;

        try {
            nlohmann::json j;
            ifs >> j;

            if (j.contains("useGameLighting")) useGameLighting = j["useGameLighting"];
            if (j.contains("brightness")) brightness = j["brightness"];
            if (j.contains("horizontalAngleDeg")) horizontalAngleDeg = j["horizontalAngleDeg"];
            if (j.contains("elevationDeg")) elevationDeg = j["elevationDeg"];
            if (j.contains("currentPresetIndex")) currentPresetIndex = j["currentPresetIndex"];

            if (j.contains("enableKeyLight")) enableKeyLight = j["enableKeyLight"];
            if (j.contains("keyLightIntensity")) keyLightIntensity = j["keyLightIntensity"];
            if (j.contains("keyLightColor") && j["keyLightColor"].is_array() && j["keyLightColor"].size() >= 4) {
                keyLightColor = { j["keyLightColor"][0], j["keyLightColor"][1], j["keyLightColor"][2], j["keyLightColor"][3] };
            }
            if (j.contains("keyLightDirection") && j["keyLightDirection"].is_array() && j["keyLightDirection"].size() >= 3) {
                keyLightDirection = { j["keyLightDirection"][0], j["keyLightDirection"][1], j["keyLightDirection"][2] };
            } else {
                RecalculateDirection();
            }

            if (j.contains("enableRimLight")) enableRimLight = j["enableRimLight"];
            if (j.contains("rimLightIntensity")) rimLightIntensity = j["rimLightIntensity"];
            if (j.contains("rimLightRadius")) rimLightRadius = j["rimLightRadius"];
            if (j.contains("rimLightDecay")) rimLightDecay = j["rimLightDecay"];
            if (j.contains("rimLightColor") && j["rimLightColor"].is_array() && j["rimLightColor"].size() >= 4) {
                rimLightColor = { j["rimLightColor"][0], j["rimLightColor"][1], j["rimLightColor"][2], j["rimLightColor"][3] };
            }
            if (j.contains("rimLightPos") && j["rimLightPos"].is_array() && j["rimLightPos"].size() >= 3) {
                rimLightPos = { j["rimLightPos"][0], j["rimLightPos"][1], j["rimLightPos"][2] };
            }

            if (j.contains("ambientIntensity")) ambientIntensity = j["ambientIntensity"];

            // 旧ファイルからのロードだった場合、ローカルに保存し直す
            if (targetPath != GetLocalFilePath()) {
                SaveToFile();
                try { std::filesystem::remove(targetPath); } catch (...) {}
            }
            return true;
        } catch (...) {
            return false;
        }
    }

    /// <summary>
    /// 現在のライティング設定をJSONファイルへ保存する
    /// </summary>
    /// <param name="filePath">保存先ファイルパス（空文字列時はローカル既定パスを使用）</param>
    /// <returns>保存に成功した場合はtrue</returns>
    bool SaveToFile(const std::string& filePath = "") const {
        std::string targetPath = filePath.empty() ? GetLocalFilePath() : filePath;
        try {
            std::filesystem::path p(targetPath);
            if (p.has_parent_path() && !std::filesystem::exists(p.parent_path())) {
                std::filesystem::create_directories(p.parent_path());
            }

            nlohmann::json j;
            j["useGameLighting"] = useGameLighting;
            j["brightness"] = brightness;
            j["horizontalAngleDeg"] = horizontalAngleDeg;
            j["elevationDeg"] = elevationDeg;
            j["currentPresetIndex"] = currentPresetIndex;

            j["enableKeyLight"] = enableKeyLight;
            j["keyLightIntensity"] = keyLightIntensity;
            j["keyLightColor"] = { keyLightColor.x, keyLightColor.y, keyLightColor.z, keyLightColor.w };
            j["keyLightDirection"] = { keyLightDirection.x, keyLightDirection.y, keyLightDirection.z };

            j["enableRimLight"] = enableRimLight;
            j["rimLightIntensity"] = rimLightIntensity;
            j["rimLightRadius"] = rimLightRadius;
            j["rimLightDecay"] = rimLightDecay;
            j["rimLightColor"] = { rimLightColor.x, rimLightColor.y, rimLightColor.z, rimLightColor.w };
            j["rimLightPos"] = { rimLightPos.x, rimLightPos.y, rimLightPos.z };

            j["ambientIntensity"] = ambientIntensity;

            std::ofstream ofs(targetPath);
            if (!ofs.is_open()) return false;
            ofs << j.dump(4);
            return true;
        } catch (...) {
            return false;
        }
    }
};
#endif // USE_IMGUI

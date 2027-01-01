#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <fstream>
#include <nlohmann/json.hpp>
#include "Core/Utility/UtilityFunctions.h"
#include "Core/Utility/BlendMode.h"

/// <summary>
/// パーティクルの描画形状タイプ
/// </summary>
enum class GPUParticleRenderType {
    Sprite = 0, // 板ポリゴン（スプライト）
    Mesh   = 1  // 3Dモデルメッシュ
};

/// <summary>
/// ビルボード化の方式
/// </summary>
enum class GPUParticleBillboardType {
    None            = 0, // ビルボードなし（3D回転に従う、瓦礫や破片用）
    AllAxis         = 1, // 全方向カメラ追従（標準的な光や煙用）
    YAxis           = 2, // Y軸固定ビルボード（火柱や草木用）
    VelocityStretch = 3  // 進行方向ストレッチ（火花、雨、レーザー用）
};

/// <summary>
/// パーティクルの発生形状
/// </summary>
enum class GPUParticleSpawnShape {
    Point  = 0, // 点
    Sphere = 1, // 球
    Box    = 2, // 直方体
    Cone   = 3, // 円錐
    Ring   = 4  // リング
};

/// <summary>
/// 射出方向の決定モード
/// </summary>
enum class GPUParticleVelocityMode {
    RandomSpread = 0, // ランダム散開
    Radial2D     = 1  // 指定平面上の等角度・固定放射
};

/// <summary>
/// 均等放射の基準平面
/// </summary>
enum class GPUParticleRadialPlane {
    XY = 0, // XY平面（画面正面向け）
    XZ = 1, // XZ平面（水平向け）
    YZ = 2  // YZ平面（側面向け）
};

/// <summary>
/// 指定時刻に一括発生させるバースト設定
/// </summary>
struct GPUParticleBurst {
    // 発火タイミング（秒）
    float time = 0.0f;
    // 1回の発生個数
    uint32_t count = 10;
};

/// <summary>
/// 寿命グラデーション用のカラーキー
/// </summary>
struct GPUParticleColorKey {
    // 正規化寿命時間（0.0〜1.0）
    float time = 0.0f;
    // キー位置の色（RGBA 0.0〜1.0）
    Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
};

/// <summary>
/// 寿命サイズ変化用のサイズキー
/// </summary>
struct GPUParticleSizeKey {
    // 正規化寿命時間（0.0〜1.0）
    float time = 0.0f;
    // キー位置のスケール倍率
    float size = 1.0f;
};

/// <summary>
/// 単一エミッターの各種設定データ
/// </summary>
struct GPUParticleEmitterData {
    // エミッター識別名
    std::string name = "New Emitter";
    // エミッターの有効/無効フラグ
    bool enabled = true;
    // ソロ再生フラグ（いずれかがtrueなら該当エミッターのみ更新・描画）
    bool solo = false;
    // ミュートフラグ（true時は描画をスキップ）
    bool mute = false;

    // --- レンダラー設定 ---
    // 描画形状タイプ（スプライト/メッシュ）
    GPUParticleRenderType renderType = GPUParticleRenderType::Sprite;
    // メッシュ描画時に使用するOBJモデルパス
    std::string modelPath = "resources/Object/Original/sphere/sphere.obj";
    // 使用テクスチャのファイルパス
    std::string texturePath = "resources/Sprite/School/circle.png";
    // ビルボード方式
    GPUParticleBillboardType billboardType = GPUParticleBillboardType::AllAxis;
    // ブレンドモード
    BlendMode blendMode = BlendMode::kBlendModeAdd;
    // 頂点シェーダーのファイルパス
    std::string vsPath = "resources/shaders/Particle.VS.hlsl";
    // ピクセルシェーダーのファイルパス
    std::string psPath = "resources/shaders/Particle.PS.hlsl";

    // --- 基本設定 ---
    // 同時生存可能な最大パーティクル数
    uint32_t maxParticles = 500;
    // エミッター稼働時間（秒）
    float duration = 2.0f;
    // 発火遅延時間（秒）
    float startDelay = 0.0f;
    // ループ再生フラグ
    bool isLoop = true;

    // --- 発生レート & バースト ---
    // 1秒あたりの発生数（個/秒）
    float spawnRate = 50.0f;
    // バースト発生タイミングの配列
    std::vector<GPUParticleBurst> bursts;

    // --- 発生形状 ---
    // 発生形状タイプ
    GPUParticleSpawnShape shape = GPUParticleSpawnShape::Point;
    // 球・リング発生時の半径（ワールド単位）
    float shapeRadius = 1.0f;
    // 直方体発生時の各軸サイズ（ワールド単位）
    Vector3 shapeBoxSize = { 1.0f, 1.0f, 1.0f };
    // 円錐発生時の開き角度（度数法）
    float shapeConeAngle = 30.0f;
    // 円錐発生時の底面半径（ワールド単位）
    float shapeConeRadius = 0.5f;

    // --- 寿命 ---
    // パーティクル寿命の最小値（秒）
    float lifetimeMin = 1.0f;
    // パーティクル寿命の最大値（秒）
    float lifetimeMax = 2.0f;

    // --- 速度・運動 ---
    // 射出方向の決定モード
    GPUParticleVelocityMode velocityMode = GPUParticleVelocityMode::RandomSpread;
    // 均等放射時の基準平面
    GPUParticleRadialPlane radialPlane = GPUParticleRadialPlane::XY;
    // 均等放射の分割数（0以下でバースト数に自動追従）
    int radialCount = 8;
    // 均等放射の開始角度オフセット（度数法）
    float radialAngleOffset = 0.0f;
    // 初速の最小値（単位/秒）
    float initialSpeedMin = 1.0f;
    // 初速の最大値（単位/秒）
    float initialSpeedMax = 3.0f;
    // 射出の基準方向ベクトル
    Vector3 initialVelocityDir = { 0.0f, 1.0f, 0.0f };
    // 基準方向からの散開角度（度数法）
    float velocitySpread = 45.0f;
    // Y軸方向の重力加速度（単位/秒^2）
    float gravity = -9.8f;
    // 空気抵抗による減衰係数
    float drag = 0.0f;

    // --- 公転・軌道回転 ---
    // 中心周りの公転角速度（度/秒）
    float orbitalSpeed = 0.0f;
    // 公転の回転軸ベクトル
    Vector3 orbitAxis = { 0.0f, 1.0f, 0.0f };

    // --- 回転 ---
    // 初期回転角の最小値（ラジアン）
    Vector3 initialRotateMin = { 0.0f, 0.0f, 0.0f };
    // 初期回転角の最大値（ラジアン）
    Vector3 initialRotateMax = { 0.0f, 0.0f, 0.0f };
    // 回転角速度の最小値（ラジアン/秒）
    Vector3 rotateSpeedMin = { 0.0f, 0.0f, 0.0f };
    // 回転角速度の最大値（ラジアン/秒）
    Vector3 rotateSpeedMax = { 0.0f, 0.0f, 0.0f };

    // --- サイズ ---
    // 初期スケールの最小値
    Vector3 initialScaleMin = { 0.5f, 0.5f, 0.5f };
    // 初期スケールの最大値
    Vector3 initialScaleMax = { 0.5f, 0.5f, 0.5f };
    // 寿命終了時のサイズ倍率（0で消滅）
    float endScaleFactor = 0.0f;
    // VelocityStretch時の速度に応じた引き伸ばし係数
    float stretchFactor = 0.1f;

    // --- カラー & アルファ ---
    // 発生時の初期色（RGBA 0.0〜1.0）
    Vector4 startColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    // 寿命終了時の色（RGBA 0.0〜1.0）
    Vector4 endColor = { 1.0f, 1.0f, 1.0f, 0.0f };
    // グラデーションキーによる色補間を使うか
    bool useColorGradient = false;
    // 寿命グラデーションのカラーキー配列
    std::vector<GPUParticleColorKey> colorKeys;
};

/// <summary>
/// 複数のエミッターを束ねる複合パーティクルシステム全体の設定データ
/// </summary>
struct GPUParticleSystemData {
    // システム識別名
    std::string systemName = "CompositeParticle";
    // システム全体の再生時間（秒）
    float duration = 3.0f;
    // システム全体のループ再生フラグ
    bool isLoop = true;
    // 所属するエミッター設定の配列
    std::vector<GPUParticleEmitterData> emitters;
};

// --- JSONシリアライズ / デシリアライズ実装 ---

inline void to_json(nlohmann::json& j, const GPUParticleBurst& b) {
    j = nlohmann::json{ {"time", b.time}, {"count", b.count} };
}

inline void from_json(const nlohmann::json& j, GPUParticleBurst& b) {
    if (j.contains("time")) b.time = j.at("time").get<float>();
    if (j.contains("count")) b.count = j.at("count").get<uint32_t>();
}

inline void to_json(nlohmann::json& j, const GPUParticleColorKey& k) {
    j = nlohmann::json{
        {"time", k.time},
        {"color", {k.color.x, k.color.y, k.color.z, k.color.w}}
    };
}

inline void from_json(const nlohmann::json& j, GPUParticleColorKey& k) {
    if (j.contains("time")) k.time = j.at("time").get<float>();
    if (j.contains("color") && j["color"].is_array() && j["color"].size() >= 4) {
        k.color = { j["color"][0], j["color"][1], j["color"][2], j["color"][3] };
    }
}

inline void to_json(nlohmann::json& j, const GPUParticleEmitterData& e) {
    j = nlohmann::json{
        {"name", e.name},
        {"enabled", e.enabled},
        {"renderType", static_cast<int>(e.renderType)},
        {"modelPath", e.modelPath},
        {"texturePath", e.texturePath},
        {"billboardType", static_cast<int>(e.billboardType)},
        {"blendMode", static_cast<int>(e.blendMode)},
        {"vsPath", e.vsPath},
        {"psPath", e.psPath},
        {"maxParticles", e.maxParticles},
        {"duration", e.duration},
        {"startDelay", e.startDelay},
        {"isLoop", e.isLoop},
        {"spawnRate", e.spawnRate},
        {"bursts", e.bursts},
        {"shape", static_cast<int>(e.shape)},
        {"shapeRadius", e.shapeRadius},
        {"shapeBoxSize", {e.shapeBoxSize.x, e.shapeBoxSize.y, e.shapeBoxSize.z}},
        {"shapeConeAngle", e.shapeConeAngle},
        {"shapeConeRadius", e.shapeConeRadius},
        {"lifetimeMin", e.lifetimeMin},
        {"lifetimeMax", e.lifetimeMax},
        {"initialSpeedMin", e.initialSpeedMin},
        {"initialSpeedMax", e.initialSpeedMax},
        {"velocityMode", static_cast<int>(e.velocityMode)},
        {"radialPlane", static_cast<int>(e.radialPlane)},
        {"radialCount", e.radialCount},
        {"radialAngleOffset", e.radialAngleOffset},
        {"initialVelocityDir", {e.initialVelocityDir.x, e.initialVelocityDir.y, e.initialVelocityDir.z}},
        {"velocitySpread", e.velocitySpread},
        {"gravity", e.gravity},
        {"drag", e.drag},
        {"orbitalSpeed", e.orbitalSpeed},
        {"orbitAxis", {e.orbitAxis.x, e.orbitAxis.y, e.orbitAxis.z}},
        {"initialRotateMin", {e.initialRotateMin.x, e.initialRotateMin.y, e.initialRotateMin.z}},
        {"initialRotateMax", {e.initialRotateMax.x, e.initialRotateMax.y, e.initialRotateMax.z}},
        {"rotateSpeedMin", {e.rotateSpeedMin.x, e.rotateSpeedMin.y, e.rotateSpeedMin.z}},
        {"rotateSpeedMax", {e.rotateSpeedMax.x, e.rotateSpeedMax.y, e.rotateSpeedMax.z}},
        {"initialScaleMin", {e.initialScaleMin.x, e.initialScaleMin.y, e.initialScaleMin.z}},
        {"initialScaleMax", {e.initialScaleMax.x, e.initialScaleMax.y, e.initialScaleMax.z}},
        {"endScaleFactor", e.endScaleFactor},
        {"stretchFactor", e.stretchFactor},
        {"startColor", {e.startColor.x, e.startColor.y, e.startColor.z, e.startColor.w}},
        {"endColor", {e.endColor.x, e.endColor.y, e.endColor.z, e.endColor.w}},
        {"useColorGradient", e.useColorGradient},
        {"colorKeys", e.colorKeys}
    };
}

inline void from_json(const nlohmann::json& j, GPUParticleEmitterData& e) {
    if (j.contains("name")) e.name = j.at("name").get<std::string>();
    if (j.contains("enabled")) e.enabled = j.at("enabled").get<bool>();
    if (j.contains("renderType")) e.renderType = static_cast<GPUParticleRenderType>(j.at("renderType").get<int>());
    if (j.contains("modelPath")) {
        e.modelPath = j.at("modelPath").get<std::string>();
        if (e.modelPath.find("resources/Object/School/sphere") != std::string::npos) {
            e.modelPath = "resources/Object/Original/sphere/sphere.obj";
        } else if (e.modelPath.find("resources/Object/School/cube") != std::string::npos) {
            e.modelPath = "resources/Object/Original/cube/cube.obj";
        }
    }
    if (j.contains("texturePath")) e.texturePath = j.at("texturePath").get<std::string>();
    if (j.contains("billboardType")) e.billboardType = static_cast<GPUParticleBillboardType>(j.at("billboardType").get<int>());
    if (j.contains("blendMode")) e.blendMode = static_cast<BlendMode>(j.at("blendMode").get<int>());
    if (j.contains("vsPath")) e.vsPath = j.at("vsPath").get<std::string>();
    if (j.contains("psPath")) e.psPath = j.at("psPath").get<std::string>();
    if (j.contains("maxParticles")) e.maxParticles = j.at("maxParticles").get<uint32_t>();
    if (j.contains("duration")) e.duration = j.at("duration").get<float>();
    if (j.contains("startDelay")) e.startDelay = j.at("startDelay").get<float>();
    if (j.contains("isLoop")) e.isLoop = j.at("isLoop").get<bool>();
    if (j.contains("spawnRate")) e.spawnRate = j.at("spawnRate").get<float>();
    if (j.contains("bursts")) e.bursts = j.at("bursts").get<std::vector<GPUParticleBurst>>();
    if (j.contains("shape")) e.shape = static_cast<GPUParticleSpawnShape>(j.at("shape").get<int>());
    if (j.contains("shapeRadius")) e.shapeRadius = j.at("shapeRadius").get<float>();
    if (j.contains("shapeBoxSize") && j["shapeBoxSize"].size() >= 3) {
        e.shapeBoxSize = { j["shapeBoxSize"][0], j["shapeBoxSize"][1], j["shapeBoxSize"][2] };
    }
    if (j.contains("shapeConeAngle")) e.shapeConeAngle = j.at("shapeConeAngle").get<float>();
    if (j.contains("shapeConeRadius")) e.shapeConeRadius = j.at("shapeConeRadius").get<float>();
    if (j.contains("lifetimeMin")) e.lifetimeMin = j.at("lifetimeMin").get<float>();
    if (j.contains("lifetimeMax")) e.lifetimeMax = j.at("lifetimeMax").get<float>();
    if (j.contains("initialSpeedMin")) e.initialSpeedMin = j.at("initialSpeedMin").get<float>();
    if (j.contains("initialSpeedMax")) e.initialSpeedMax = j.at("initialSpeedMax").get<float>();
    if (j.contains("velocityMode")) e.velocityMode = static_cast<GPUParticleVelocityMode>(j.at("velocityMode").get<int>());
    if (j.contains("radialPlane")) e.radialPlane = static_cast<GPUParticleRadialPlane>(j.at("radialPlane").get<int>());
    if (j.contains("radialCount")) e.radialCount = j.at("radialCount").get<int>();
    if (j.contains("radialAngleOffset")) e.radialAngleOffset = j.at("radialAngleOffset").get<float>();
    if (j.contains("initialVelocityDir") && j["initialVelocityDir"].size() >= 3) {
        e.initialVelocityDir = { j["initialVelocityDir"][0], j["initialVelocityDir"][1], j["initialVelocityDir"][2] };
    }
    if (j.contains("velocitySpread")) e.velocitySpread = j.at("velocitySpread").get<float>();
    if (j.contains("gravity")) e.gravity = j.at("gravity").get<float>();
    if (j.contains("drag")) e.drag = j.at("drag").get<float>();
    if (j.contains("orbitalSpeed")) e.orbitalSpeed = j.at("orbitalSpeed").get<float>();
    if (j.contains("orbitAxis") && j["orbitAxis"].is_array() && j["orbitAxis"].size() >= 3) {
        e.orbitAxis = { j["orbitAxis"][0], j["orbitAxis"][1], j["orbitAxis"][2] };
    }
    if (j.contains("initialRotateMin") && j["initialRotateMin"].size() >= 3) {
        e.initialRotateMin = { j["initialRotateMin"][0], j["initialRotateMin"][1], j["initialRotateMin"][2] };
    }
    if (j.contains("initialRotateMax") && j["initialRotateMax"].size() >= 3) {
        e.initialRotateMax = { j["initialRotateMax"][0], j["initialRotateMax"][1], j["initialRotateMax"][2] };
    }
    if (j.contains("rotateSpeedMin") && j["rotateSpeedMin"].size() >= 3) {
        e.rotateSpeedMin = { j["rotateSpeedMin"][0], j["rotateSpeedMin"][1], j["rotateSpeedMin"][2] };
    }
    if (j.contains("rotateSpeedMax") && j["rotateSpeedMax"].size() >= 3) {
        e.rotateSpeedMax = { j["rotateSpeedMax"][0], j["rotateSpeedMax"][1], j["rotateSpeedMax"][2] };
    }
    if (j.contains("initialScaleMin") && j["initialScaleMin"].size() >= 3) {
        e.initialScaleMin = { j["initialScaleMin"][0], j["initialScaleMin"][1], j["initialScaleMin"][2] };
    }
    if (j.contains("initialScaleMax") && j["initialScaleMax"].size() >= 3) {
        e.initialScaleMax = { j["initialScaleMax"][0], j["initialScaleMax"][1], j["initialScaleMax"][2] };
    }
    if (j.contains("endScaleFactor")) e.endScaleFactor = j.at("endScaleFactor").get<float>();
    if (j.contains("stretchFactor")) e.stretchFactor = j.at("stretchFactor").get<float>();
    if (j.contains("startColor") && j["startColor"].size() >= 4) {
        e.startColor = { j["startColor"][0], j["startColor"][1], j["startColor"][2], j["startColor"][3] };
    }
    if (j.contains("endColor") && j["endColor"].size() >= 4) {
        e.endColor = { j["endColor"][0], j["endColor"][1], j["endColor"][2], j["endColor"][3] };
    }
    if (j.contains("useColorGradient")) e.useColorGradient = j.at("useColorGradient").get<bool>();
    if (j.contains("colorKeys")) e.colorKeys = j.at("colorKeys").get<std::vector<GPUParticleColorKey>>();
}

inline void to_json(nlohmann::json& j, const GPUParticleSystemData& s) {
    j = nlohmann::json{
        {"systemName", s.systemName},
        {"duration", s.duration},
        {"isLoop", s.isLoop},
        {"emitters", s.emitters}
    };
}

inline void from_json(const nlohmann::json& j, GPUParticleSystemData& s) {
    if (j.contains("systemName")) s.systemName = j.at("systemName").get<std::string>();
    if (j.contains("duration")) s.duration = j.at("duration").get<float>();
    if (j.contains("isLoop")) s.isLoop = j.at("isLoop").get<bool>();
    if (j.contains("emitters")) s.emitters = j.at("emitters").get<std::vector<GPUParticleEmitterData>>();
}

/// <summary>
/// パーティクルシステム設定をJSONファイルへ保存する
/// </summary>
inline bool SaveParticleSystemToJson(const GPUParticleSystemData& data, const std::string& filePath) {
    try {
        nlohmann::json j = data;
        std::ofstream file(filePath);
        if (!file.is_open()) return false;
        file << j.dump(4);
        return true;
    } catch (...) {
        return false;
    }
}

/// <summary>
/// JSONファイルからパーティクルシステム設定を読み込む
/// </summary>
inline bool LoadParticleSystemFromJson(GPUParticleSystemData& outData, const std::string& filePath) {
    try {
        std::ifstream file(filePath);
        if (!file.is_open()) return false;
        nlohmann::json j;
        file >> j;
        outData = j.get<GPUParticleSystemData>();
        return true;
    } catch (...) {
        return false;
    }
}

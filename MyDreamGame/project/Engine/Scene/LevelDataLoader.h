#pragma once
#include <string>
#include <vector>
#include <memory>
#include <d3d12.h>
#include <nlohmann/json.hpp>
#include "Core/Utility/Vector3.h"
#include "GameObject/Object3D.h"
#include "Resource/Model/ModelCommon.h"

// --- レベルデータ構造体 ---
namespace LevelDataStructs {

/// <summary>
/// レベルデータ内の配置オブジェクト用トランスフォーム情報
/// </summary>
struct TransformData {
    // ワールド座標位置
    Vector3 translation = { 0.0f, 0.0f, 0.0f };
    // 回転角（度数法 / deg）
    Vector3 rotation = { 0.0f, 0.0f, 0.0f };
    // 拡大率
    Vector3 scaling = { 1.0f, 1.0f, 1.0f };
};

/// <summary>
/// レベルデータ内のコライダー設定情報
/// </summary>
struct ColliderData {
    // コライダー形状種別（"BOX" など）
    std::string type = "BOX";
    // ローカル中心オフセット
    Vector3 center = { 0.0f, 0.0f, 0.0f };
    // コライダーサイズ
    Vector3 size = { 1.0f, 1.0f, 1.0f };
};

/// <summary>
/// レベルデータ内の1オブジェクトを表す階層構造データ
/// </summary>
struct ObjectData {
    // オブジェクト種別（"MESH", "LIGHT", "CAMERA" など）
    std::string type;
    // オブジェクト名
    std::string name;
    // トランスフォーム情報
    TransformData transform;
    // モデルのファイル名（カスタムプロパティ file_name）
    std::string fileName;

    // 配置をスキップする無効化フラグ（カスタムプロパティ 無効オプション）
    bool disabled = false;

    // コライダー情報を持つか
    bool hasCollider = false;
    // コライダー設定情報
    ColliderData collider;

    // 子要素オブジェクト配列（ツリー構造）
    std::vector<ObjectData> children;
};

/// <summary>
/// 自キャラのスポーン地点データ
/// </summary>
struct PlayerSpawnData {
    // 出現位置（ワールド座標）
    Vector3 translation = { 0.0f, 0.0f, 0.0f };
    // 初期回転角（deg）
    Vector3 rotation = { 0.0f, 0.0f, 0.0f };
};

/// <summary>
/// 敵キャラクターのスポーン地点データ
/// </summary>
struct EnemySpawnData {
    // 使用するモデルのファイル名
    std::string fileName;
    // 出現位置（ワールド座標）
    Vector3 translation = { 0.0f, 0.0f, 0.0f };
    // 初期回転角（deg）
    Vector3 rotation = { 0.0f, 0.0f, 0.0f };
};

/// <summary>
/// 読み込まれた1シーン分のレベルデータ全体
/// </summary>
struct LevelData {
    // シーン識別名
    std::string name = "scene";
    // ルート階層の配置オブジェクト配列
    std::vector<ObjectData> objects;
    // 自キャラ出現データ配列
    std::vector<PlayerSpawnData> players;
    // 敵出現データ配列
    std::vector<EnemySpawnData> enemies;
};

} // namespace LevelDataStructs

// --- レベルデータローダークラス ---

/// <summary>
/// Blender等から出力されたレベルデータ（.json / .scene）を読み込み、Object3D群を生成するクラス
/// </summary>
class LevelDataLoader {
public:
    LevelDataLoader() = default;
    ~LevelDataLoader() = default;

    /// <summary>
    /// 拡張子に応じてレベルデータファイル（.json または .scene）を読み込む
    /// </summary>
    /// <param name="filePath">レベルデータファイルのパス</param>
    /// <returns>読み込み成功時 true</returns>
    bool LoadFile(const std::string& filePath);

    /// <summary>
    /// JSON形式のレベルデータを読み込む
    /// </summary>
    /// <param name="filePath">JSONファイルのパス</param>
    /// <returns>読み込み成功時 true</returns>
    bool LoadJSON(const std::string& filePath);

    /// <summary>
    /// テキスト形式（.scene）のレベルデータを読み込む
    /// </summary>
    /// <param name="filePath">.sceneファイルのパス</param>
    /// <returns>読み込み成功時 true</returns>
    bool LoadSceneText(const std::string& filePath);

    /// <summary>
    /// 読み込んだLevelDataからObject3Dインスタンス群を生成する
    /// </summary>
    /// <param name="device">DirectX12デバイス（非所有）</param>
    /// <param name="modelCommon">ModelCommonへのポインタ（非所有）</param>
    /// <param name="baseDirectoryPath">モデルが格納されているベースディレクトリ</param>
    /// <returns>生成されたObject3Dのunique_ptrリスト</returns>
    std::vector<std::unique_ptr<Object3D>> CreateObjects(
        ID3D12Device* device,
        ModelCommon* modelCommon,
        const std::string& baseDirectoryPath = "resources/");

    const LevelDataStructs::LevelData& GetLevelData() const { return levelData_; }

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiでレベルデータの読み込み状態と階層構造を表示する
    /// </summary>
    void DisplayImGui(ID3D12Device* device, ModelCommon* modelCommon, std::vector<std::unique_ptr<Object3D>>& outObjects);
#endif // USE_IMGUI

private:
    // JSONオブジェクトを再帰的にパースしObjectDataへ変換する
    void ParseObjectRecursive(const nlohmann::json& objectJson, LevelDataStructs::ObjectData& outObjectData);

    // ObjectDataの階層を再帰的に走査してObject3Dを生成する
    void CreateObjectRecursive(
        const LevelDataStructs::ObjectData& objectData,
        ID3D12Device* device,
        ModelCommon* modelCommon,
        const std::string& baseDirectoryPath,
        std::vector<std::unique_ptr<Object3D>>& outObjects);

private:
    // 読み込んだレベルデータ本体
    LevelDataStructs::LevelData levelData_;
    // 最後に読み込みを試行したファイルパス
    std::string loadedFilePath_;
    // レベルデータの読み込みが正常に完了しているか
    bool isLoaded_ = false;
};

#pragma once
#include <string>
#include "Core/Utility/Structs.h"
#include <nlohmann/json.hpp>
#include <memory>
#include <d3d12.h>

class BaseMapObject;
class MapChip2D;
class Primitive;

/// <summary>
/// 2Dマップ上に自由座標で配置される動的ギミックオブジェクト（ブロック）のラッパークラス
/// </summary>
class MapObject2D {
public:
    MapObject2D() = default;
    ~MapObject2D() = default;

    // --- ゲッター ---
    const std::string& GetName() const { return name_; }
    const std::string& GetType() const { return type_; }
    const Vector3& GetPosition() const { return position_; }
    const Vector3& GetScale() const { return scale_; }
    const nlohmann::json& GetProperties() const { return properties_; }
    std::shared_ptr<BaseMapObject> GetBlockLogic() const { return blockLogic_; }

    // --- セッター ---
    void SetName(const std::string& name) { name_ = name; }
    void SetType(const std::string& type) { type_ = type; }
    void SetPosition(const Vector3& position) { position_ = position; }
    void SetScale(const Vector3& scale) { scale_ = scale; }
    void SetProperties(const nlohmann::json& properties) { properties_ = properties; }

    /// <summary>
    /// ImGui上に名前・種別・座標・JSONプロパティの編集UIを描画する
    /// </summary>
    void DisplayImGui();
    
    /// <summary>
    /// 現在の type_ に応じたデフォルトプロパティを properties_ に設定する
    /// </summary>
    void SetupDefaultProperties();

    /// <summary>
    /// type_ に基づいて内部ブロックロジックを生成し初期化する
    /// </summary>
    /// <param name="map">所属する2Dマップチップ管理（非所有）</param>
    /// <param name="device">D3D12デバイス（非所有）</param>
    /// <param name="boxPrimitive">描画用の箱プリミティブ（非所有）</param>
    void InitializeLogic(MapChip2D* map, ID3D12Device* device, Primitive* boxPrimitive);

    /// <summary>
    /// Transformを内部ブロックロジックへ同期して更新する
    /// </summary>
    void Update();

    /// <summary>
    /// 内部ブロックロジックを描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// JSONデータからオブジェクト設定を読み込む
    /// </summary>
    void LoadFromJson(const nlohmann::json& j);

    /// <summary>
    /// 現在のオブジェクト設定をJSONデータへシリアライズする
    /// </summary>
    nlohmann::json SaveToJson() const;

private:
    // オブジェクト識別名
    std::string name_ = "New Object";
    // ブロック種別名（BlockFactory登録キー）
    std::string type_ = "JumpBlock";
    
    // 自由配置用のワールド座標
    Vector3 position_ = {0.0f, 0.0f, 0.0f};
    // 自由配置用のワールドスケール
    Vector3 scale_ = {1.0f, 1.0f, 1.0f};
    
    // ブロック固有のJSONパラメータ
    nlohmann::json properties_ = nlohmann::json::object();

    // 内部で保持する実際のブロックロジックインスタンス
    std::shared_ptr<BaseMapObject> blockLogic_;
};

#pragma once
#include <string>
#include <memory>
#include <d3d12.h>
#include <nlohmann/json.hpp>
#include "Core/Utility/Vector2.h"
#include "Core/Utility/Vector3.h"
#include "Core/Utility/Vector4.h"
#include "GameObject/Object3D.h"

class Model;

/// <summary>
/// 3Dモデル配置エディタでシーン上に配置される個別の3Dオブジェクトを表すクラス
/// </summary>
class PlacedObject3D {
public:
    PlacedObject3D();
    PlacedObject3D(const std::string& name, const std::string& modelDirectory, const std::string& modelFileName);
    ~PlacedObject3D() = default;

    /// <summary>
    /// モデルを取得してObject3Dおよび初期パラメータを構築する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有、nullptr不可）</param>
    /// <returns>モデル取得と初期化に成功した場合はtrue</returns>
    bool Initialize(ID3D12Device* device);

    /// <summary>
    /// トランスフォーム・UV変換・テクスチャ状態を内部のObject3Dへ同期して更新する
    /// </summary>
    void Update();

    /// <summary>
    /// 内部のObject3Dを描画する
    /// </summary>
    void Draw();

    // --- ゲッター・セッター ---
    uint64_t GetId() const { return id_; }
    void SetId(uint64_t id) { id_ = id; }

    const std::string& GetName() const { return name_; }
    void SetName(const std::string& name);

    const std::string& GetModelDirectory() const { return modelDirectory_; }
    const std::string& GetModelFileName() const { return modelFileName_; }

    /// <summary>
    /// 使用する3Dモデルを差し替えてObject3Dを再初期化する
    /// </summary>
    /// <param name="modelDirectory">モデルディレクトリの相対パス</param>
    /// <param name="modelFileName">モデルファイル名</param>
    /// <param name="device">D3D12デバイス（非所有、nullptr可）</param>
    void SetModel(const std::string& modelDirectory, const std::string& modelFileName, ID3D12Device* device);

    const std::string& GetTexturePath() const { return texturePath_; }

    /// <summary>
    /// 上書き使用するテクスチャを設定する（空文字の場合はモデルの既定テクスチャ）
    /// </summary>
    void SetTexture(const std::string& texturePath);

    Vector3 GetTranslation() const;
    /// <summary>
    /// 回転角をラジアン単位で取得する
    /// </summary>
    Vector3 GetRotation() const;
    /// <summary>
    /// 回転角を度数法（deg）で取得する
    /// </summary>
    Vector3 GetRotationDegrees() const;
    Vector3 GetScale() const;

    void SetTranslation(const Vector3& translation);
    /// <summary>
    /// 回転角をラジアン単位で設定する
    /// </summary>
    void SetRotation(const Vector3& rotation);
    /// <summary>
    /// 回転角を度数法（deg）で設定する
    /// </summary>
    void SetRotationDegrees(const Vector3& rotationDeg);
    void SetScale(const Vector3& scale);

    Vector4 GetColor() const;
    void SetColor(const Vector4& color);

    bool IsDoubleSided() const { return isDoubleSided_; }
    void SetDoubleSided(bool doubleSided);

    Vector2 GetUVTranslation() const { return uvTranslation_; }
    void SetUVTranslation(const Vector2& uvTranslation) { uvTranslation_ = uvTranslation; }

    Vector2 GetUVScale() const { return uvScale_; }
    void SetUVScale(const Vector2& uvScale) { uvScale_ = uvScale; }

    float GetUVRotation() const { return uvRotation_; }
    void SetUVRotation(float uvRotation) { uvRotation_ = uvRotation; }
    /// <summary>
    /// UV回転角を度数法（deg）で取得する
    /// </summary>
    float GetUVRotationDegrees() const;
    /// <summary>
    /// UV回転角を度数法（deg）で設定する
    /// </summary>
    void SetUVRotationDegrees(float uvRotationDeg);

    Vector2 GetUVPivot() const { return uvPivot_; }
    void SetUVPivot(const Vector2& uvPivot) { uvPivot_ = uvPivot; }

    Object3D* GetObject3D() { return object3D_.get(); }
    const Object3D* GetObject3D() const { return object3D_.get(); }

    /// <summary>
    /// レイキャストピッキング用のワールド空間AABBを算出する
    /// </summary>
    /// <param name="outMin">AABB最小座標（ワールド座標）の出力先</param>
    /// <param name="outMax">AABB最大座標（ワールド座標）の出力先</param>
    void GetWorldBounds(Vector3& outMin, Vector3& outMax) const;

    /// <summary>
    /// ワールド空間のレイとの交差判定を行う
    /// </summary>
    /// <param name="rayOrigin">レイの始点（ワールド座標）</param>
    /// <param name="rayDir">レイの方向ベクトル（ワールド空間）</param>
    /// <param name="outT">交差時のレイ開始点からの距離パラメータ出力先</param>
    /// <returns>レイがオブジェクトに交差した場合はtrue</returns>
    bool IntersectRay(const Vector3& rayOrigin, const Vector3& rayDir, float& outT) const;

    // --- JSONシリアライズ ---

    /// <summary>
    /// 配置オブジェクトの全パラメータをJSONオブジェクトへ変換する
    /// </summary>
    nlohmann::json ToJson() const;

    /// <summary>
    /// JSONオブジェクトからパラメータを読み込み、オブジェクトを初期化する
    /// </summary>
    /// <param name="j">読み込み元のJSONオブジェクト</param>
    /// <param name="device">D3D12デバイス（非所有、nullptr不可）</param>
    /// <returns>読み込みと初期化に成功した場合はtrue</returns>
    bool FromJson(const nlohmann::json& j, ID3D12Device* device);

private:
    // オブジェクトを一意に識別する連番ID
    uint64_t id_ = 0;
    // エディタ・ヒエラルキー表示用のオブジェクト名
    std::string name_ = "PlacedModel";
    // モデルのディレクトリ相対パス
    std::string modelDirectory_ = "";
    // モデルファイル名
    std::string modelFileName_ = "";
    // 上書き適用するテクスチャのパス（空文字時はモデル既定）
    std::string texturePath_ = "";
    // 両面カリング無効（両面描画）フラグ
    bool isDoubleSided_ = false;

    // UV平行移動オフセット（UV空間）
    Vector2 uvTranslation_ = { 0.0f, 0.0f };
    // UVスケール倍率
    Vector2 uvScale_ = { 1.0f, 1.0f };
    // UV回転角（ラジアン）
    float uvRotation_ = 0.0f;
    // UVスケール・回転の中心ピボット（既定は中心 0.5, 0.5）
    Vector2 uvPivot_ = { 0.5f, 0.5f };

    // ワールド座標
    Vector3 translation_ = { 0.0f, 0.0f, 0.0f };
    // オイラー角回転（ラジアン）
    Vector3 rotation_ = { 0.0f, 0.0f, 0.0f };
    // 各軸のスケール倍率
    Vector3 scale_ = { 1.0f, 1.0f, 1.0f };
    // オブジェクトの乗算カラー（RGBA）
    Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };

    // 実際の描画を行う3Dオブジェクト本体
    std::unique_ptr<Object3D> object3D_;
    // 参照している共有モデルリソース（非所有、未設定時はnullptr）
    Model* model_ = nullptr;
};

#pragma once
#include "Core/Utility/Structs.h"
#include <d3d12.h>
#include <numbers>
#include <string>
#include <vector>
#include <wrl.h>

/// <summary>
/// エンジン標準の基本プリミティブ形状種別
/// </summary>
enum class PrimitiveType {
    Plane,    // 平面
    Box,      // 立方体・直方体
    Sphere,   // 球体
    Circle,   // 円盤
    Ring,     // リング（円環）
    Cylinder, // 円柱
    Cone,     // 円錐
    Torus,    // トーラス（ドーナツ状）
    Triangle, // 三角形
    Star      // 星形
};

/// <summary>
/// 手続き生成される基本図形メッシュの基底クラス
/// </summary>
class Primitive {
public:
    virtual ~Primitive() = default;

    /// <summary>
    /// 派生クラスごとに頂点・インデックス配列（modelData）を生成する純粋仮想関数
    /// </summary>
    virtual void GenerateModelData() = 0;

    /// <summary>
    /// 形状データを生成し、DirectX12の頂点/インデックスバッファを作成する
    /// </summary>
    /// <param name="device">DirectX12デバイス（非所有、nullptr不可）</param>
    virtual void Initialize(ID3D12Device *device);

    /// <summary>
    /// 頂点/インデックスバッファをバインドしてプリミティブを描画する
    /// </summary>
    void Draw();

    const ModelData &GetModelData() const { return modelData; }

protected:
    /// <summary>
    /// 生成済みの頂点・インデックスデータからGPUバッファを構築する
    /// </summary>
    /// <param name="device">DirectX12デバイス（非所有、nullptr不可）</param>
    void CreateBuffers(ID3D12Device *device);

    // 派生クラスの頂点生成（GenerateModelData）用アクセサ
    ModelData &GetModelDataRef() { return modelData; }

private:
    // 生成された頂点・インデックスデータ
    ModelData modelData;
    // 頂点バッファのGPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    // 頂点バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    // インデックスバッファのGPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    // インデックスバッファビュー
    D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
};

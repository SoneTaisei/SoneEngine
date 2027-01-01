#pragma once
#include "ModelCommon.h" // Commonをインクルード
#include "Core/Utility/Utilityfunctions.h"
#include <string>
#include <wrl.h>

/// <summary>
/// 3Dモデルの頂点・インデックスバッファおよびテクスチャを管理し描画を行うクラス
/// </summary>
class Model {
public:
    Model() = default;
    ~Model();

    /// <summary>
    /// モデルファイル（OBJ/glTF等）を読み込み、テクスチャとGPUバッファを初期化する
    /// </summary>
    /// <param name="modelCommon">モデル共通管理オブジェクト（非所有）</param>
    /// <param name="directoryPath">モデルファイルが格納されているディレクトリパス</param>
    /// <param name="filename">モデルファイル名</param>
    void Initialize(ModelCommon *modelCommon, const std::string &directoryPath, const std::string &filename);

    /// <summary>
    /// プログラム生成の球体メッシュでモデルを初期化する
    /// </summary>
    /// <param name="modelCommon">モデル共通管理オブジェクト（非所有）</param>
    void InitializeSphere(ModelCommon *modelCommon);

    /// <summary>
    /// モデルの頂点/インデックスバッファをバインドして描画コマンドを発行する
    /// </summary>
    /// <param name="weightBufferView">スキニング用のウェイト・ジョイント番号バッファビュー（非スキニング時はnullptr）</param>
    /// <param name="overrideTexture">上書き使用するテクスチャのSRVハンドル（ptr==0時はモデル固有または白1x1テクスチャを使用）</param>
    void Draw(const D3D12_VERTEX_BUFFER_VIEW* weightBufferView = nullptr, D3D12_GPU_DESCRIPTOR_HANDLE overrideTexture = {});

    void SetTextureHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle) { textureHandle_ = handle; }

    // --- ゲッター ---
    const ModelData& GetModelData() const { return modelData_; }
    ModelCommon* GetModelCommon() const { return modelCommon_; }
    const D3D12_VERTEX_BUFFER_VIEW& GetVertexBufferView() const { return vertexBufferView_; }
    const D3D12_INDEX_BUFFER_VIEW& GetIndexBufferView() const { return indexBufferView_; }
    UINT GetIndexCount() const { return static_cast<UINT>(modelData_.indices.size()); }


private:
    // 頂点・インデックスのGPUバッファを生成する内部ヘルパー
    void CreateBuffers();

private:
    // モデル共通リソース管理クラスへの非所有ポインタ（未初期化時はnullptr）
    ModelCommon *modelCommon_ = nullptr;

    // モデル固有マテリアルから読み込んだテクスチャのGPUディスクリプタハンドル
    D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};

    // 読み込んだモデルの頂点・インデックス・マテリアル・ノードデータ
    ModelData modelData_;
    // 頂点バッファのGPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    // 頂点バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    // インデックスバッファのGPUリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    // インデックスバッファビュー
    D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
};
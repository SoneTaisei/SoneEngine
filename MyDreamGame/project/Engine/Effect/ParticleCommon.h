#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <vector>
#include <string>
#include <list>
#include "Core/Utility/Utilityfunctions.h"
#include "Core/Utility/BlendMode.h"

#include <map>
#include <dxcapi.h>

class ParticleManager;

/// <summary>
/// パーティクル描画用の共通頂点データ構造体
/// </summary>
struct ParticleVertexData {
    // ローカル頂点座標（同次座標）
    Vector4 position;
    // テクスチャUV座標
    Vector2 texcoord;
    // 頂点法線ベクトル
    Vector3 normal;
};

/// <summary>
/// パイプラインステートのキャッシュ検索用キー
/// </summary>
struct ParticlePipelineKey {
    // 頂点シェーダーのファイルパス
    std::string vsPath;
    // ピクセルシェーダーのファイルパス
    std::string psPath;
    // ブレンドモード
    BlendMode blendMode;

    bool operator<(const ParticlePipelineKey& other) const {
        if (vsPath != other.vsPath) return vsPath < other.vsPath;
        if (psPath != other.psPath) return psPath < other.psPath;
        return blendMode < other.blendMode;
    }
};

/// <summary>
/// パーティクル描画に必要な共通リソース（PSO、ルートシグネチャ、板ポリゴン頂点、WVP定数）を管理するクラス
/// </summary>
class ParticleCommon {
public:
    static ParticleCommon* GetInstance() { return sInstance_; }
    ParticleCommon() = default;
    ~ParticleCommon();

    /// <summary>
    /// ルートシグネチャ・デフォルトPSO・共通板ポリゴンメッシュ・WVP定数バッファを初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    void Initialize(ID3D12Device *device);

    /// <summary>
    /// コマンドリストへ共通のルートシグネチャ・PSO・WVP定数を設定する描画前準備
    /// </summary>
    void PreDraw();

    void SetViewProjection(const Matrix4x4 &viewProjection) {
        viewProjection_ = viewProjection;
    }

    /// <summary>
    /// 登録されている全パーティクルを描画する
    /// </summary>
    void DrawAll();

    // --- リスト管理 ---
    /// <summary>
    /// 管理リストに ParticleManager を登録する（ポインタ非所有）
    /// </summary>
    void AddParticle(ParticleManager *ParticleManager);

    /// <summary>
    /// 管理リストから ParticleManager を解除する
    /// </summary>
    void RemoveParticle(ParticleManager *ParticleManager);
    void ClearAll() { particles_.clear(); }

    /// <summary>
    /// デフォルトシェーダーと指定ブレンドモードのPSOをコマンドリストへ設定する
    /// </summary>
    void SetBlendMode(BlendMode blendMode);

    /// <summary>
    /// シェーダーパスとブレンドモードを指定してPSOをコマンドリストへ設定する
    /// </summary>
    void SetPipelineState(const std::string& vsPath, const std::string& psPath, BlendMode blendMode);

    /// <summary>
    /// PSOおよびシェーダーキャッシュを破棄して再コンパイルを行う
    /// </summary>
    void ReloadShaders();

    /// <summary>
    /// 指定条件に対応するパイプラインステートを取得する（未生成ならコンパイルして作成）
    /// </summary>
    ID3D12PipelineState* GetOrCreatePipelineState(const std::string& vsPath, const std::string& psPath, BlendMode blendMode);

    // --- ゲッター / セッター ---
    ID3D12Device *GetDevice() const { return device_; }
    ID3D12GraphicsCommandList *GetCommandList() const { return commandList_; }
    const D3D12_VERTEX_BUFFER_VIEW &GetVertexBufferView() const { return vertexBufferView_; }
    const Microsoft::WRL::ComPtr<ID3D12RootSignature> &GetRootSignature() const { return rootSignature_; }
    UINT GetVertexCount() const { return static_cast<UINT>(vertices_.size()); }
    void SetCamera(const Matrix4x4 &cameraMatrix) {
        cameraMatrix_ = cameraMatrix;
    }
    const Matrix4x4 &GetCameraMatrix() const {
        return cameraMatrix_;
    }

    /// <summary>
    /// 指定したビュー射影行列を用いて登録済みの全 ParticleManager を描画する
    /// </summary>
    void DrawAll(const Matrix4x4 &viewProjection);

private:
    void CreateRootSignature();
    void CreatePipelineState();
    void CreateMesh(); // 共通の板ポリゴン生成

    Microsoft::WRL::ComPtr<IDxcBlob> CompileShaderInternal(const std::string& filePath, const wchar_t* profile);
    Microsoft::WRL::ComPtr<ID3D12PipelineState> CreateSinglePipelineState(
        IDxcBlob* vsBlob, IDxcBlob* psBlob, BlendMode blendMode);

private:
    // D3D12デバイス（非所有、未初期化時はnullptr）
    ID3D12Device *device_ = nullptr;
    // PreDraw()で取得した現在のグラフィックスコマンドリスト（非所有、フレーム内有効）
    ID3D12GraphicsCommandList *commandList_ = nullptr;

    // パーティクル共通ルートシグネチャ
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;

    // DXCコンパイラ用ユーティリティ
    Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
    // DXCシェーダーコンパイラ
    Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;
    // DXCインクルードハンドラ
    Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;

    // カスタムシェーダー・ブレンドモード別のPSOキャッシュ
    std::map<ParticlePipelineKey, Microsoft::WRL::ComPtr<ID3D12PipelineState>> psoCache_;
    // パスごとのコンパイル済みシェーダーバイナリキャッシュ
    std::map<std::string, Microsoft::WRL::ComPtr<IDxcBlob>> shaderBlobCache_;

    // デフォルトシェーダー用のブレンドモード別PSO配列
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStates_[kCountOfBlendMode];

    // 登録されている ParticleManager のリスト（各要素は非所有）
    std::list<ParticleManager *> particles_;

    // PreDraw時に定数バッファへ書き込むビュー射影行列
    Matrix4x4 viewProjection_;

    // ビュー射影行列用定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> wvpResource_;
    // ビュー射影行列バッファへのマップ済みポインタ
    Matrix4x4 *wvpData_ = nullptr;

    // 共通の板ポリゴン頂点配列
    std::vector<ParticleVertexData> vertices_;
    // 板ポリゴン用頂点バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    // 板ポリゴン用頂点バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

    // ビルボード計算用カメラワールド行列
    Matrix4x4 cameraMatrix_ = TransformFunctions::MakeIdentity4x4();

    // シングルトンインスタンスへのポインタ（Initialize時に登録、非所有）
    static ParticleCommon* sInstance_;
};
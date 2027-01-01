#pragma once
#include"Core/Utility/Structs.h"
#include "Animation.h"
#include "Core/StringUtils.h"
#include "Resource/Primitive/MeshGenerator.h"
#include "Resource/Texture/TextureLoader.h"
#include "Core/Utility/ShaderCompiler.h"
#include "Core/Utility/DxResourceUtils.h"
#include "Resource/Model/ModelLoader.h"

/// <summary>
/// デバッグ出力およびログファイルへメッセージを書き出す
/// </summary>
void Log(const std::string &message);

/// <summary>
/// UTF-8文字列をワイド文字列（std::wstring）に変換する
/// </summary>
std::wstring ConvertString(const std::string &str);

/// <summary>
/// ワイド文字列をUTF-8文字列（std::string）に変換する
/// </summary>
std::string ConvertString(const std::wstring &str);

/// <summary>
/// HLSLシェーダーファイルをコンパイルし、バイナリBlobを取得する
/// </summary>
/// <param name="filePath">コンパイル対象のHLSLファイルパス</param>
/// <param name="profile">シェーダープロファイル（例: L"vs_6_0", L"ps_6_0"）</param>
/// <param name="dxcUtils">DXCユーティリティ（nullptr時はアサート停止）</param>
/// <param name="dxcCompiler">DXCコンパイラ（nullptr時はアサート停止）</param>
/// <param name="includeHandler">インクルードハンドラ</param>
/// <returns>コンパイル済みのバイナリBlob（失敗時はアサート停止）</returns>
IDxcBlob *CompileShader(
    const std::wstring &filePath,
    const wchar_t *profile,
    IDxcUtils *dxcUtils,
    IDxcCompiler3 *dxcCompiler,
    IDxcIncludeHandler *includeHandler);

/// <summary>
/// 定数バッファや頂点バッファ用のDirectX12リソースを作成する
/// </summary>
/// <param name="device">DirectX12デバイス</param>
/// <param name="sizeInBytes">バッファのサイズ（バイト単位）</param>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(Microsoft::WRL::ComPtr<ID3D12Device> device, size_t sizeInBytes);

/// <summary>
/// DirectX12のディスクリプタヒープを作成する
/// </summary>
Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(
	Microsoft::WRL::ComPtr<ID3D12Device> device, D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);

/// <summary>
/// 画像ファイルを読み込み、ミップマップ付きテクスチャデータを返す
/// </summary>
/// <param name="filePath">テクスチャファイルのパス</param>
/// <returns>読み込まれた画像データ（存在しない場合は1x1白テクスチャ）</returns>
DirectX::ScratchImage LoadTexture(const std::string &filePath);

/// <summary>
/// メタデータからDirectX12のテクスチャリソースを作成する
/// </summary>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(Microsoft::WRL::ComPtr<ID3D12Device> device, const DirectX::TexMetadata &metadata);

/// <summary>
/// テクスチャデータを中間バッファ経由でGPUリソースへ転送する
/// </summary>
/// <returns>転送完了まで保持が必要な中間バッファリソース（戻り値破棄厳禁）</returns>
[[nodiscard]]
Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData(Microsoft::WRL::ComPtr<ID3D12Resource> texture, const DirectX::ScratchImage &mipImages, Microsoft::WRL::ComPtr<ID3D12Device> device, Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList);

/// <summary>
/// 深度ステンシル用のテクスチャリソースを作成する
/// </summary>
/// <param name="device">DirectX12デバイス</param>
/// <param name="width">横幅解像度（px）</param>
/// <param name="height">縦幅解像度（px）</param>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthStencilTextureResource(Microsoft::WRL::ComPtr<ID3D12Device> device, int32_t width, int32_t height);

/// <summary>
/// ディスクリプタヒープから指定インデックスのCPUディスクリプタハンドルを取得する
/// </summary>
D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap, uint32_t descriptorSize, uint32_t index);

/// <summary>
/// ディスクリプタヒープから指定インデックスのGPUディスクリプタハンドルを取得する
/// </summary>
D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptorHeap, uint32_t descriptorSize, uint32_t index);

/// <summary>
/// 球体メッシュの頂点データとインデックスデータを生成する
/// </summary>
/// <param name="vertices">生成された頂点を格納するバッファ</param>
/// <param name="indices">生成されたインデックスを格納するバッファ</param>
/// <param name="radius">球の半径</param>
/// <param name="latDiv">緯度方向の分割数</param>
/// <param name="lonDiv">経度方向の分割数</param>
void CreateSphereMesh(std::vector<VertexData> &vertices, std::vector<uint32_t> &indices, float radius, int latDiv, int lonDiv);

/// <summary>
/// OBJ等の3Dモデルファイルを読み込む
/// </summary>
/// <param name="directoryPath">モデルファイルのあるディレクトリパス</param>
/// <param name="filename">モデルファイル名</param>
/// <returns>読み込まれたモデルデータ</returns>
ModelData LoadModelFile(const std::string &directoryPath, const std::string &filename);

/// <summary>
/// オフスクリーン描画用のレンダーターゲットテクスチャリソースを作成する
/// </summary>
/// <param name="device">DirectX12デバイス</param>
/// <param name="width">テクスチャの幅（px）</param>
/// <param name="height">テクスチャの高さ（px）</param>
/// <param name="format">ピクセルフォーマット</param>
/// <param name="clearColor">クリアカラー（RGBA）</param>
/// <param name="initialState">生成時のリソースステート</param>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateRenderTextureResource(
    Microsoft::WRL::ComPtr<ID3D12Device> device,
    uint32_t width,
    uint32_t height,
    DXGI_FORMAT format,
    const Vector4 &clearColor,
    D3D12_RESOURCE_STATES initialState = D3D12_RESOURCE_STATE_RENDER_TARGET);

/// <summary>
/// スカイボックス用の立方体メッシュの頂点・インデックスデータを生成する
/// </summary>
void CreateBoxMesh(std::vector<SkyboxVertexData> &vertices, std::vector<uint32_t> &indices);

#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include <vector>
#include "../externals/DirectXTex/DirectXTex.h"


/// <summary>
/// テクスチャの読み込み・GPUリソース・SRVを一元管理するシングルトンクラス
/// </summary>
class TextureManager {
public:
    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    static TextureManager *GetInstance();

    /// <summary>
    /// テクスチャマネージャーを初期化する
    /// </summary>
    /// <param name="device">DirectX12デバイス</param>
    void Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device);

    /// <summary>
    /// 保持しているテクスチャリソースとデバイス参照を解放する
    /// </summary>
    void Finalize();

    /// <summary>
    /// DDSテクスチャを読み込み、テクスチャハンドルを返す（非DDSパスは.ddsへ解決、見つからない場合は白1x1へフォールバック）
    /// </summary>
    /// <param name="filePath">テクスチャファイルのパス（または"white"等のキー）</param>
    /// <returns>登録済みテクスチャのハンドル（配列インデックス）</returns>
    uint32_t Load(const std::string &filePath);

    /// <summary>
    /// 画像パスを対応するDDSパスに解決する（例: .png -> .dds）
    /// </summary>
    /// <param name="filePath">元の画像ファイルパス</param>
    /// <returns>正規化・解決されたファイルパス</returns>
    static std::string ResolveDdsPath(const std::string &filePath);

    /// <summary>
    /// 指定したハンドルのGPUディスクリプタハンドルを取得する
    /// </summary>
    /// <param name="textureHandle">Loadで取得したテクスチャハンドル</param>
    /// <returns>SRVのGPUディスクリプタハンドル</returns>
    D3D12_GPU_DESCRIPTOR_HANDLE GetGpuHandle(uint32_t textureHandle) const;

    // 読み込み済みテクスチャの総数を取得
    size_t GetTextureCount() const { return textures_.size(); }

    /// <summary>
    /// 指定したハンドルのリソース情報（幅・高さ・フォーマット等）を取得する
    /// </summary>
    /// <param name="textureHandle">Loadで取得したテクスチャハンドル</param>
    /// <returns>DirectX12リソース記述子</returns>
    const D3D12_RESOURCE_DESC GetResourceDesc(uint32_t textureHandle) const;

    /// <summary>
    /// 指定したハンドルのSRV GPUディスクリプタハンドルを取得する
    /// </summary>
    /// <param name="textureHandle">Loadで取得したテクスチャハンドル</param>
    /// <returns>SRVのGPUディスクリプタハンドル</returns>
      D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(uint32_t textureHandle) {
        return textures_[textureHandle].srvHandleGPU;
    }

private:
    TextureManager() = default;
    ~TextureManager() = default;
    TextureManager(const TextureManager &) = delete;
    const TextureManager &operator=(const TextureManager &) = delete;

    /// <summary>
    /// テクスチャ1枚分のGPUリソースおよびSRV情報を保持する構造体
    /// </summary>
    struct TextureData {
        // GPU上のテクスチャリソース本体
        Microsoft::WRL::ComPtr<ID3D12Resource> resource;
        // GPUへのデータアップロード用中間リソース
        Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource;
        // SRVのCPUディスクリプタハンドル
        D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
        // SRVのGPUディスクリプタハンドル
        D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
        // 読み込み識別用の解決済みファイルパス
        std::string filePath;
    };

    // DirectX12デバイス
    Microsoft::WRL::ComPtr<ID3D12Device> device_;

    // 読み込み済みテクスチャデータ配列（インデックスがテクスチャハンドルに対応）
    std::vector<TextureData> textures_;
};
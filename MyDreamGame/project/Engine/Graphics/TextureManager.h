#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include <vector>
#include "../externals/DirectXTex/DirectXTex.h"


class TextureManager {
public:
    // シングルトンインスタンスを取得
    static TextureManager *GetInstance();

    // 初期化処理
    void Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device);

    // 終了処理
    void Finalize();

    // テクスチャ読み込み (DDSのみ対応、非DDS拡張子は.ddsへ解決)
    uint32_t Load(const std::string &filePath);

    // 画像パスをDDSパスに解決する (例: .png -> .dds)
    static std::string ResolveDdsPath(const std::string &filePath);

    // 指定したハンドルのGPUディスクリプタハンドルを取得
    D3D12_GPU_DESCRIPTOR_HANDLE GetGpuHandle(uint32_t textureHandle) const;

    // テクスチャの総数を取得
    size_t GetTextureCount() const { return textures_.size(); }

    // 指定したハンドルのリソース情報（幅・高さなど）を取得
    const D3D12_RESOURCE_DESC GetResourceDesc(uint32_t textureHandle) const;

      D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(uint32_t textureHandle) {
        // ※textures_ はTextureManagerが持っているテクスチャデータの配列(またはmap)です
        return textures_[textureHandle].srvHandleGPU;
    }

private:
    // コンストラクタ、デストラクタなどをprivateにする（シングルトン）
    TextureManager() = default;
    ~TextureManager() = default;
    TextureManager(const TextureManager &) = delete;
    const TextureManager &operator=(const TextureManager &) = delete;

    // テクスチャ1枚分の情報を持つ構造体
    struct TextureData {
        Microsoft::WRL::ComPtr<ID3D12Resource> resource;
        Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource; // アップロード時に使用
        D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
        D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
        std::string filePath;
    };

    // DirectXデバイス
    Microsoft::WRL::ComPtr<ID3D12Device> device_;

    // 読み込んだテクスチャデータ
    std::vector<TextureData> textures_;
};
#include "TextureManager.h"
#include "Renderer/DirectXCommon/DirectXCommon.h"
#include "Renderer/SrvManager.h"
#include <algorithm>
#include <cassert>
#include <cctype>
#include <filesystem>

namespace {
bool IsFallbackWhiteKey(const std::string &filePath) {
    return filePath == "white" || filePath == "resources/white1x1.png" || filePath == "white1x1.png" ||
           filePath == "resources/white1x1.dds" || filePath == "white1x1.dds" || filePath.empty();
}
} // namespace

std::string TextureManager::ResolveDdsPath(const std::string &filePath) {
    if (IsFallbackWhiteKey(filePath)) {
        return filePath;
    }

    std::string normalized = filePath;
    std::replace(normalized.begin(), normalized.end(), '\\', '/');

    std::filesystem::path p(normalized);
    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    if (ext == ".dds") {
        return normalized;
    }

    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || ext == ".tga") {
        p.replace_extension(".dds");
        return p.generic_string();
    }

    return normalized;
}

TextureManager *TextureManager::GetInstance() {
    static TextureManager instance;
    return &instance;
}

void TextureManager::Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device) { // <<< 引数をComPtrに変更
    device_ = device;
}

void TextureManager::Finalize() {
    // ComPtrが自動的にリソースを解放します
    textures_.clear();
    device_ = nullptr;
}

uint32_t TextureManager::Load(const std::string &filePath) {
    auto commandList = DirectXCommon::GetInstance()->GetCommandList();

    bool isFallbackWhite = IsFallbackWhiteKey(filePath);
    std::string loadPath = isFallbackWhite ? "white" : ResolveDdsPath(filePath);

    // 既に読み込み済みのテクスチャか検索 (.png と .dds の重複読み込みも防ぐ)
    for (uint32_t i = 0; i < textures_.size(); ++i) {
        if (textures_[i].filePath == loadPath) {
            // 読み込み済みならそのハンドル(インデックス)を返す
            return i;
        }
    }

    // これから生成するテクスチャのインデックス（ハンドル）
    // textures_配列の末尾に追加されるので、現在のサイズが新しいインデックスになる
    const uint32_t handle = static_cast<uint32_t>(textures_.size());
    textures_.resize(handle + 1);
    textures_[handle].filePath = loadPath;

    // 1. DDSテクスチャファイルを読み込む (PNG等の読み込み・ランタイム変換は行わない)
    DirectX::ScratchImage mipImages;
    if (!isFallbackWhite && !std::filesystem::exists(loadPath)) {
        OutputDebugStringA(("[WARNING] TextureManager::Load: DDS texture file not found: " + loadPath + " (requested: " + filePath + "), fallback to white 1x1.\n").c_str());
        isFallbackWhite = true;
    }

    if (isFallbackWhite) {
        HRESULT hr = mipImages.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, 1, 1, 1, 1);
        assert(SUCCEEDED(hr));
        uint8_t* pixels = mipImages.GetPixels();
        pixels[0] = 255; // R
        pixels[1] = 255; // G
        pixels[2] = 255; // B
        pixels[3] = 255; // A
    } else {
        try {
            mipImages = LoadTexture(loadPath);
        } catch (const std::exception& e) {
            OutputDebugStringA(("[WARNING] TextureManager::Load failed for: " + loadPath + ", fallback to white 1x1. Error: " + e.what() + "\n").c_str());
            HRESULT hr = mipImages.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, 1, 1, 1, 1);
            assert(SUCCEEDED(hr));
            uint8_t* pixels = mipImages.GetPixels();
            pixels[0] = 255; // R
            pixels[1] = 255; // G
            pixels[2] = 255; // B
            pixels[3] = 255; // A
        }
    }
    const DirectX::TexMetadata &metadata = mipImages.GetMetadata();

    // 2. GPU上にテクスチャリソースを作成 (device_はComPtrなので.Get()は不要)
    textures_[handle].resource = CreateTextureResource(device_, metadata);

    // 3. テクスチャデータをGPUにアップロード (引数から.Get()を削除)
    textures_[handle].intermediateResource = UploadTextureData(
        textures_[handle].resource, mipImages, device_, commandList);

    // 4. シェーダーリソースビュー(SRV)を作成
    SrvManager::GetInstance()->Allocate(&textures_[handle].srvHandleCPU, &textures_[handle].srvHandleGPU);

    // --- ここから資料の内容で SRV の設定を行う ---
    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = metadata.format;
    srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

    // ★資料の指示：CubeMapか判定して設定を分岐
    if (metadata.IsCubemap()) {
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
        srvDesc.TextureCube.MostDetailedMip = 0;
        srvDesc.TextureCube.MipLevels = UINT_MAX; // 全レベル使用
        srvDesc.TextureCube.ResourceMinLODClamp = 0.0f;
    } else {
        // 今まで通りの 2D テクスチャ設定
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = static_cast<UINT>(metadata.mipLevels);
        srvDesc.Texture2D.MostDetailedMip = 0;
        srvDesc.Texture2D.PlaneSlice = 0;
        srvDesc.Texture2D.ResourceMinLODClamp = 0.0f;
    }

    // SRVの生成
    device_->CreateShaderResourceView(textures_[handle].resource.Get(), &srvDesc, textures_[handle].srvHandleCPU);

    return handle;
}

D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetGpuHandle(uint32_t textureHandle) const {
    assert(textureHandle < textures_.size());
    return textures_[textureHandle].srvHandleGPU;
}

const D3D12_RESOURCE_DESC TextureManager::GetResourceDesc(uint32_t textureHandle) const {
    // ハンドルが範囲内かチェック
    assert(textureHandle < textures_.size());

    // リソースの情報を取得して返す
    return textures_[textureHandle].resource->GetDesc();
}

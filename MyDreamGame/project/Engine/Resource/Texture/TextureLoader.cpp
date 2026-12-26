#include "TextureLoader.h"
#include "Core/StringUtils.h"
#include "Core/Utility/UtilityFunctions.h" // CreateBufferResource を利用するため
#include "Graphics/TextureManager.h"
#include <filesystem>
#include <stdexcept>
#include <vector>

namespace {
DirectX::ScratchImage CreateWhite1x1Fallback() {
    DirectX::ScratchImage image{};
    HRESULT hrFallback = image.Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, 1, 1, 1, 1);
    if (SUCCEEDED(hrFallback)) {
        uint8_t *pixels = image.GetPixels();
        if (pixels) {
            pixels[0] = 255; // R
            pixels[1] = 255; // G
            pixels[2] = 255; // B
            pixels[3] = 255; // A
        }
    }
    return image;
}
} // namespace

// ===================================================================
// DDSテクスチャファイルの読み込み（非DDSは読み込みを行わずフォールバック）
// ===================================================================
DirectX::ScratchImage TextureLoader::LoadTexture(const std::string &filePath) {
    std::string ddsPath = TextureManager::ResolveDdsPath(filePath);
    OutputDebugStringA(("TextureLoader::LoadTexture (DDS only): " + ddsPath + "\n").c_str());

    std::wstring ddsPathW = StringUtils::ConvertString(ddsPath);

    // --- DDS以外の拡張子、またはDDSファイルが存在しない場合はフォールバック ---
    if (!ddsPathW.ends_with(L".dds") || !std::filesystem::exists(ddsPath)) {
        OutputDebugStringA(("[WARNING] TextureLoader: DDS file not found: " + ddsPath + ", fallback to 1x1 white texture.\n").c_str());
        return CreateWhite1x1Fallback();
    }

    DirectX::ScratchImage image{};
    HRESULT hr = DirectX::LoadFromDDSFile(ddsPathW.c_str(), DirectX::DDS_FLAGS_NONE, nullptr, image);
    if (FAILED(hr)) {
        OutputDebugStringA(("[WARNING] TextureLoader failed to load DDS file: " + ddsPath + ", fallback to 1x1 white texture.\n").c_str());
        return CreateWhite1x1Fallback();
    }

    return image;
}

// ===================================================================
// DirectX12 テクスチャリソースの生成
// ===================================================================
Microsoft::WRL::ComPtr<ID3D12Resource> TextureLoader::CreateTextureResource(
    Microsoft::WRL::ComPtr<ID3D12Device> device,
    const DirectX::TexMetadata &metadata) {

    // メタデータを基にResource設定を作成
    D3D12_RESOURCE_DESC resourceDesc{};
    resourceDesc.Width = UINT(metadata.width);
    resourceDesc.Height = UINT(metadata.height);
    resourceDesc.MipLevels = UINT(metadata.mipLevels);
    resourceDesc.DepthOrArraySize = UINT(metadata.arraySize);
    resourceDesc.Format = metadata.format;
    resourceDesc.SampleDesc.Count = 1;
    resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION(metadata.dimension);

    // VRAM上のデフォルトヒープに配置
    D3D12_HEAP_PROPERTIES heapProperties{};
    heapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;

    Microsoft::WRL::ComPtr<ID3D12Resource> resource = nullptr;
    HRESULT hr = device->CreateCommittedResource(
        &heapProperties,
        D3D12_HEAP_FLAG_NONE,
        &resourceDesc,
        D3D12_RESOURCE_STATE_COPY_DEST, // 初期ステートはコピー先
        nullptr,
        IID_PPV_ARGS(&resource));

    if (FAILED(hr)) {
        throw std::runtime_error("TextureLoader::CreateTextureResource failed to create committed resource.");
    }
    return resource;
}

// ===================================================================
// テクスチャデータのGPUアップロード（中間バッファ経由）
// ===================================================================
Microsoft::WRL::ComPtr<ID3D12Resource> TextureLoader::UploadTextureData(
    Microsoft::WRL::ComPtr<ID3D12Resource> texture,
    const DirectX::ScratchImage &mipImages,
    Microsoft::WRL::ComPtr<ID3D12Device> device,
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList) {

    std::vector<D3D12_SUBRESOURCE_DATA> subresources;
    // 読み込んだデータからDirectX12用のSubresource配列を作成
    DirectX::PrepareUpload(device.Get(), mipImages.GetImages(), mipImages.GetImageCount(), mipImages.GetMetadata(), subresources);

    // 中間リソースに必要なメモリサイズを計算
    uint64_t intermediateSize = GetRequiredIntermediateSize(texture.Get(), 0, UINT(subresources.size()));

    // CPUから書き込める中間バッファ（アップロードヒープ）を生成
    Microsoft::WRL::ComPtr<ID3D12Resource> intermediateResource = CreateBufferResource(device, intermediateSize);

    // 中間バッファからVRAMのテクスチャリソースへコピーするコマンドを発行
    UpdateSubresources(commandList.Get(), texture.Get(), intermediateResource.Get(), 0, 0, UINT(subresources.size()), subresources.data());

    // テクスチャをシェーダーから読み取り可能なステートへ遷移させる
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = texture.Get();
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_GENERIC_READ;
    commandList->ResourceBarrier(1, &barrier);

    // ※ 中間リソースはGPUのコピー実行が終わるまでメモリ上に残す必要があるため返却する
    return intermediateResource;
}
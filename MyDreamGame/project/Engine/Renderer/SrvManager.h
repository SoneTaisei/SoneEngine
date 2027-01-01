#pragma once
#include "Core/Utility/UtilityFunctions.h"
#include <cstdint>
#include <d3d12.h>
#include <wrl.h>

/// <summary>
/// シェーダー可視のCBV/SRV/UAVディスクリプタヒープの割り当て・解放を管理するシングルトンクラス
/// </summary>
class SrvManager {
public:
    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    static SrvManager *GetInstance();

    /// <summary>
    /// ディスクリプタヒープを生成して初期化する
    /// </summary>
    /// <param name="device">DirectX12デバイス</param>
    void Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device);

    /// <summary>
    /// ディスクリプタヒープとデバイス参照を解放する
    /// </summary>
    void Finalize();

    ID3D12DescriptorHeap *GetSrvDescriptorHeap() const { return srvDescriptorHeap_.Get(); }

    /// <summary>
    /// 空いているディスクリプタを1つ割り当て、CPU/GPUハンドルを返す
    /// </summary>
    /// <param name="out_cpu_handle">割り当てられたCPUディスクリプタハンドルの出力先（nullptr不可）</param>
    /// <param name="out_gpu_handle">割り当てられたGPUディスクリプタハンドルの出力先（nullptr不可）</param>
    /// <param name="caller">デバッグログ出力用の呼び出し元識別文字列</param>
    void Allocate(D3D12_CPU_DESCRIPTOR_HANDLE *out_cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE *out_gpu_handle, const char* caller = "Unknown");

    /// <summary>
    /// 不要になったディスクリプタを空きリストへ返却して再利用可能にする
    /// </summary>
    /// <param name="cpu_handle">解放するCPUディスクリプタハンドル</param>
    /// <param name="gpu_handle">解放するGPUディスクリプタハンドル（現在は未使用）</param>
    void Free(D3D12_CPU_DESCRIPTOR_HANDLE cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE gpu_handle);

    uint32_t GetAllocatedCount() const { return nextSrvIndex_; }
    uint32_t GetMaxCount() const { return kMaxCount; }

private:
    SrvManager() = default;
    ~SrvManager() = default;
    SrvManager(const SrvManager &) = delete;
    const SrvManager &operator=(const SrvManager &) = delete;

    // DirectX12デバイス
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    // CBV/SRV/UAV共用のシェーダー可視ディスクリプタヒープ
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvDescriptorHeap_;
    // ディスクリプタ1個あたりの増分サイズ（バイト）
    uint32_t descriptorSizeSRV_ = 0;
    // 次に新規割り当てを行うヒープインデックス（0番はImGui等の予約領域を考慮して1から開始）
    uint32_t nextSrvIndex_ = 1;
    // ヒープ内の最大ディスクリプタ数
    const uint32_t kMaxCount = 65536;
    // Freeで返却された再利用可能なヒープインデックスのリスト
    std::vector<uint32_t> freeList_;
};
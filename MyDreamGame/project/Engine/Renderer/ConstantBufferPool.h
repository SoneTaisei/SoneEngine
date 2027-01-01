#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include <wrl/client.h>
#include <d3d12.h>

/// <summary>
/// 定数バッファ用のサブアロケータ（シングルトン）
/// 大きめのアップロードバッファ（ページ）をまとめて確保し、256バイト単位で区画を切り出して配布・再利用する。
/// </summary>
class ConstantBufferPool {
public:
    /// <summary>
    /// 切り出された定数バッファの1区画を表すハンドル構造体
    /// cpuへ書き込み、gpuAddressをそのままCBVに渡す。
    /// </summary>
    struct Allocation {
        // マップ済みCPU側書き込み先アドレス（未確保・解放済み時はnullptr）
        uint8_t* cpu = nullptr;
        // GPU仮想アドレス（CBV設定用）
        D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = 0;
        // 256バイト単位に切り上げ済みの確保サイズ（バイト）
        uint32_t size = 0;
        // 所属するページのインデックス（未割り当て時は-1）
        int pageIndex = -1;
        // ページ先頭からのオフセット（バイト）
        uint32_t offset = 0;
        // Shutdownをまたいだ古い区画の解放を無視するための世代番号
        uint32_t generation = 0;

        bool IsValid() const { return cpu != nullptr; }
    };

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    static ConstantBufferPool* GetInstance();

    /// <summary>
    /// 定数バッファ1個分の区画を確保する（サイズは256バイト単位に切り上げられる）
    /// </summary>
    /// <param name="device">新規ページ確保に使用するDirectX12デバイス（非所有）</param>
    /// <param name="sizeInBytes">要求サイズ（バイト、1〜kPageSize）</param>
    /// <returns>確保された区画情報（失敗時はIsValid()がfalse）</returns>
    Allocation Allocate(ID3D12Device* device, uint32_t sizeInBytes);

    /// <summary>
    /// 確保した区画を返却する（空きリストへ戻され、次回の同サイズ確保で再利用される）
    /// </summary>
    /// <param name="allocation">返却対象の区画情報（呼び出し後は無効値にリセットされる）</param>
    void Free(Allocation& allocation);

    /// <summary>
    /// すべてのページと空きリストを解放する（DirectXデバイス破棄前に一度だけ呼ぶ）
    /// </summary>
    void Shutdown();

private:
    ConstantBufferPool() = default;
    ~ConstantBufferPool() = default;
    ConstantBufferPool(const ConstantBufferPool&) = delete;
    ConstantBufferPool& operator=(const ConstantBufferPool&) = delete;

    /// <summary>
    /// まとめて確保するアップロードバッファの1ページ情報
    /// </summary>
    struct Page {
        // GPUアップロードヒープ上のバッファリソース
        Microsoft::WRL::ComPtr<ID3D12Resource> resource;
        // マップ済みCPUポインタ
        uint8_t* cpu = nullptr;
        // ページ先頭のGPU仮想アドレス
        D3D12_GPU_VIRTUAL_ADDRESS gpuAddress = 0;
        // ページの総容量（バイト）
        uint32_t capacity = 0;
        // 先頭から切り出し済みの使用量（バイト）
        uint32_t used = 0;
    };

    // D3D12定数バッファの最小アライメント（バイト）
    static const uint32_t kAlignment = 256;
    // 1ページあたりの確保サイズ（1MB＝256バイト区画4096個分）
    static const uint32_t kPageSize = 1024 * 1024;

    // 現在のプール世代番号（Shutdownのたびにインクリメント）
    uint32_t generation_ = 1;
    // 確保済みアップロードページのリスト
    std::vector<Page> pages_;
    // 区画サイズごとの再利用用空きリスト
    std::unordered_map<uint32_t, std::vector<Allocation>> freeLists_;
};

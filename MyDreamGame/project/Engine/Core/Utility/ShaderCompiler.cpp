#include "ShaderCompiler.h"
#include "Core/StringUtils.h"
#include "Core/Utility/UtilityFunctions.h" // Log を利用するため
#include <Windows.h>
#include <cassert>
#include <filesystem>
#include <format>
#include <fstream>
#include <unordered_map>
#include <vector>

#pragma comment(lib, "dxcompiler.lib")

namespace {
struct CachedShaderEntry {
    Microsoft::WRL::ComPtr<IDxcBlob> blob;
    std::filesystem::file_time_type sourceTime{};
};

std::unordered_map<std::wstring, CachedShaderEntry> s_memoryShaderCache;

std::filesystem::path GetShaderCachePath(const std::filesystem::path &srcPath, const wchar_t *profile) {
    std::filesystem::path cacheDir = srcPath.parent_path() / L"cache";
#ifdef _DEBUG
    std::wstring suffix = L".dbg.dxil";
#else
    std::wstring suffix = L".rel.dxil";
#endif
    std::wstring filename = srcPath.stem().wstring() + L"." + profile + suffix;
    return cacheDir / filename;
}

std::filesystem::file_time_type GetLatestShaderSourceTime(const std::filesystem::path &hlslPath) {
    std::error_code ec;
    auto latest = std::filesystem::last_write_time(hlslPath, ec);
    if (hlslPath.has_parent_path()) {
        for (const auto &entry : std::filesystem::directory_iterator(hlslPath.parent_path(), ec)) {
            if (entry.is_regular_file(ec) && entry.path().extension() == L".hlsli") {
                auto t = entry.last_write_time(ec);
                if (!ec && t > latest) {
                    latest = t;
                }
            }
        }
    }
    return latest;
}
} // namespace

void ShaderCompiler::ClearCache() {
    s_memoryShaderCache.clear();
}

// ===================================================================
// HLSLシェーダーのコンパイル処理
// ===================================================================
IDxcBlob *ShaderCompiler::CompileShader(
    const std::wstring &filePath,
    const wchar_t *profile,
    IDxcUtils *dxcUtils,
    IDxcCompiler3 *dxcCompiler,
    IDxcIncludeHandler *includeHandler,
    bool assertOnFail) {

    if (filePath.empty() || !dxcUtils || !dxcCompiler) {
        if (assertOnFail) {
            assert(false);
        }
        return nullptr;
    }

    std::filesystem::path srcPath = std::filesystem::path(filePath).lexically_normal();
    std::error_code ec;
    if (!std::filesystem::exists(srcPath, ec)) {
        wchar_t buf[MAX_PATH];
        GetCurrentDirectoryW(MAX_PATH, buf);
        Log(StringUtils::ConvertString(std::format(L"Shader file not found: {}, CWD: {}\n", filePath, buf)));
        if (assertOnFail) {
            assert(false);
        }
        return nullptr;
    }

    std::filesystem::file_time_type srcTime = GetLatestShaderSourceTime(srcPath);
    std::wstring cacheKey = srcPath.wstring() + L"|" + profile;

    // -------------------------------------------------------------
    // 0. メモリキャッシュの確認
    // -------------------------------------------------------------
    if (auto it = s_memoryShaderCache.find(cacheKey); it != s_memoryShaderCache.end()) {
        if (it->second.blob && it->second.sourceTime >= srcTime) {
            it->second.blob->AddRef();
            return it->second.blob.Get();
        }
    }

    // -------------------------------------------------------------
    // 1. ディスクキャッシュ (.dxil) の確認
    // -------------------------------------------------------------
    std::filesystem::path cachePath = GetShaderCachePath(srcPath, profile);
    if (std::filesystem::exists(cachePath, ec)) {
        auto cacheTime = std::filesystem::last_write_time(cachePath, ec);
        if (!ec && cacheTime >= srcTime) {
            std::ifstream ifs(cachePath, std::ios::binary | std::ios::ate);
            if (ifs.is_open()) {
                std::streamsize streamSize = ifs.tellg();
                if (streamSize > 0) {
                    size_t fileSize = static_cast<size_t>(streamSize);
                    ifs.seekg(0, std::ios::beg);
                    std::vector<uint8_t> bin(fileSize);
                    if (ifs.read(reinterpret_cast<char *>(bin.data()), streamSize)) {
                        IDxcBlobEncoding *cachedBlob = nullptr;
                        if (SUCCEEDED(dxcUtils->CreateBlob(bin.data(), static_cast<UINT32>(bin.size()), DXC_CP_ACP, &cachedBlob)) && cachedBlob) {
                            s_memoryShaderCache[cacheKey] = { cachedBlob, srcTime };
                            Log(StringUtils::ConvertString(std::format(L"Loaded Shader Cache, path:{}, profile:{}\n", cachePath.wstring(), profile)));
                            return cachedBlob;
                        }
                    }
                }
            }
        }
    }

    // -------------------------------------------------------------
    // 2. HLSLファイルの読み込みとDXCコンパイル
    // -------------------------------------------------------------
    Log(StringUtils::ConvertString(std::format(L"Begin CompileShader, path:{}, profile:{}\n", filePath, profile)));

    IDxcBlobEncoding *shaderSource = nullptr;
    HRESULT hr = dxcUtils->LoadFile(filePath.c_str(), nullptr, &shaderSource);
    if (FAILED(hr) || !shaderSource) {
        wchar_t buf[MAX_PATH];
        GetCurrentDirectoryW(MAX_PATH, buf);
        Log(StringUtils::ConvertString(std::format(L"Failed to load shader file: {}. hr: {:08X}, CWD: {}\n", filePath, hr, buf)));
        if (assertOnFail) {
            assert(false);
        }
        return nullptr;
    }

    // 読み込んだソースファイル情報をDXCバッファ構造体に設定
    DxcBuffer shaderSourceBuffer{};
    shaderSourceBuffer.Ptr = shaderSource->GetBufferPointer();
    shaderSourceBuffer.Size = shaderSource->GetBufferSize();
    shaderSourceBuffer.Encoding = DXC_CP_UTF8; // UTF-8を明示

    // -------------------------------------------------------------
    // 3. コンパイル引数の設定
    // -------------------------------------------------------------
    LPCWSTR arguments[] = {
        filePath.c_str(), // コンパイル対象のHLSLファイル名
        L"-E",
        L"main", // エントリーポイント（main関数）
        L"-T",
        profile, // シェーダープロファイル (vs_6_0, ps_6_0 など)
#ifdef _DEBUG
        L"-Zi",
        L"-Qembed_debug", // デバッグ情報（シンボル）をバイナリに埋め込む
        L"-Od",           // 最適化を無効化（デバッグしやすくする）
#else
        L"-O3",           // Release / Development では最適化を有効化
#endif
        L"-Zpr",          // 行優先（Row-Major）レイアウト
        L"-HV",
        L"2021", // HLSL2021規則を有効化
    };

    // 実際にコンパイルを実行
    IDxcResult *shaderResult = nullptr;
    hr = dxcCompiler->Compile(
        &shaderSourceBuffer,
        arguments,
        _countof(arguments),
        includeHandler,
        IID_PPV_ARGS(&shaderResult));
    if (FAILED(hr) || !shaderResult) {
        shaderSource->Release();
        if (assertOnFail) {
            assert(false);
        }
        return nullptr;
    }

    // -------------------------------------------------------------
    // 4. コンパイル警告・エラーのチェック
    // -------------------------------------------------------------
    IDxcBlobUtf8 *shaderError = nullptr;
    shaderResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&shaderError), nullptr);

    // エラー文字列が存在し、長さが0でなければエラーを出力して中断
    if (shaderError != nullptr && shaderError->GetStringLength() != 0) {
        Log(shaderError->GetStringPointer());
        shaderError->Release();
        shaderSource->Release();
        shaderResult->Release();
        if (assertOnFail) {
            assert(false);
        }
        return nullptr;
    }
    if (shaderError) {
        shaderError->Release();
    }

    HRESULT compileStatus = S_OK;
    if (FAILED(shaderResult->GetStatus(&compileStatus)) || FAILED(compileStatus)) {
        shaderSource->Release();
        shaderResult->Release();
        if (assertOnFail) {
            assert(false);
        }
        return nullptr;
    }

    // -------------------------------------------------------------
    // 5. コンパイル結果バイナリの取得とキャッシュ保存
    // -------------------------------------------------------------
    IDxcBlob *shaderBlob = nullptr;
    hr = shaderResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderBlob), nullptr);
    if (FAILED(hr) || !shaderBlob) {
        shaderSource->Release();
        shaderResult->Release();
        if (assertOnFail) {
            assert(false);
        }
        return nullptr;
    }

    if (shaderBlob->GetBufferSize() > 0) {
        std::filesystem::create_directories(cachePath.parent_path(), ec);
        std::ofstream ofs(cachePath, std::ios::binary);
        if (ofs.is_open()) {
            ofs.write(reinterpret_cast<const char *>(shaderBlob->GetBufferPointer()),
                      static_cast<std::streamsize>(shaderBlob->GetBufferSize()));
        }
        s_memoryShaderCache[cacheKey] = { shaderBlob, srcTime };
    }

    Log(StringUtils::ConvertString(std::format(L"Compile Succeeded, path:{}, profile:{}\n", filePath, profile)));

    // 不要になった中間オブジェクトを解放
    shaderSource->Release();
    shaderResult->Release();

    return shaderBlob;
}
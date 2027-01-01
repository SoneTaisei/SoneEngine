#pragma once
#include <string>
#include <d3d12.h>
#include <dxcapi.h>
#include <wrl.h>

/// <summary>
/// HLSLシェーダーのコンパイルおよびキャッシュ管理を行うユーティリティクラス
/// </summary>
class ShaderCompiler {
public:
    /// <summary>
    /// HLSLシェーダーファイルをコンパイルし、GPU実行用バイナリBlobを取得する
    /// </summary>
    /// <param name="filePath">コンパイル対象のHLSLファイルパス</param>
    /// <param name="profile">シェーダープロファイル (例: L"vs_6_0", L"ps_6_0")</param>
    /// <param name="dxcUtils">DXCユーティリティポインタ（非所有）</param>
    /// <param name="dxcCompiler">DXCコンパイラポインタ（非所有）</param>
    /// <param name="includeHandler">インクルードハンドラポインタ（非所有）</param>
    /// <param name="assertOnFail">失敗時にアサートで停止するか (false の場合は nullptr を返す)</param>
    /// <returns>コンパイルされたバイナリBlob (呼び出し側でReleaseまたはComPtr管理、失敗かつassertOnFail=false時はnullptr)</returns>
    static IDxcBlob *CompileShader(
        const std::wstring &filePath,
        const wchar_t *profile,
        IDxcUtils *dxcUtils,
        IDxcCompiler3 *dxcCompiler,
        IDxcIncludeHandler *includeHandler,
        bool assertOnFail = true);

    /// <summary>
    /// メモリ上のシェーダーキャッシュを解放する
    /// </summary>
    static void ClearCache();
};

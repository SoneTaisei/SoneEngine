#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <vector>
#include "Core/Utility/Structs.h"

class DirectXCommon;

/// <summary>
/// デバッグ線分描画用の頂点データ構造体
/// </summary>
struct LineVertex {
    // ワールド座標（同次座標系、w=1.0）
    Vector4 position;
    // 頂点カラー（RGBA、各0.0〜1.0）
    Vector4 color;
};

/// <summary>
/// デバッグ用の線分・AABB・OBB・球ワイヤーフレームをバッチ描画するシングルトンクラス
/// </summary>
class LineRenderer {
public:
    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    static LineRenderer* GetInstance();

    /// <summary>
    /// 線分描画用パイプラインと動的頂点・定数バッファを初期化する
    /// </summary>
    /// <param name="device">DirectX12デバイス（非所有、nullptr不可）</param>
    /// <param name="dxCommon">DirectXCommonへのポインタ（非所有、nullptr不可）</param>
    void Initialize(ID3D12Device* device, DirectXCommon* dxCommon);

    // --- 描画プリミティブの追加 ---
    /// <summary>
    /// 2点間を結ぶ線分を1本追加する
    /// </summary>
    /// <param name="p1">始点のワールド座標</param>
    /// <param name="p2">終点のワールド座標</param>
    /// <param name="color">線の色（RGBA）</param>
    void AddLine(const Vector3& p1, const Vector3& p2, const Vector4& color);

    /// <summary>
    /// 軸平行バウンディングボックス（AABB）のワイヤーフレームを追加する
    /// </summary>
    /// <param name="min">最小座標（ワールド空間）</param>
    /// <param name="max">最大座標（ワールド空間）</param>
    /// <param name="color">線の色（RGBA）</param>
    void AddAABB(const Vector3& min, const Vector3& max, const Vector4& color);

    /// <summary>
    /// 有向バウンディングボックス（OBB）のワイヤーフレームを追加する
    /// </summary>
    /// <param name="center">中心座標（ワールド空間）</param>
    /// <param name="size">各軸の幅・高さ・奥行き</param>
    /// <param name="rotate">オイラー角（rad）</param>
    /// <param name="color">線の色（RGBA）</param>
    void AddOBB(const Vector3& center, const Vector3& size, const Vector3& rotate, const Vector4& color);

    /// <summary>
    /// 3軸の円（XY/XZ/YZ平面）で構成された球ワイヤーフレームを追加する
    /// </summary>
    /// <param name="center">球の中心座標（ワールド空間）</param>
    /// <param name="radius">球の半径</param>
    /// <param name="color">線の色（RGBA）</param>
    /// <param name="segments">1周あたりの分割数（3未満時は24にフォールバック）</param>
    void AddSphere(const Vector3& center, float radius, const Vector4& color, int segments = 24);

    /// <summary>
    /// 蓄積された線分をGPUへ転送して一括描画し、内部バッファをクリアする
    /// </summary>
    /// <param name="commandList">描画先のコマンドリスト（nullptr時は何もしない）</param>
    /// <param name="viewProjection">ビュー射影行列</param>
    /// <param name="depthTestEnabled">深度テストを有効にするか（falseで手前遮蔽を無視して透過表示）</param>
    void Render(ID3D12GraphicsCommandList* commandList, const Matrix4x4& viewProjection, bool depthTestEnabled);

    /// <summary>
    /// 蓄積されている未描画の線分頂点リストを破棄する
    /// </summary>
    void Clear();

private:
    LineRenderer() = default;
    ~LineRenderer() = default;
    LineRenderer(const LineRenderer&) = delete;
    LineRenderer& operator=(const LineRenderer&) = delete;

private:
    // 1回の描画で扱える最大頂点数（最大65,536本の線分）
    static const UINT kMaxVertices = 131072;

    // DirectXCommonへの非所有ポインタ（ビューポート/シザー矩形取得用）
    DirectXCommon* dxCommon_ = nullptr;
    // 線分描画用ルートシグネチャ
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    // 深度テスト有効時のパイプラインステート
    Microsoft::WRL::ComPtr<ID3D12PipelineState> psoDepthEnabled_;
    // 深度テスト無効時のパイプラインステート（手前遮蔽なしの透視描画用）
    Microsoft::WRL::ComPtr<ID3D12PipelineState> psoDepthDisabled_;

    // 動的頂点バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    // 頂点バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    // マップ済み頂点バッファへの書き込み用ポインタ
    LineVertex* mappedVertices_ = nullptr;

    // ビュー射影行列用の定数バッファリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> constantBufferResource_;
    // マップ済み定数バッファへの書き込み用ポインタ
    Matrix4x4* mappedConstantBuffer_ = nullptr;

    // 1フレーム分の線分頂点蓄積リスト
    std::vector<LineVertex> vertices_;
};

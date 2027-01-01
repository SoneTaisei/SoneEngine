#pragma once
#include "Primitive.h"
#include <map>
#include <memory>
#include <string>

/// <summary>
/// 各種プリミティブメッシュを生成・キャッシュし共有管理するシングルトンクラス
/// </summary>
class PrimitiveManager {
public:
    static PrimitiveManager* GetInstance() {
        static PrimitiveManager instance;
        return &instance;
    }

    /// <summary>
    /// マネージャーを初期化する
    /// </summary>
    /// <param name="device">メッシュバッファ生成に使用するDirectX12デバイス（非所有）</param>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// 指定した形状とパラメータのプリミティブを取得する（未生成の場合は新規作成する）
    /// </summary>
    /// <param name="type">プリミティブの形状種別</param>
    /// <param name="size">形状の基準サイズまたは半径（ワールド単位）</param>
    /// <param name="segments">曲面の分割数</param>
    /// <returns>キャッシュ済みプリミティブへの非所有ポインタ（該当なし時はnullptr）</returns>
    Primitive* GetPrimitive(PrimitiveType type, float size = 1.0f, uint32_t segments = 16);

    /// <summary>
    /// 詳細パラメータを指定してリングプリミティブを取得する（未生成の場合は新規作成する）
    /// </summary>
    /// <param name="innerRadius">内周の半径（ワールド単位）</param>
    /// <param name="outerRadius">外周の半径（ワールド単位）</param>
    /// <param name="segments">円周方向の分割数</param>
    /// <param name="startAngle">開始角度（rad）</param>
    /// <param name="endAngle">終了角度（rad）</param>
    /// <param name="innerColor">内周側の頂点カラー（RGBA）</param>
    /// <param name="outerColor">外周側の頂点カラー（RGBA）</param>
    /// <param name="isRadialUV">半径方向のUV割り当てを使用するか</param>
    /// <returns>キャッシュ済みリングプリミティブへの非所有ポインタ</returns>
    Primitive* GetRing(float innerRadius, float outerRadius, uint32_t segments, float startAngle, float endAngle, const Vector4& innerColor, const Vector4& outerColor, bool isRadialUV);

private:
    PrimitiveManager() = default;
    ~PrimitiveManager() = default;

    // バッファ生成に使用するDirectX12デバイス（非所有）
    ID3D12Device* device_ = nullptr;
    // 形状タイプとパラメータ文字列をキーとしたプリミティブのキャッシュ
    std::map<std::string, std::unique_ptr<Primitive>> primitiveRegistry_;
};

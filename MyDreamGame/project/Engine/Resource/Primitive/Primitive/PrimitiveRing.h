#pragma once
#include "Resource/Primitive/Primitive.h"
#include "Core/MathConstants.h"

/// <summary>
/// リング（円環）プリミティブのメッシュデータを生成・保持するクラス
/// </summary>
class PrimitiveRing : public Primitive {
public:
    /// <summary>
    /// 指定した内径・外径・角度範囲などでリングプリミティブを構築する
    /// </summary>
    /// <param name="innerRadius">内周の半径（ワールド単位）</param>
    /// <param name="outerRadius">外周の半径（ワールド単位）</param>
    /// <param name="segments">円周方向の分割数</param>
    /// <param name="startAngle">開始角度（rad）</param>
    /// <param name="endAngle">終了角度（rad）</param>
    /// <param name="innerColor">内周側の頂点カラー（RGBA）</param>
    /// <param name="outerColor">外周側の頂点カラー（RGBA）</param>
    /// <param name="isRadialUV">半径方向のUV割り当てを使用するか</param>
    PrimitiveRing(float innerRadius, float outerRadius, uint32_t segments, float startAngle = 0.0f, float endAngle = MathConstants::kTwoPi, const Vector4& innerColor = {1,1,1,1}, const Vector4& outerColor = {1,1,1,1}, bool isRadialUV = false);

    /// <summary>
    /// リングの頂点・インデックスデータを生成する
    /// </summary>
    void GenerateModelData() override;

private:
    // 内周の半径（ワールド単位）
    float innerRadius_;
    // 外周の半径（ワールド単位）
    float outerRadius_;
    // 円周方向の分割数
    uint32_t segments_;
    // 開始角度（rad）
    float startAngle_;
    // 終了角度（rad）
    float endAngle_;
    // 内周側の頂点カラー（RGBA）
    Vector4 innerColor_;
    // 外周側の頂点カラー（RGBA）
    Vector4 outerColor_;
    // 半径方向のUV割り当てを使用するか
    bool isRadialUV_;
};

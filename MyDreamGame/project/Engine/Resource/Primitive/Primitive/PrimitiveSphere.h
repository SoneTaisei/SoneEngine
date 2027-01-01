#pragma once
#include "Resource/Primitive/Primitive.h"

/// <summary>
/// 球体プリミティブのメッシュデータを生成・保持するクラス
/// </summary>
class PrimitiveSphere : public Primitive {
public:
    /// <summary>
    /// 指定した半径・分割数で球体プリミティブを構築する
    /// </summary>
    /// <param name="size">球体の半径（ワールド単位）</param>
    /// <param name="segments">緯度・経度方向の分割数</param>
    PrimitiveSphere(float size, uint32_t segments);

    /// <summary>
    /// 球体の頂点・インデックスデータを生成する
    /// </summary>
    void GenerateModelData() override;

private:
    // 球体の半径（ワールド単位）
    float size_;
    // 緯度・経度方向の分割数
    uint32_t segments_;
};

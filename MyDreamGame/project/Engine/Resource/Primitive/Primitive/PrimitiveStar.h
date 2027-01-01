#pragma once
#include "Resource/Primitive/Primitive.h"

/// <summary>
/// 星型プリミティブのメッシュデータを生成・保持するクラス
/// </summary>
class PrimitiveStar : public Primitive {
public:
    /// <summary>
    /// 指定した外径サイズで星型プリミティブを構築する
    /// </summary>
    /// <param name="size">外周頂点間の直径サイズ（ワールド単位）</param>
    PrimitiveStar(float size);

    /// <summary>
    /// 星型の頂点・インデックスデータを生成する
    /// </summary>
    void GenerateModelData() override;

private:
    // 外周頂点間の直径サイズ（ワールド単位）
    float size_;
};

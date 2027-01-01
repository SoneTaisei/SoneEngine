#pragma once
#include "Resource/Primitive/Primitive.h"

/// <summary>
/// 三角形プリミティブのメッシュデータを生成・保持するクラス
/// </summary>
class PrimitiveTriangle : public Primitive {
public:
    /// <summary>
    /// 指定したサイズで三角形プリミティブを構築する
    /// </summary>
    /// <param name="size">三角形の幅および高さ（ワールド単位）</param>
    PrimitiveTriangle(float size);

    /// <summary>
    /// 三角形の頂点・インデックスデータを生成する
    /// </summary>
    void GenerateModelData() override;

private:
    // 三角形の幅および高さ（ワールド単位）
    float size_;
};

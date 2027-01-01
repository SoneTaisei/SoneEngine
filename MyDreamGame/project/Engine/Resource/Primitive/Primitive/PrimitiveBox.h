#pragma once
#include "Resource/Primitive/Primitive.h"

/// <summary>
/// 原点中心の立方体プリミティブメッシュを生成するクラス
/// </summary>
class PrimitiveBox : public Primitive {
public:
    /// <summary>
    /// 立方体の1辺の長さを指定して構築する
    /// </summary>
    /// <param name="size">立方体の1辺の長さ（ローカル空間）</param>
    PrimitiveBox(float size);

    /// <summary>
    /// 6面×4頂点の立方体メッシュデータを生成する
    /// </summary>
    void GenerateModelData() override;

private:
    // 立方体の1辺の長さ（ローカル空間）
    float size_;
};

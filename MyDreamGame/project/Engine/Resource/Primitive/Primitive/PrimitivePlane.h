#pragma once
#include "Resource/Primitive/Primitive.h"

/// <summary>
/// XZ平面の板ポリゴンプリミティブを生成・保持するクラス
/// </summary>
class PrimitivePlane : public Primitive {
public:
    /// <summary>
    /// 指定した一辺のサイズで板ポリゴンプリミティブを構築する
    /// </summary>
    /// <param name="size">一辺の長さ（ワールド単位）</param>
    PrimitivePlane(float size);

    /// <summary>
    /// 板ポリゴンの頂点・インデックスデータを生成する
    /// </summary>
    void GenerateModelData() override;

private:
    // 一辺の長さ（ワールド単位）
    float size_;
};

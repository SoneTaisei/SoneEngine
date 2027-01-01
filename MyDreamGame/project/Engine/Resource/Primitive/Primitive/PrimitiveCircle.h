#pragma once
#include "Resource/Primitive/Primitive.h"

/// <summary>
/// XY平面上の円盤プリミティブメッシュを生成するクラス
/// </summary>
class PrimitiveCircle : public Primitive {
public:
    /// <summary>
    /// 円の半径と分割数を指定して構築する
    /// </summary>
    /// <param name="size">円の半径（ローカル空間）</param>
    /// <param name="segments">円周方向の三角形分割数</param>
    PrimitiveCircle(float size, uint32_t segments);

    /// <summary>
    /// 中心1頂点と外周頂点からなる円盤メッシュデータを生成する
    /// </summary>
    void GenerateModelData() override;

private:
    // 円の半径（ローカル空間）
    float size_;
    // 円周方向の分割数
    uint32_t segments_;
};

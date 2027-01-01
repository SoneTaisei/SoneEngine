#pragma once
#include "Resource/Primitive/Primitive.h"

/// <summary>
/// トーラス（ドーナツ型）プリミティブのメッシュデータを生成・保持するクラス
/// </summary>
class PrimitiveTorus : public Primitive {
public:
    /// <summary>
    /// 指定した半径と分割数でトーラスプリミティブを構築する
    /// </summary>
    /// <param name="ringRadius">中心からチューブ中心までの半径（ワールド単位）</param>
    /// <param name="tubeRadius">チューブ断面の半径（ワールド単位）</param>
    /// <param name="segments">主輪・断面それぞれの分割数</param>
    PrimitiveTorus(float ringRadius, float tubeRadius, uint32_t segments);

    /// <summary>
    /// トーラスの頂点・インデックスデータを生成する
    /// </summary>
    void GenerateModelData() override;

private:
    // 中心からチューブ中心までの半径（ワールド単位）
    float ringRadius_;
    // チューブ断面の半径（ワールド単位）
    float tubeRadius_;
    // 主輪・断面それぞれの分割数
    uint32_t segments_;
};

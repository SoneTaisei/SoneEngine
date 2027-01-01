#pragma once
#include "Resource/Primitive/Primitive.h"

/// <summary>
/// 円柱プリミティブのメッシュデータを生成・保持するクラス
/// </summary>
class PrimitiveCylinder : public Primitive {
public:
    /// <summary>
    /// 指定した半径・高さ・分割数で円柱プリミティブを構築する
    /// </summary>
    /// <param name="radius">上下底面の半径（ワールド単位）</param>
    /// <param name="height">円柱の高さ（ワールド単位）</param>
    /// <param name="segments">円周方向の分割数</param>
    PrimitiveCylinder(float radius, float height, uint32_t segments);

    /// <summary>
    /// 円柱の頂点・インデックスデータを生成する
    /// </summary>
    void GenerateModelData() override;

private:
    // 上下底面の半径（ワールド単位）
    float radius_;
    // 円柱の高さ（ワールド単位）
    float height_;
    // 円周方向の分割数
    uint32_t segments_;
};

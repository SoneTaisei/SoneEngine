#pragma once
#include "Resource/Primitive/Primitive.h"

/// <summary>
/// 円錐プリミティブのメッシュデータを生成・保持するクラス
/// </summary>
class PrimitiveCone : public Primitive {
public:
    /// <summary>
    /// 指定した半径・高さ・分割数で円錐プリミティブを構築する
    /// </summary>
    /// <param name="radius">底面の半径（ワールド単位）</param>
    /// <param name="height">円錐の高さ（ワールド単位）</param>
    /// <param name="segments">円周方向の分割数</param>
    PrimitiveCone(float radius, float height, uint32_t segments);

    /// <summary>
    /// 円錐の頂点・インデックスデータを生成する
    /// </summary>
    void GenerateModelData() override;

    float GetHeight() const { return height_; }
    float GetRadius() const { return radius_; }

private:
    // 底面の半径（ワールド単位）
    float radius_;
    // 円錐の高さ（ワールド単位）
    float height_;
    // 円周方向の分割数
    uint32_t segments_;
};

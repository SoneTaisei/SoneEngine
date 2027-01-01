#pragma once
#include "Game2D/Blocks/BaseBlock.h"

/// <summary>
/// 下から上へすり抜けて乗れる一方通行の足場ブロック
/// </summary>
class OneWayBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// 薄い足場形状の見た目と一方通行コライダーを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    bool IsOneWay() const override { return true; }
};

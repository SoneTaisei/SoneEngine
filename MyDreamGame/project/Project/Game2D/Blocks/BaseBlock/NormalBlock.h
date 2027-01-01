#pragma once
#include "Game2D/Blocks/BaseBlock.h"

/// <summary>
/// 通常のソリッドな足場・壁ブロック
/// </summary>
class NormalBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// 見た目とコライダーを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    bool IsSolid() const override { return true; }
};

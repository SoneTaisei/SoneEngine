#pragma once
#include "Game2D/Blocks/BaseBlock.h"

/// <summary>
/// LiftBlockの移動経路を示す背景装飾・ガイド用レールブロック（当たり判定なし）
/// </summary>
class RailBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// 奥行き位置・細いレール形状の見た目とコライダーを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    bool IsSolid() const override { return false; }
};

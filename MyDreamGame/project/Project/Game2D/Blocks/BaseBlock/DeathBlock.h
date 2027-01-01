#pragma once
#include "Game2D/Blocks/BaseBlock.h"

/// <summary>
/// 接触したプレイヤーを即死させるソリッドなトゲ・ダメージブロック
/// </summary>
class DeathBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// 見た目とコライダーを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    bool IsSolid() const override { return true; }
    bool IsHazard() const override { return true; }

    /// <summary>
    /// プレイヤー接触時に死亡処理を呼ぶ
    /// </summary>
    void OnCollision(Player2D* player) override;
};

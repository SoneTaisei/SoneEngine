#pragma once
#include "Game2D/Blocks/BaseBlock.h"

/// <summary>
/// すり抜け可能で接触するとプレイヤーを死亡させる瘴気・ダスト状の危険ブロック
/// </summary>
class DustBlock : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// ダスト表現用のマテリアル・コライダーを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    /// <summary>
    /// すり抜け可能（ソリッドではない）
    /// </summary>
    bool IsSolid() const override { return false; }
    bool IsHazard() const override { return true; }

    /// <summary>
    /// プレイヤー接触時に死亡処理を呼ぶ
    /// </summary>
    void OnCollision(Player2D* player) override;
};

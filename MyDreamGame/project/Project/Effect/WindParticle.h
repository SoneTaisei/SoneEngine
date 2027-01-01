#pragma once
#include "Effect/ParticleManager.h"

/// <summary>
/// 加速度フィールドの影響を受けて流れる風パーティクルを管理するクラス
/// </summary>
class WindParticle : public ParticleManager {
public:
    /// <summary>
    /// 風パーティクルの発生と加速度フィールドによる移動を更新する
    /// </summary>
    void Update() override;
};
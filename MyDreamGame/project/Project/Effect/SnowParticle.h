#pragma once
#include "Effect/ParticleManager.h"

/// <summary>
/// 降雪のような落下と左右の揺らぎを伴うパーティクルを管理するクラス
/// </summary>
class SnowParticle : public ParticleManager {
public:
    /// <summary>
    /// 降雪パーティクルの発生と落下・揺らぎ移動を更新する
    /// </summary>
    void Update() override;
};


#pragma once
#include "Effect/ParticleManager.h"

// ParticleManagerを継承
class WindParticle : public ParticleManager {
public:
    // 親クラスのUpdateをオーバーライド（上書き）して、独自の動きを作る
    void Update() override;
};
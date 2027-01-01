#pragma once
#include "Effect/BaseEffect.h"
#include "GameObject/PrimitiveObject.h"
#include <d3d12.h>
#include <wrl.h>
#include <memory>
#include <vector>

/// <summary>
/// 複数角度に配置したリングメッシュを周期的にフェードさせるエフェクトクラス
/// </summary>
class RingEffect : public BaseEffect {
public:
    RingEffect();
    ~RingEffect() override = default;

    /// <summary>
    /// ルートと複数リングのプリミティブを生成してエフェクトを初期化する
    /// </summary>
    /// <param name="device">DirectX12デバイス（非所有）</param>
    /// <param name="textureHandle">リングに貼り付けるテクスチャハンドル</param>
    void Initialize(ID3D12Device* device, uint32_t textureHandle);

    /// <summary>
    /// フェードサイクルタイマーを進め、各リングのアルファ値と行列を更新する
    /// </summary>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    void Update(float deltaTime) override;

    /// <summary>
    /// 全リングプリミティブを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// エディタ・ヒエラルキー表示用にルートプリミティブを取得する
    /// </summary>
    /// <returns>ルートプリミティブへの非所有ポインタ配列</returns>
    std::vector<PrimitiveObject*> GetPrimitives() override {
        if (ringEffectRoot_) {
            return { ringEffectRoot_.get() };
        }
        return {};
    }

    PrimitiveObject* GetRoot() const { return ringEffectRoot_.get(); }

    /// <summary>
    /// 各リングのPrimitiveObject一覧を取得する
    /// </summary>
    /// <returns>非所有ポインタ配列</returns>
    std::vector<PrimitiveObject*> GetParticles();

private:
    // エフェクト全体の基準となる非描画のルートオブジェクト
    std::unique_ptr<PrimitiveObject> ringEffectRoot_;
    // 角度を変えて配置されたリングプリミティブの配列
    std::vector<std::unique_ptr<PrimitiveObject>> primitiveParticles_;

    // フェード周期の経過時間タイマー（秒）
    float ringEffectTimer_ = 0.0f;
    // 1回分のフェード周期時間（秒）
    const float kRingEffectDuration = 2.0f;
};

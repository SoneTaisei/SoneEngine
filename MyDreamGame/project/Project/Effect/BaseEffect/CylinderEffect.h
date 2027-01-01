#pragma once
#include "Effect/BaseEffect.h"
#include "GameObject/PrimitiveObject.h"
#include <d3d12.h>
#include <wrl.h>
#include <memory>
#include <vector>

/// <summary>
/// 回転する円柱メッシュを用いたオーラ・光の柱エフェクトクラス
/// </summary>
class CylinderEffect : public BaseEffect {
public:
    CylinderEffect();
    ~CylinderEffect() override = default;

    /// <summary>
    /// ルートと円柱プリミティブを生成してエフェクトを初期化する
    /// </summary>
    /// <param name="device">DirectX12デバイス（非所有）</param>
    /// <param name="textureHandle">円柱に貼り付けるテクスチャハンドル</param>
    void Initialize(ID3D12Device* device, uint32_t textureHandle);

    /// <summary>
    /// 円柱をY軸回りに回転させ、行列を更新する
    /// </summary>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    void Update(float deltaTime) override;

    /// <summary>
    /// 円柱エフェクトを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// エディタ・ヒエラルキー表示用にルートプリミティブを取得する
    /// </summary>
    /// <returns>ルートプリミティブへの非所有ポインタ配列</returns>
    std::vector<PrimitiveObject*> GetPrimitives() override {
        if (cylinderEffectRoot_) {
            return { cylinderEffectRoot_.get() };
        }
        return {};
    }

    PrimitiveObject* GetRoot() const { return cylinderEffectRoot_.get(); }
    PrimitiveObject* GetParticle() const { return cylinderObject_.get(); }

private:
    // エフェクト全体の基準となる非描画のルートオブジェクト
    std::unique_ptr<PrimitiveObject> cylinderEffectRoot_;
    // 回転・加算描画される円柱プリミティブオブジェクト
    std::unique_ptr<PrimitiveObject> cylinderObject_;
};

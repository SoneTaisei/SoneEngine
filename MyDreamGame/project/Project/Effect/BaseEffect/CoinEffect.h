#pragma once
#include "Effect/BaseEffect.h"
#include "GameObject/PrimitiveObject.h"
#include <memory>
#include <vector>

/// <summary>
/// コイン取得時などに星型パーティクルを放出するエフェクトクラス
/// </summary>
class CoinEffect : public BaseEffect {
public:
    CoinEffect() = default;
    ~CoinEffect() override = default;

    /// <summary>
    /// エフェクトを初期化する
    /// </summary>
    /// <param name="device">パーティクル生成に使用するDirectX12デバイス（非所有）</param>
    void Initialize(ID3D12Device* device);

    /// <summary>
    /// 放出中の全パーティクルの位置・回転・寿命を更新する
    /// </summary>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    void Update(float deltaTime) override;

    /// <summary>
    /// 放出中の全パーティクルを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 放出中の全パーティクルを消去してリセットする
    /// </summary>
    void Reset() override { Clear(); }

    /// <summary>
    /// エディタ・ヒエラルキー表示用にパーティクルのプリミティブ一覧を取得する
    /// </summary>
    /// <returns>パーティクルプリミティブへの非所有ポインタ配列</returns>
    std::vector<PrimitiveObject*> GetPrimitives() override { return GetParticles(); }

    /// <summary>
    /// 指定したワールド座標から星型パーティクルを放出する
    /// </summary>
    /// <param name="position">放出中心の座標（ワールド座標）</param>
    void Emit(const Vector3& position);

    /// <summary>
    /// 発生中のすべてのパーティクルを破棄する
    /// </summary>
    void Clear();

    /// <summary>
    /// 発生中パーティクルのPrimitiveObject一覧を取得する
    /// </summary>
    /// <returns>非所有ポインタ配列</returns>
    std::vector<PrimitiveObject*> GetParticles();

private:
    /// <summary>
    /// 1粒の星型パーティクルの状態を保持する構造体
    /// </summary>
    struct Particle {
        // 描画用の星プリミティブオブジェクト
        std::unique_ptr<PrimitiveObject> obj;
        // 残り生存時間（秒）
        float lifeTime;
        // 初期設定の最大生存時間（秒）
        float maxLifeTime;
        // 移動速度（ワールド単位/秒）
        Vector3 velocity;
        // 現在位置（ワールド座標）
        Vector3 position;
        // Z軸回転角（rad）
        float rotationZ;
        // Z軸回転速度（rad/秒）
        float rotSpeed;
        // 基準拡大率
        Vector3 scale;
    };

    // プリミティブ初期化に使用するDirectX12デバイス（非所有、未設定時はnullptr）
    ID3D12Device* device_ = nullptr;
    // 現在生存中のパーティクル配列
    std::vector<Particle> particles_;
};

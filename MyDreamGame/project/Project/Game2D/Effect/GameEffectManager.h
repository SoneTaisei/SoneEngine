#pragma once
#include "Core/Utility/Matrix4x4.h"
#include "Core/Utility/Vector3.h"
#include <memory>
#include <vector>

class BaseEffect;
class CoinEffect;
class GPUParticleSystem;
class GameCamera;
class ParticleCommon;
class PrimitiveObject;

/// <summary>
/// 2Dゲームシーン内の各種エフェクトおよび環境GPUパーティクル（降雪など）を一括管理するクラス
/// </summary>
class GameEffectManager {
public:
    GameEffectManager();
    ~GameEffectManager();

    /// <summary>
    /// 各種BaseEffectと降雪用GPUParticleSystemを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// エフェクトと降雪パーティクルを更新する（降雪は常にカメラ右端へ追従）
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    /// <param name="isGameActive">ゲームプレイ中としてBaseEffectを更新するか</param>
    /// <param name="camera">追従基準となるゲームカメラ（非所有、nullptr時はCameraManagerを使用）</param>
    void Update(float deltaTime, bool isGameActive, GameCamera* camera);

    /// <summary>
    /// 管理中の3Dエフェクトおよび降雪GPUパーティクルを描画する
    /// </summary>
    /// <param name="particleCommon">GPUパーティクル描画用共通リソース（非所有、nullptr時はパーティクル描画をスキップ）</param>
    /// <param name="viewProjectionMatrix">描画に使用するビュー・プロジェクション行列</param>
    void Draw(ParticleCommon* particleCommon, const Matrix4x4& viewProjectionMatrix);

    /// <summary>
    /// コイン獲得時のエフェクトを指定座標付近に発生させる
    /// </summary>
    /// <param name="playerPosition">発生基準となるプレイヤーのワールド座標</param>
    void EmitCoin(const Vector3& playerPosition);

    /// <summary>
    /// 管理中の全BaseEffectを初期状態へリセットする（リスポーン時など）
    /// </summary>
    void ResetAllEffects();

    const std::vector<std::unique_ptr<BaseEffect>>& GetEffects() const { return effects_; }

    /// <summary>
    /// 管理中の全エフェクトが持つPrimitiveObjectの一覧を取得する（ヒエラルキー・デバッグ表示用）
    /// </summary>
    std::vector<PrimitiveObject*> GetPrimitives() const;

private:
    // 管理中の各種エフェクトインスタンス一覧
    std::vector<std::unique_ptr<BaseEffect>> effects_;
    // コイン獲得エフェクトへのキャッシュ参照（effects_内要素の非所有ポインタ、未初期化時はnullptr）
    CoinEffect* coinEffect_ = nullptr;
    // 背景演出用の降雪GPUパーティクルシステム
    std::unique_ptr<GPUParticleSystem> snowParticle_;
};

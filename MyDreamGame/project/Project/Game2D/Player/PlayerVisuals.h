#include <d3d12.h>
#pragma once
#include <memory>
#include <vector>
#include "GameObject/PrimitiveObject.h"
#include "PlayerConfig.h"
#include "PlayerState.h"

#include "GameObject/Object3D.h"
#include "Component/AnimatorComponent.h"
#include "Core/MathConstants.h"
#include "Effect/BaseEffect/DashDistortionEffect.h"

class GPUParticleSystem;

/// <summary>
/// ジャンプ・走行時に発生する砂ぼこりパーティクルのデータ
/// </summary>
struct DustParticle {
    // パーティクルのワールド座標
    Vector3 position;
    // 移動速度（ワールド単位/秒）
    Vector3 velocity;
    // 経過時間（秒）
    float timer;
    // 生存時間（秒）
    float duration;
    // 発生時の初期サイズ（ワールド単位）
    float startSize;
    // 有効フラグ
    bool active;
};

/// <summary>
/// ゴール演出時に発生する紙吹雪パーティクルのデータ
/// </summary>
struct ConfettiParticle {
    // パーティクルのワールド座標
    Vector3 position;
    // 移動速度（ワールド単位/秒）
    Vector3 velocity;
    // 描画カラー（RGBA）
    Vector4 color;
    // 現在のオイラー角（ラジアン）
    Vector3 rotation;
    // 各軸の回転速度（ラジアン/秒）
    Vector3 rotationSpeed;
    // 経過時間（秒）
    float timer;
    // 生存時間（秒）
    float duration;
    // 描画サイズ（ワールド単位）
    float size;
    // 有効フラグ
    bool active;
};

/// <summary>
/// ダッシュ開始時に発生するリング状エフェクトのデータ
/// </summary>
struct DashRingParticle {
    // リングのワールド座標
    Vector3 position;
    // リングのオイラー角（ラジアン）
    Vector3 rotation;
    // 経過時間（秒）
    float timer;
    // 生存時間（秒）
    float duration;
    // 拡大開始サイズ（ワールド単位）
    float startSize;
    // 拡大終了サイズ（ワールド単位）
    float endSize;
    // 有効フラグ
    bool active;
};

/// <summary>
/// プレイヤーの3Dモデル・アニメーション・各種パーティクル・歪み演出を管理するクラス
/// </summary>
class PlayerVisuals {
public:
    PlayerVisuals();
    ~PlayerVisuals();

    /// <summary>
    /// プリミティブ・3Dモデル・アニメーション・各種パーティクルを初期化する
    /// </summary>
    /// <param name="device">D3D12デバイス（非所有）</param>
    /// <param name="boxPrimitive">汎用ボックスプリミティブ（非所有）</param>
    /// <param name="ringPrimitive">ダッシュリング用プリミティブ（非所有）</param>
    /// <param name="texHandle">プレイヤー・エフェクト用の白テクスチャハンドル</param>
    /// <param name="playerModel">プレイヤーの3Dモデル（非所有、nullptr時はプリミティブのみで描画）</param>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, Primitive* ringPrimitive, uint32_t texHandle, Model* playerModel);

    /// <summary>
    /// JSON定義の壁登り・ダッシュ・ツタ掴まり等のアニメーションを再読み込みする
    /// </summary>
    void ReloadAnimations();

    /// <summary>
    /// プレイヤー状態に合わせてアニメーション・向き・パーティクルを更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void Update(const PlayerState& state, const PlayerParams& params, float deltaTime);

    /// <summary>
    /// プレイヤー本体および有効な各種エフェクトを描画する
    /// </summary>
    void Draw(const PlayerState& state, const PlayerParams& params);

    /// <summary>
    /// ジャンプ・壁キック時の砂ぼこりパーティクルを発生させる
    /// </summary>
    /// <param name="basePos">発生基準位置（ワールド座標）</param>
    /// <param name="dirX">壁キック時の吹き飛び方向（地上ジャンプ時は0.0f）</param>
    void SpawnJumpDust(const Vector3& basePos, float dirX);

    /// <summary>
    /// 走行中の足元砂ぼこりパーティクルを発生させる
    /// </summary>
    /// <param name="basePos">発生基準位置（ワールド座標）</param>
    /// <param name="dirX">プレイヤーの進行方向（+1.0fまたは-1.0f）</param>
    void SpawnRunDust(const Vector3& basePos, float dirX);

    /// <summary>
    /// ゴール演出用の紙吹雪パーティクルを発生させる
    /// </summary>
    /// <param name="pos">発生位置（ワールド座標）</param>
    void SpawnConfetti(const Vector3& pos);

    /// <summary>
    /// ダッシュ開始位置に方向付きのリングエフェクトを3連で発生させる
    /// </summary>
    /// <param name="basePos">発生位置（ワールド座標）</param>
    /// <param name="dashDir">正規化済みのダッシュ方向ベクトル</param>
    void SpawnDashRing(const Vector3& basePos, const Vector3& dashDir);

    /// <summary>
    /// ダッシュ時の空間歪みエフェクトを発生させる
    /// </summary>
    /// <param name="basePos">発生位置（ワールド座標）</param>
    /// <param name="config">歪みシェーダーの設定パラメータ</param>
    void SpawnDashDistortion(const Vector3& basePos, const DashDistortionConfig& config);

    /// <summary>
    /// 指定JSONファイルから死亡時GPUパーティクルを読み込む
    /// </summary>
    void LoadDeathParticle(const std::string& filePath);

    /// <summary>
    /// 指定ワールド座標で死亡時GPUパーティクルを再生する
    /// </summary>
    void SpawnDeathParticle(const Vector3& position);

    /// <summary>
    /// すべてのパーティクルと歪みエフェクトをリセット・消去する
    /// </summary>
    void ClearEffects();

    // --- 表示制御・カプセル化用メソッド ---
    /// <summary>
    /// 向き（+1/-1）に合わせて3DモデルのY/Z回転角を即時リセットする
    /// </summary>
    void ResetRotation(float facingDirectionX);

    /// <summary>
    /// 位置・色・ディゾルブ・スケール・回転を初期状態へリセットする
    /// </summary>
    void ResetVisuals(const Vector3& position, const PlayerParams& params);

    /// <summary>
    /// プリミティブおよび3Dモデルの位置をプレイヤー座標へ同期する
    /// </summary>
    void SyncTransform(const Vector3& position, const PlayerParams& params);

    /// <summary>
    /// リスポーン拡大演出の進行度（0.0〜1.0）に応じた見た目スケールを設定する
    /// </summary>
    void SetRespawnVisual(const Vector3& position, const PlayerParams& params, float scaleProgress);
    void SetColor(const Vector4& color);

    /// <summary>
    /// PlayerParamsのサイズ設定をプリミティブのスケールへ反映する
    /// </summary>
    void SyncSize(const PlayerParams& params);

    const PrimitiveObject* GetPrimitiveObject() const { return primitiveObj_.get(); }
    const Object3D* GetModelObject() const { return modelObj_.get(); }
    const AnimatorComponent* GetAnimator() const { return animator_.get(); }
    const GPUParticleSystem* GetDashAuraParticle() const { return dashAuraParticle_.get(); }

#ifdef USE_IMGUI
    /// <summary>
    /// しがみつきポーズ調整用のImGuiツリーを描画する
    /// </summary>
    void DisplayImGui();
#endif // USE_IMGUI

private:
    // --- 本体・アニメーション ---
    // デバッグ表示およびモデル未設定時のフォールバック用ボックスプリミティブ
    std::unique_ptr<PrimitiveObject> primitiveObj_;
    // プレイヤー表示用の3Dモデルオブジェクト
    std::unique_ptr<Object3D> modelObj_;
    // 3Dモデルのスケルタルアニメーション制御コンポーネント
    std::unique_ptr<AnimatorComponent> animator_;
    // 待機モーションデータ
    Animation idleAnimation_;
    // 歩行モーションデータ
    Animation walkAnimation_;
    // ジャンプ／空中モーションデータ
    Animation jumpAnimation_;
    // 壁登りデフォルトモーションデータ
    Animation wallClimbAnimation_;
    // 壁しがみつき静止モーションデータ
    Animation holdingWallAnimation_;
    // 壁しがみつき移動（登り／降り）モーションデータ
    Animation holdingWallMoveAnimation_;
    // ダッシュモーションデータ
    Animation dashAnimation_;
    // ツタ掴まりモーションデータ
    Animation lvyHoldAnimation_;

    // --- エフェクト描画リソース ---
    // ダッシュリング描画用の共有プリミティブ
    std::unique_ptr<PrimitiveObject> dashRingPrimitive_;
    // 砂ぼこり描画用の共有プリミティブ
    std::unique_ptr<PrimitiveObject> dustPrimitive_;
    // 紙吹雪描画用の共有プリミティブ
    std::unique_ptr<PrimitiveObject> confettiPrimitive_;
    // ダッシュ可能中にまとわせるGPUオーラパーティクル
    std::unique_ptr<GPUParticleSystem> dashAuraParticle_;
    // 死亡時に再生するGPUパーティクル
    std::unique_ptr<GPUParticleSystem> deathParticle_;
    // ダッシュ時の画面歪みポストエフェクト
    std::unique_ptr<DashDistortionEffect> dashDistortionEffect_;

    // 発生中の砂ぼこりパーティクルプール
    std::vector<DustParticle> dustParticles_;
    // 発生中の紙吹雪パーティクルプール
    std::vector<ConfettiParticle> confettiParticles_;
    // 発生中のダッシュリングプール
    std::vector<DashRingParticle> dashRingParticles_;

    // --- 演出・補間状態 ---
    // 点滅などの見た目アニメーション用累積時間（秒）
    float visualTime_ = 0.0f;
    // 現在のモデルY軸回転角（ラジアン）
    float currentRotationY_ = -MathConstants::kHalfPi;
    // 現在のモデルZ軸回転角（ラジアン、ツタの傾き追従用）
    float currentRotationZ_ = 0.0f;
    // 壁しがみつき姿勢への遷移ブレンド係数（0.0〜1.0）
    float climbBlendFactor_ = 0.0f;
    // 壁登りアニメーションの再生時刻（秒）
    float wallClimbAnimTime_ = 0.0f;
    // 壁静止アニメーションの再生時刻（秒）
    float holdingWallAnimTime_ = 0.0f;
    // 壁移動アニメーションの再生時刻（秒）
    float holdingWallMoveAnimTime_ = 0.0f;
    // ダッシュアニメーションの再生時刻（秒）
    float dashAnimTime_ = 0.0f;
    // ツタ掴まりアニメーションの再生時刻（秒）
    float lvyHoldAnimTime_ = 0.0f;

    // しがみつき時の左肩関節の調整回転角（親空間オイラー角 X,Y,Z、ラジアン）
    float debugLArmRot_[3] = { -0.200f, -3.140f, 0.262f };
    // しがみつき時の右肩関節の調整回転角（親空間オイラー角 X,Y,Z、ラジアン）
    float debugRArmRot_[3] = { -0.200f, 3.140f, -0.262f };
    // しがみつき時の左肘関節の調整回転角（親空間オイラー角 X,Y,Z、ラジアン）
    float debugLForeArmRot_[3] = { -0.334f, 0.0f, 0.0f };
    // しがみつき時の右肘関節の調整回転角（親空間オイラー角 X,Y,Z、ラジアン）
    float debugRForeArmRot_[3] = { -0.334f, 0.0f, 0.0f };
    // しがみつき時の腰（Hips）の調整回転角（親空間オイラー角 X,Y,Z、ラジアン）
    float debugHipsRot_[3] = { 0.0f, 0.0f, 0.0f };

    // 弾性イーズイン補間値を計算する（t: 0.0〜1.0）
    float EaseInElastic(float t) const;
};

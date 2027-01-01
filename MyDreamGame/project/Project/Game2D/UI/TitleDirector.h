#pragma once

#include "Component/AnimatorComponent.h"
#include "Core/Utility/Animation.h"
#include "Core/Utility/Structs.h"
#include "GameObject/Object3D.h"
#include "GameObject/PrimitiveObject.h"
#include <array>
#include <d3d12.h>
#include <memory>
#include <vector>

class GameCamera;

/// <summary>
/// タイトル画面におけるガイコツ・3Dタイトルロゴ・動く床・ばねの演出全体を統括するクラス
/// </summary>
class TitleDirector {
public:
    TitleDirector() = default;
    ~TitleDirector() = default;

    /// <summary>
    /// モデル・アニメーション・ギミック用オブジェクトを初期化し、演出を最初から開始する
    /// </summary>
    /// <param name="device">DirectX12デバイス（非所有）</param>
    /// <param name="gameCamera">タイトルシーンで使用するカメラ（非所有、nullptr許容）</param>
    void Initialize(ID3D12Device* device, GameCamera* gameCamera);

    /// <summary>
    /// 演出ステート・文字単体スプリング・ギミック・カメラ揺れを更新する
    /// </summary>
    /// <param name="deltaTime">フレーム経過時間（秒）</param>
    /// <param name="gameCamera">タイトルシーンで使用するカメラ（非所有、nullptr許容）</param>
    void Update(float deltaTime, GameCamera* gameCamera);

    /// <summary>
    /// エディタ停止中に初期レイアウト状態でオブジェクトとカメラを同期更新する
    /// </summary>
    /// <param name="gameCamera">タイトルシーンで使用するカメラ（非所有、nullptr許容）</param>
    void UpdateEditor(GameCamera* gameCamera);

    /// <summary>
    /// タイトル演出で使用するすべての3Dオブジェクトを描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// デバッグ・パラメータ調整用のImGuiを表示する
    /// </summary>
    void DisplayImGui();

    /// <summary>
    /// 演出を最初の状態（左からの登場）へリセットする
    /// </summary>
    void ResetSequence();

    /// <summary>
    /// 管理している3Dモデルオブジェクト一覧を返す（ヒエラルキー表示用）
    /// </summary>
    std::vector<Object3D*> GetObjects() const;

private:
    /// <summary>
    /// タイトル演出の進行フェーズ
    /// </summary>
    enum class Phase {
        kBounceOnTitle, // 左から登場し、タイトル文字を3回バウンド
        kDropToLift,    // 文字右端から下のリフトへ落下・着地
        kMoveOnLift,    // リフトに乗って右から左へ移動
        kJumpToSpring,  // リフトからZ軸奥のばねへ飛び乗る
        kSpringRecoil,  // ばねに衝突して圧縮・反発溜め
        kFlyToScreen,   // 手前側（-Z）へ吹っ飛ぶ
        kStickToScreen  // 画面ガラスに張り付き・揺れ・ズリ落ち後にループ
    };

    /// <summary>
    /// タイトルロゴ1文字ごとのバネ振動状態
    /// </summary>
    struct CharSpringState {
        float offsetY = 0.0f;
        float velocityY = 0.0f;
        float tiltZ = 0.0f;
        float tiltVelocityZ = 0.0f;
        float squash = 0.0f;
        float squashVelocity = 0.0f;
    };

    /// <summary>
    /// タイトル演出パラメータ（ImGuiからリアルタイム調整可能）
    /// </summary>
    struct DirectorParams {
        Vector3 cameraBasePos{0.0f, 0.0f, -15.0f};
        Vector3 logoPos{0.0f, 1.35f, 0.0f};
        Vector3 logoScale{1.05f, 1.05f, 1.05f};
        float charTopOffsetY = 0.48f;

        float skeletonScale = 0.85f;
        float entryStartX = -7.2f;
        float entryStartY = 1.6f;

        std::array<int, 3> bounceCharIndices{1, 5, 10};
        float lastBounceExtraX = 0.18f;
        float bounceHopDuration = 0.48f;
        float bouncePeakHeight = 1.35f;

        Vector3 liftStartPos{3.6f, -1.65f, 0.0f};
        Vector3 liftEndPos{-3.2f, -1.65f, 0.0f};
        Vector3 liftScale{2.0f, 1.0f, 1.0f};
        float dropDuration = 0.58f;
        float dropPeakHeight = 0.95f;
        float liftWaitBeforeMove = 0.12f;
        float liftMoveDuration = 1.35f;

        Vector3 springPos{-2.1f, -0.25f, 6.2f};
        float springScale = 0.50f;
        float jumpToSpringDuration = 0.65f;
        float jumpToSpringPeakY = 1.25f;
        float springRecoilDuration = 0.18f;

        Vector3 screenStickPos{0.20f, -1.08f, -11.2f};
        float flyToScreenDuration = 1.20f;
        float flyToScreenArcY = 1.05f;
        float shakeStrength = 0.06f;
        float shakeDuration = 0.18f;
    };

    static constexpr int kLogoCharCount = 11;

    // --- 各フェーズ更新処理 ---
    void ChangePhase(Phase nextPhase);
    void UpdateBounceOnTitle(float dt);
    void UpdateDropToLift(float dt);
    void UpdateMoveOnLift(float dt);
    void UpdateJumpToSpring(float dt);
    void UpdateSpringRecoil(float dt);
    void UpdateFlyToScreen(float dt);
    void UpdateStickToScreen(float dt);

    // --- 補助演出・ギミック更新 ---
    void UpdateLogoCharSprings(float dt);
    void UpdateLiftReaction(float dt);
    void UpdateSpringAnimation(float dt);
    void UpdateCameraShake(float dt, GameCamera* gameCamera);
    void SyncAllVisuals();

    // --- トリガー・座標計算 ---
    void TriggerCharBounce(int charIndex, float impulseY, float impulseTiltZ);
    void TriggerSpringBounce(float initialAmount, float initialVelocity);
    void SetSkeletonAnim(const Animation* anim, bool loop);
    Vector3 GetLogoCharTopPos(int charIndex) const;
    Vector3 GetSpringFrontHitPos() const;
    Vector3 EvalParabola(const Vector3& start, const Vector3& end, float arcHeight, float t) const;
    void ApplyInitialTransforms();

    // --- 管理オブジェクト ---
    std::unique_ptr<Object3D> skeletonObj_;
    std::unique_ptr<AnimatorComponent> skeletonAnimator_;
    Animation idleAnimation_{};
    Animation walkAnimation_{};
    Animation jumpAnimation_{};
    const Animation* currentSkeletonAnim_ = nullptr;

    std::unique_ptr<Object3D> logoObj_;
    std::unique_ptr<AnimatorComponent> logoAnimator_;
    std::array<CharSpringState, kLogoCharCount> charSprings_{};

    std::unique_ptr<PrimitiveObject> liftObj_;
    std::unique_ptr<Object3D> springObj_;
    std::unique_ptr<PrimitiveObject> springBaseObj_;

    // --- 実行時状態 ---
    DirectorParams params_{};
    Phase phase_ = Phase::kBounceOnTitle;
    float phaseTimer_ = 0.0f;
    int bounceStep_ = 0; // 0:入場→文字1, 1:文字1→2, 2:文字2→3
    bool isPaused_ = false;

    Vector3 skeletonPos_{};
    Vector3 skeletonRot_{};
    Vector3 skeletonScaleVec_{1.0f, 1.0f, 1.0f};
    Vector3 jumpStartPos_{};

    // リフトの着地沈み演出用
    Vector3 liftPos_{};
    float liftBounceY_ = 0.0f;
    float liftBounceVel_ = 0.0f;

    // ばねの伸縮演出用（JumpBlock準拠の減衰振動）
    bool springAnimating_ = false;
    float springAmount_ = 0.0f;
    float springVelocity_ = 0.0f;

    // 画面張り付き後のシェイク演出用
    float shakeTimer_ = 0.0f;
    float shakeDuration_ = 0.0f;
    float shakeStrength_ = 0.0f;
};

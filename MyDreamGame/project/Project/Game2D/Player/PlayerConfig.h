#pragma once
#include "Core/Utility/Structs.h"
#include "Effect/BaseEffect/DashDistortionEffect.h"
#include <string>

/// <summary>
/// プレイヤーの移動・ジャンプ・ダッシュ・コライダー・演出の調整パラメータ構造体
/// </summary>
struct PlayerParams {
    // --- 基本移動・ジャンプ ---
    // 地上／空中の最大水平移動速度（ワールド単位/秒）
    float moveSpeed_ = 5.0f;
    // 地上での水平加速度（ワールド単位/秒^2）
    float groundAcceleration_ = 140.0f;
    // 地上での水平減速度（ワールド単位/秒^2）
    float groundDeceleration_ = 140.0f;
    // 空中での水平加速度（ワールド単位/秒^2）
    float airAcceleration_ = 60.0f;
    // 空中での水平減速度（ワールド単位/秒^2）
    float airDeceleration_ = 32.0f;
    // 向き反転時のモデルY回転補間に要する時間（秒）
    float turnDuration_ = 0.15f;
    // 通常ジャンプの初速（ワールド単位/秒）
    float jumpPower_ = 17.0f;
    // ジャンプキーを離しても上昇カットしない最低時間（秒）
    float minJumpDuration_ = 0.08f;
    // ジャンプキーを離した際の上昇速度減衰倍率（0.0〜1.0）
    float jumpCutMultiplier_ = 0.25f;
    // 下向きの重力加速度（ワールド単位/秒^2、負値）
    float gravity_ = -40.0f;
    // 自然落下時の最大落下速度（ワールド単位/秒、負値）
    float maxFallSpeed_ = -15.0f;

    // --- ダッシュ・スーパージャンプ ---
    // ダッシュの継続時間（秒）
    float dashDuration_ = 0.15f;
    // ダッシュ中の移動速度（ワールド単位/秒）
    float dashSpeed_ = 15.0f;
    // ダッシュ終了時に上方向へ残す最大速度（ワールド単位/秒）
    float dashEndUpwardVelocity_ = 10.0f;
    // ダッシュ終了時の水平速度保持率
    float dashEndInertiaRatio_ = 1.0f;
    // 地上でダッシュ慣性を減衰させるレート（ワールド単位/秒^2）
    float dashInertiaDecayGround_ = 35.0f;
    // 空中でダッシュ慣性を減衰させるレート（ワールド単位/秒^2）
    float dashInertiaDecayAir_ = 16.0f;
    // ダッシュジャンプ時の通常ジャンプ力に対する倍率
    float dashJumpPowerMult_ = 0.75f;
    // ダッシュジャンプ時に水平速度へ加算するボーナス速度（ワールド単位/秒）
    float dashJumpBonusSpeed_ = 5.0f;
    // ダッシュジャンプ時のダッシュ速度に対する水平倍率
    float dashJumpSpeedMult_ = 1.15f;
    // ダッシュ終了後でもスーパージャンプを受け付ける猶予時間（秒）
    float dashJumpWindow_ = 0.15f;
    // ダッシュジャンプ発動時に空中ダッシュ回数を回復するか
    bool dashJumpRefreshDash_ = true;

    // --- 表示カラー ---
    // 通常状態（ダッシュ可能時）のプレイヤーカラー（RGBA）
    Vector4 colorNormal_ = { 0.2f, 0.6f, 1.0f, 1.0f };
    // ダッシュ中またはダッシュ不可時のプレイヤーカラー（RGBA）
    Vector4 colorDashed_ = { 1.0f, 1.0f, 1.0f, 1.0f };

    // --- 壁アクション・ツタ ---
    // 壁キック後の水平速度補間時間（秒）
    float wallJumpDuration_ = 0.5f;
    // 壁キックの初速（X:水平跳ね返り、Y:上昇、ワールド単位/秒）
    Vector2 wallJumpPower_ = { 8.0f, 12.0f };
    // 壁キック直後に壁方向への入力をロックする時間（秒）
    float wallJumpDirLockDuration_ = 0.4f;
    // 壁ずり落ち時の最大落下速度（ワールド単位/秒、負値）
    float wallSlideSpeed_ = -2.0f;
    // 壁登り・降り時の垂直移動速度（ワールド単位/秒）
    float wallClimbSpeed_ = 5.0f;
    // 壁ジャンプ後に再び壁掴み判定を行わない猶予時間（秒）
    float wallClingReleaseDuration_ = 0.5f;
    // 崖登り着地後に移動・ジャンプを停止する時間（秒）
    float climbLandingDuration_ = 0.2f;
    // ツタ掴まり時のモデル位置オフセット（ローカル空間、X:前後, Y:上下, Z:奥行き）
    Vector3 vineHoldOffset_ = { -0.35f, -0.10f, 0.0f };

    // --- コライダーサイズ・オフセット ---
    // 見た目基準のプレイヤー半幅（ワールド単位）
    float halfWidth_ = 0.4f;
    // 見た目基準および足元原点合わせ用の半高（ワールド単位）
    float halfHeight_ = 0.8f;
    // 胴体コライダーの半幅（ワールド単位）
    float bodyHalfWidth_ = 0.28f;
    // 胴体コライダーの半高（ワールド単位）
    float bodyHalfHeight_ = 0.38f;
    // プレイヤー基準位置からの胴体コライダーYオフセット（ワールド単位）
    float bodyOffsetY_ = -0.35f;
    // 壁掴み中に胴体コライダーの下端を縮める量（ワールド単位）
    float bodyWallBottomShrink_ = 0.20f;
    // 頭コライダーの半幅（ワールド単位）
    float headHalfWidth_ = 0.28f;
    // 頭コライダーの半高（ワールド単位）
    float headHalfHeight_ = 0.28f;
    // プレイヤーの向きに応じた頭コライダーXオフセット（ワールド単位）
    float headOffsetX_ = 0.0f;
    // プレイヤー基準位置からの頭コライダーYオフセット（ワールド単位）
    float headOffsetY_ = 0.31f;
    // 壁掴み中に頭コライダーを壁から反対側へ逃がすXオフセット（ワールド単位）
    float headWallOffsetX_ = 0.15f;

    // --- 演出・リスポーン ---
    // 死亡ノックバック開始からフェード開始までの時間（秒）
    float deathDuration_ = 0.175f;
    // 死亡時に再生するGPUパーティクルのJSONファイルパス
    std::string deathParticlePath_ = "resources/json/shared/Particle/dethParticle.json";
    // リスポーン拡大演出の所要時間（秒）
    float respawnDuration_ = 0.5f;
    // ゴール到達後、クリア状態へ移行するまでの待機時間（秒）
    float goalWaitTime_ = 2.0f;
    // 走行時の砂ぼこり発生間隔（秒）
    float runDustInterval_ = 0.1f;

    // --- スタミナ・エフェクト ---
    // スタミナ最大値
    float maxStamina_ = 110.0f;
    // 壁張り付き維持時のスタミナ消費速度（消費量/秒）
    float staminaConsumeCling_ = 10.0f;
    // 壁上り中のスタミナ消費速度（消費量/秒）
    float staminaConsumeClimb_ = 45.0f;
    // 壁張り付きからの真上ジャンプ1回あたりのスタミナ消費量
    float staminaConsumeJump_ = 27.5f;
    // スタミナ低下・疲労時の警告点滅カラー（RGBA）
    Vector4 colorTired_ = { 0.8f, 0.2f, 0.2f, 1.0f };
    // ダッシュ時の画面歪みエフェクト設定
    DashDistortionConfig dashDistortion_{};
};

/// <summary>
/// PlayerParamsのJSONファイルへの保存・読み込みを行うユーティリティクラス
/// </summary>
class PlayerConfig {
public:
    /// <summary>
    /// プレイヤーパラメータをJSONファイルへ保存する
    /// </summary>
    static void Save(const PlayerParams& params, const std::string& filepath);

    /// <summary>
    /// JSONファイルからプレイヤーパラメータを読み込む（ファイルが存在しない場合は何もしない）
    /// </summary>
    static void Load(PlayerParams& params, const std::string& filepath);
};

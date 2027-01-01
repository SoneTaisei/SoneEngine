#pragma once
#include "Core/Utility/Structs.h"

/// <summary>
/// プレイヤーの物理状態・アクション状態・スコア等を保持する構造体
/// </summary>
struct PlayerState {
    // --- 足場・移動プラットフォーム ---
    // 現在上に乗っている移動足場のコライダー（非所有、接地していないときはnullptr）
    class ColliderComponent* standingPlatformCollider_ = nullptr;
    // 現在接触／掴まっている移動壁のコライダー（非所有、未接触時はnullptr）
    class ColliderComponent* wallPlatformCollider_ = nullptr;

    // プレイヤー中心のワールド座標
    Vector3 position_ = { 2.0f, 5.0f, 0.0f };
    // 現在の移動速度（ワールド単位/秒）
    Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
    // 動く足場の上に乗っているか
    bool isOnMovingPlatform_ = false;
    // 現在乗っている足場の移動速度（ワールド単位/秒）
    Vector3 platformVelocity_ = { 0.0f, 0.0f, 0.0f };
    // ジャンプ慣性引き継ぎ用に直近で乗っていた足場・壁の速度（ワールド単位/秒）
    Vector3 recentPlatformVelocity_ = { 0.0f, 0.0f, 0.0f };
    // 現在接触している壁足場の移動速度（ワールド単位/秒）
    Vector3 wallPlatformVelocity_ = { 0.0f, 0.0f, 0.0f };
    // 動く足場から離れた直後でも慣性を引き継ぐための猶予タイマー（秒）
    float platformInertiaTimer_ = 0.0f;
    // ばねや足場慣性による水平方向の外部速度（ワールド単位/秒）
    float externalVelocityX_ = 0.0f;
    // 外部水平速度の減衰トータル時間（秒）
    float externalVelocityDuration_ = 0.5f;
    // 外部水平速度の残り減衰タイマー（秒）
    float externalVelocityTimer_ = 0.0f;
    // 減衰開始時点の外部水平初速（ワールド単位/秒）
    float initialExternalVelocityX_ = 0.0f;
    // 直近に乗っていた移動足場から取得した慣性持続時間（秒）
    float lastPlatformInertiaTime_ = 0.5f;

    // --- 接地・ダッシュ・ジャンプ ---
    // 足元が地面または足場に接地しているか
    bool isOnGround_ = false;
    // 空中ダッシュが使用可能か
    bool canDash_ = true;
    // 現在ダッシュ中か
    bool isDashing_ = false;
    // 現在のダッシュ経過時間（秒）
    float dashTimer_ = 0.0f;
    // ダッシュ終了後の水平慣性が残っているか
    bool hasDashInertia_ = false;
    // スーパージャンプ（ダッシュジャンプ）を受け付ける残り猶予タイマー（秒）
    float dashJumpWindowTimer_ = 0.0f;
    // 直前のダッシュX方向（1.0f: 右, -1.0f: 左, 0.0f: 上下のみ）
    float lastDashDirX_ = 0.0f;
    // プレイヤーの向き（1.0f: 右, -1.0f: 左）
    float facingDirectionX_ = 1.0f;
    // ジャンプ先行入力を保持する残りタイマー（秒）
    float jumpBufferTimer_ = 0.0f;
    // 接地解除後も地上ジャンプを許可するコヨーテタイム残り時間（秒）
    float coyoteTimer_ = 0.0f;
    // 上昇中かつ可変ジャンプカット判定が有効な状態か
    bool isJumping_ = false;
    // ジャンプキーを離してもカットしない最低上昇残り時間（秒）
    float minJumpTimer_ = 0.0f;

    // --- 壁アクション・ツタ ---
    // 胴体が右側の壁に接触しているか
    bool isTouchingWallRight_ = false;
    // 胴体が左側の壁に接触しているか
    bool isTouchingWallLeft_ = false;
    // 1フレーム前に右側の壁へ接触していたか
    bool wasTouchingWallRight_ = false;
    // 1フレーム前に左側の壁へ接触していたか
    bool wasTouchingWallLeft_ = false;
    // 壁キック後の水平速度補間残り時間（秒）
    float wallJumpTimer_ = 0.0f;
    // 壁キック後に壁側への入力を制限する残り時間（秒）
    float wallJumpDirLockTimer_ = 0.0f;
    // 実行中のダッシュ速度ベクトル（ワールド単位/秒）
    Vector3 dashVelocity_ = {0.0f, 0.0f, 0.0f};
    // 入力制限中にロックされている壁側の向き（1.0f: 右, -1.0f: 左, 0.0f: 未ロック）
    float lockedDirectionX_ = 0.0f;
    // 壁に沿ってずり落ちている状態か
    bool isWallSliding_ = false;
    // 壁につかまり（しがみつき）状態か
    bool isWallClinging_ = false;
    // 1フレーム前に壁スライドまたは壁つかまり姿勢だったか
    bool wasWallPose_ = false;
    // 壁ジャンプ後に壁つかまり判定を抑止する残り時間（秒）
    float wallClingReleaseTimer_ = 0.0f;

    // --- 進行・リスポーン・演出 ---
    // 死亡状態か
    bool isDead_ = false;
    // 死亡演出の経過タイマー（秒）
    float deathTimer_ = 0.0f;
    // ステージ開始時の初期スポーン座標（ワールド座標）
    Vector3 startPosition_ = { 2.0f, 5.0f, 0.0f };
    // 直近のチェックポイント（ルームリスポーン）座標（ワールド座標）
    Vector3 lastCheckpointPosition_ = { 2.0f, 5.0f, 0.0f };
    // チェックポイント通過時点のスコア（リスポーン時の復元用）
    int checkpointScore_ = 0;
    // 現在滞在中のルームインデックス（未所属時は-1）
    int currentRoomIndex_ = -1;
    // リスポーン演出中か
    bool isRespawning_ = false;
    // リスポーン演出の経過タイマー（秒）
    float respawnTimer_ = 0.0f;
    // ゴール到達状態か
    bool isGoal_ = false;
    // ゴール到達後の経過タイマー（秒）
    float goalTimer_ = 0.0f;
    // 現在の取得スコア（コイン数等）
    int score_ = 0;
    // 走行時の砂ぼこり発生用インターバルタイマー（秒）
    float runDustTimer_ = 0.0f;
    // スタック検知用の経過タイマー（秒）
    float stuckTimer_ = 0.0f;
    // バグ・スタック検知用に保持する前フレームのワールド座標
    Vector3 prevPositionForBugCheck_ = { 0.0f, 0.0f, 0.0f };
    // 壁めり込み継続時間の監視タイマー（秒）
    float inWallTimer_ = 0.0f;
    // 現在の残りスタミナ値
    float stamina_ = 110.0f;
    // スタミナ切れによる疲労状態か
    bool isExhausted_ = false;
    // ばねヒット直後の左右入力無効残りタイマー（秒）
    float springControlDisableTimer_ = 0.0f;
    // ヒットストップ用の残り停止タイマー（秒）
    float hitstopTimer_ = 0.0f;
    // 崖（壁）登りを行っていた直近の猶予タイマー（秒）
    float climbingUpTimer_ = 0.0f;
    // 崖登り着地後の硬直残りタイマー（秒）
    float climbLandingTimer_ = 0.0f;
    // ツタに掴まっているかどうかのフラグ
    bool isGrabbingVine_ = false;
    // 掴まっているツタの傾き角度（ラジアン）
    float vineAngle_ = 0.0f;
};

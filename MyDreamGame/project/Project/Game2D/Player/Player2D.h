#pragma once
#include "PlayerConfig.h"
#include "PlayerInput.h"
#include "../AutoDebug/AutoPlayBridge.h"
#include "PlayerPhysics.h"

#include "Component/IComponent.h"
#include "Core/TimeManager.h"
#include "GameObject/PrimitiveObject.h"
#include "PlayerState.h"
#include "PlayerVisuals.h"
#include "Resource/Primitive/PrimitiveManager.h"
#include "States/IPlayerState.h"

// 前方宣言
class MapChip2D;
class GameCamera;
class ColliderComponent;
class PlayerNormalState;
class PlayerDeadState;
class PlayerRespawnState;
class PlayerGoalState;

/// <summary>
/// 2Dスクロールゲーム用プレイヤークラス
/// Componentシステムに対応
/// </summary>
class Player2D : public IComponent {

public:


    // --- 状態取得 ---
    const PlayerState &GetState() const { return state_; }

    // --- 通常移動・部屋管理用 ---
    /// <summary>
    /// 死亡・ゴール・リスポーン・ツタ掴まり等のアクション状態フラグをリセットする
    /// </summary>
    void ResetActionFlags();

    /// <summary>
    /// 壁ジャンプ後の補間タイマーを減算する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void UpdateWallJumpTimer(float deltaTime);

    /// <summary>
    /// 現在の入力とパラメータを用いて物理演算を1ステップ進める
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void UpdatePhysics(float deltaTime);
    void SetCurrentRoomIndex(int roomIndex) { state_.currentRoomIndex_ = roomIndex; }

    /// <summary>
    /// 地上走行中の砂ぼこりエフェクト発生タイマーを更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void UpdateRunDust(float deltaTime);

    /// <summary>
    /// ダッシュ可否に応じたプレイヤーの描画色を更新する
    /// </summary>
    void UpdateVisualColor();

    // --- 死亡ステート用 ---
    /// <summary>
    /// 死亡演出を開始し、ノックバック初速・スローモーション・死亡パーティクルを設定する
    /// </summary>
    /// <param name="isFallDeath">落下死の場合はtrue、トゲ等による接触死はfalse</param>
    void StartDeathSequence(bool isFallDeath);

    /// <summary>
    /// 死亡中のノックバック移動と経過タイマーを更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void UpdateDeathKnockback(float deltaTime);

    /// <summary>
    /// 指定ワールド座標へプレイヤーを復帰させ、物理慣性とエフェクトを初期化する
    /// </summary>
    /// <param name="respawnPos">復帰先のワールド座標</param>
    void RespawnAt(const Vector3 &respawnPos);
    void SetCheckpoint(const Vector3& pos, int score) { state_.lastCheckpointPosition_ = pos; state_.checkpointScore_ = score; }
    const Vector3& GetCheckpointPosition() const { return state_.lastCheckpointPosition_; }
    int GetCheckpointScore() const { return state_.checkpointScore_; }

    /// <summary>
    /// スコアを最後に記録したチェックポイント時点の値に戻す
    /// </summary>
    void RestoreCheckpointScore() { state_.score_ = state_.checkpointScore_; }
    float GetDeathTimer() const { return state_.deathTimer_; }

    // --- リスポーンステート用 ---
    /// <summary>
    /// リスポーン演出を開始し、タイマー・スタミナ・見た目を初期化する
    /// </summary>
    void StartRespawnSequence();
    void UpdateRespawnTimer(float deltaTime) { state_.respawnTimer_ += deltaTime; }

    /// <summary>
    /// リスポーン演出の完了処理を行い、通常スケールへ確定させる
    /// </summary>
    void FinishRespawn();
    float GetRespawnTimer() const { return state_.respawnTimer_; }

    // --- ゴールステート用 ---
    /// <summary>
    /// ゴール演出を開始し、速度停止と紙吹雪発生を行う
    /// </summary>
    void StartGoalSequence();

    /// <summary>
    /// ゴール待機タイマーを進め、速度をゼロに維持する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void UpdateGoalTimer(float deltaTime);
    float GetGoalTimer() const { return state_.goalTimer_; }
    PlayerVisuals &GetVisuals() { return visuals_; }
    PlayerPhysics &GetPhysics() { return physics_; }
    const InputState &GetCurrentInput() const { return currentInput_; }
    Player2D();
    ~Player2D() override;

    /// <summary>
    /// パラメータ読込、モデル・エフェクト・コライダー初期化を行う
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// IComponent基底の更新（現在は未使用、UpdateWithMapを使用する）
    /// </summary>
    void Update() override;

    /// <summary>
    /// コライダーを同期してプレイヤー本体およびエフェクトを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// デバッグ調整用のImGuiパラメータウィンドウを描画する
    /// </summary>
    void DisplayImGui() override;
#ifdef USE_IMGUI
    /// <summary>
    /// ダッシュ歪みエフェクト設定用のImGui項目を描画する
    /// </summary>
    void DisplayDashDistortionImGui();

    /// <summary>
    /// 死亡パーティクル選択・テスト再生用のImGui項目を描画する
    /// </summary>
    void DisplayDeathParticleImGui();
#endif // USE_IMGUI

    // TODO: Mapは別途シーンかServiceLocator等から取得するように変更するまでの暫定
    /// <summary>
    /// マップ情報を参照して入力・ステート・見た目・トランスフォームを更新する
    /// </summary>
    /// <param name="map">当たり判定やルーム情報の参照先マップ</param>
    /// <param name="isTransitioning">ルーム遷移スライド中ならtrue（物理・操作を停止）</param>
    /// <param name="canControl">プレイヤー入力を許可する場合はtrue</param>
    void UpdateWithMap(MapChip2D &map, bool isTransitioning = false, bool canControl = true);

    // --- 速度・状態操作 ---
    void SetVelocity(const Vector3 &velocity) {
        state_.velocity_ = velocity;
        state_.isJumping_ = false;
        state_.minJumpTimer_ = 0.0f;
    }
    Vector3 GetVelocity() const { return state_.velocity_; }
    void SetExternalVelocityX(float velX) { state_.externalVelocityX_ = velX; }
    void SetIsOnGround(bool state) { state_.isOnGround_ = state; }

    /// <summary>
    /// 空中ダッシュの残回数を回復する
    /// </summary>
    void RefillDash() { state_.canDash_ = true; }

    /// <summary>
    /// 実行中のダッシュを中断し、ダッシュタイマーをリセットする
    /// </summary>
    void CancelDash() {
        state_.isDashing_ = false;
        state_.dashTimer_ = 0.0f;
    }

    /// <summary>
    /// スタミナを最大値まで回復し、疲労状態を解除する
    /// </summary>
    void RefillStamina() {
        state_.stamina_ = params_.maxStamina_;
        state_.isExhausted_ = false;
    }
    bool CanDash() const { return state_.canDash_; }
    bool IsExhausted() const { return state_.isExhausted_; }
    float GetStamina() const { return state_.stamina_; }

    /// <summary>
    /// 指定時間だけ物理演算・入力を停止するヒットストップを設定する
    /// </summary>
    /// <param name="duration">停止時間（秒）</param>
    void ApplyHitstop(float duration) { state_.hitstopTimer_ = duration; }

    /// <summary>
    /// ばね等のギミック接触直後の左右入力無効時間を設定する
    /// </summary>
    /// <param name="duration">無効時間（秒）</param>
    void SetSpringControlDisable(float duration) { state_.springControlDisableTimer_ = duration; }

    /// <summary>
    /// ツタ掴まり状態を設定し、ジャンプや壁掴みフラグを整える
    /// </summary>
    void SetIsGrabbingVine(bool grabbing) {
        state_.isGrabbingVine_ = grabbing;
        if (grabbing) {
            state_.isJumping_ = false;
            state_.minJumpTimer_ = 0.0f;
            state_.isWallClinging_ = false;
            state_.isWallSliding_ = false;
        } else {
            state_.vineAngle_ = 0.0f;
        }
    }
    bool IsGrabbingVine() const { return state_.isGrabbingVine_; }
    void SetVineAngle(float angle) { state_.vineAngle_ = angle; }

    bool IsDashing() const { return state_.isDashing_; }
    const Vector3 &GetDashVelocity() const { return state_.dashVelocity_; }

    const Vector3 &GetPosition() const { return state_.position_; }
    void SetPosition(const Vector3 &pos) { state_.position_ = pos; }
    const Vector3 &GetStartPosition() const { return state_.startPosition_; }

    void SetCamera(GameCamera *camera) { camera_ = camera; }
    GameCamera *GetCamera() const { return camera_; }

    /// <summary>
    /// マップ上の初期位置（kPlayerSpawn）を検索してプレイヤー座標を初期化する
    /// </summary>
    void FindSpawnPoint(const MapChip2D &map);

    const PrimitiveObject *GetPrimitiveObject() const { return visuals_.GetPrimitiveObject(); }
    const Object3D *GetModelObject() const { return visuals_.GetModelObject(); }
    const AnimatorComponent *GetAnimator() const { return visuals_.GetAnimator(); }

    int GetScore() const { return state_.score_; }
    void SetScore(int score) { state_.score_ = score; }

    // --- ブロック接触コールバック ---
    /// <summary>
    /// プレイヤーを死亡状態へ遷移させる
    /// </summary>
    /// <param name="isFallDeath">落下死の場合はtrue、トゲ等の接触死はfalse</param>
    void Kill(bool isFallDeath = false);

    /// <summary>
    /// プレイヤーをゴール状態へ遷移させる
    /// </summary>
    void ReachGoal();
    void AddScore(int score) {
        state_.score_ += score;
    }

    /// <summary>
    /// 現在のアクションステートを切り替える
    /// </summary>
    /// <param name="nextState">遷移先ステート（所有権を移譲）</param>
    void ChangeState(std::unique_ptr<IPlayerState> nextState);
    IPlayerState *GetCurrentState() const { return currentState_.get(); }

    /// <summary>
    /// ゴール後の待機演出が完了したか判定する
    /// </summary>
    bool IsGoalComplete() const { return state_.isGoal_ && state_.goalTimer_ >= params_.goalWaitTime_; }

    /// <summary>
    /// リプレイのループやシーク時に速度・フラグ・見た目・ステートを初期位置へリセットする
    /// </summary>
    /// <param name="initPos">初期スポーンのワールド座標</param>
    void ResetState(const Vector3 &initPos);

    /// <summary>
    /// 発生中のパーティクルや歪みエフェクトをすべて消去する
    /// </summary>
    void ClearEffects() { visuals_.ClearEffects(); }

    /// <summary>
    /// JSON定義のプレイヤーアニメーションを再読み込みする
    /// </summary>
    void ReloadAnimations() { visuals_.ReloadAnimations(); }

    /// <summary>
    /// 胴体と頭を合わせたプレイヤー全体のAABBを取得する（ワールド座標系）
    /// </summary>
    AABB2D GetAABB() const;

    /// <summary>
    /// 胴体コライダー用のAABBを取得する（ワールド座標系）
    /// </summary>
    AABB2D GetBodyAABB() const;

    /// <summary>
    /// 頭コライダー用のAABBを取得する（ワールド座標系）
    /// </summary>
    AABB2D GetHeadAABB() const;

    /// <summary>
    /// 現在の位置・姿勢から胴体および頭のColliderComponentのAABBを同期する
    /// </summary>
    void SyncCollider();
    bool IsDead() const { return state_.isDead_; }
    bool IsRespawning() const { return state_.isRespawning_; }
    bool IsGoal() const { return state_.isGoal_; }
    const PlayerParams &GetParams() const { return params_; }

private:
    // JSONで調整・保存されるプレイヤー物理／演出パラメータ
    PlayerParams params_;

    // プレイヤーの現在位置・速度・アクション状態データ
    PlayerState state_;
    // 3Dモデル・アニメーション・パーティクル描画管理
    PlayerVisuals visuals_;
    // キーボード・ゲームパッドの入力取得クラス
    PlayerInput input_;
    // 自動プレイ（AIデバッグ）の入力連携ブリッジ
    AutoPlayBridge autoPlayBridge_;
    // 今フレームで確定した論理入力状態
    InputState currentInput_;
    // 移動・ジャンプ・ダッシュ・衝突解決を統括する物理演算クラス
    PlayerPhysics physics_;

    // 現在のアクションステート（ポリモーフィズム管理）
    std::unique_ptr<IPlayerState> currentState_;

    // 画面揺れやフェード中心UV計算に使用するゲームカメラ（非所有、未設定時はnullptr）
    GameCamera *camera_ = nullptr;
    // GameObjectに紐づく胴体用コライダー（非所有、未設定時はnullptr）
    ColliderComponent *bodyCollider_ = nullptr;
    // GameObjectに紐づく頭用コライダー（非所有、未設定時はnullptr）
    ColliderComponent *headCollider_ = nullptr;
};

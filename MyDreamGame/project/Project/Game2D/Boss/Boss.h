#pragma once
#include "BossConfig.h"
#include "BossStates.h"
#include "Core/Utility/Structs.h"
#include "Core/Utility/Vector3.h"
#include "GameObject/PrimitiveObject.h"
#include "State/StateMachine.h"
#include <memory>
#include <vector>

class GameCamera;
class Player2D;
class MapChip2D;
class PostEffectEditor;

/// <summary>
/// 画面左から右へ突進する白色球体ボス
/// </summary>
class Boss {
public:
    /// <summary>
    /// カメラから算出した現在の画面ワールド境界
    /// </summary>
    struct ScreenBounds {
        // 画面左端のワールドX座標
        float left = -10.0f;
        // 画面右端のワールドX座標
        float right = 10.0f;
        // 画面下端のワールドY座標
        float bottom = -5.625f;
        // 画面上端のワールドY座標
        float top = 5.625f;
        // 境界値がカメラから正常に算出済みか
        bool valid = false;
    };

    /// <summary>
    /// 突進中に生成される残像エフェクト1個分のデータ
    /// </summary>
    struct TrailGhost {
        // 残像のワールド座標
        Vector3 position{};
        // 残像のスケール
        Vector3 scale{};
        // 残像のRGBAカラー
        Vector4 color{};
        // 生成からの経過時間（秒）
        float timer = 0.0f;
        // 残像が消滅するまでの寿命（秒）
        float duration = 0.25f;
    };

    /// <summary>
    /// 突進予告線（雷型ライン）を構成する1線分のデータ
    /// </summary>
    struct LightningSegment {
        // 線分の始点ワールド座標
        Vector3 start{};
        // 線分の終点ワールド座標
        Vector3 end{};
        // 主軸から枝分かれしたサブ線分か
        bool isBranch = false;
    };

    Boss();
    ~Boss();

    /// <summary>
    /// 球体・予告線プリミティブとジャスト回避用ポストエフェクトを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// ゲームプレイ中のボスAI・状態遷移・当たり判定・演出を更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    /// <param name="isActive">ゲームプレイ中としてボスを更新するか</param>
    /// <param name="camera">現在のゲームカメラ（非所有、nullptr許容）</param>
    /// <param name="player">対象プレイヤー（非所有、nullptr許容）</param>
    /// <param name="map">設定同期元のマップデータ（非所有、nullptr許容）</param>
    void Update(float deltaTime, bool isActive, GameCamera* camera, Player2D* player, MapChip2D* map);

    /// <summary>
    /// エディタ停止中のプレビュー表示・設定同期を更新する
    /// </summary>
    /// <param name="camera">現在のゲームカメラ（非所有、nullptr許容）</param>
    /// <param name="map">設定同期元のマップデータ（非所有、nullptr許容）</param>
    void UpdateEditor(GameCamera* camera, MapChip2D* map);

    /// <summary>
    /// ボス本体・残像・雷型予告線を描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// ImGuiによるボス設定・状態デバッグUIを描画する
    /// </summary>
    void DisplayImGui();

    /// <summary>
    /// 演出やステートをリセットし、画面左外の待機追従状態へ戻す
    /// </summary>
    /// <param name="camera">境界再計算に使用するカメラ（非所有、nullptr許容）</param>
    void Reset(GameCamera* camera = nullptr);

    /// <summary>
    /// デバッグ・テスト用に現在の高さで即座に突進予兆へ移行する
    /// </summary>
    void TriggerDashNow();

    /// <summary>
    /// 現在のステートを指定したステートへ切り替える
    /// </summary>
    void ChangeState(std::unique_ptr<IBossState> nextState);

    /// <summary>
    /// 現在実行中のステートを取得する
    /// </summary>
    IBossState* GetCurrentState() const;

    // --- ステートクラスから参照・操作する公開インターフェース ---
    const BossConfig& GetConfig() const { return activeConfig_; }
    const ScreenBounds& GetScreenBounds() const { return screenBounds_; }
    const Vector3& GetPosition() const { return position_; }
    void SetPosition(const Vector3& pos) { position_ = pos; }
    float GetLockedDashY() const { return lockedDashY_; }
    void SetLockedDashY(float y) { lockedDashY_ = y; }
    float GetPlayerY() const { return playerY_; }
    void SetVisualColor(const Vector4& color) { currentColor_ = color; }
    void SetVisualScaleMultiplier(const Vector3& mult) { scaleMultiplier_ = mult; }
    void SetVisualOffset(const Vector3& offset) { visualOffset_ = offset; }

    /// <summary>
    /// カラー・スケール倍率・表示オフセットの見た目補正を初期状態に戻す
    /// </summary>
    void ResetVisualModifiers();

    /// <summary>
    /// 現在位置に突進残像を1つ生成する
    /// </summary>
    void SpawnTrailGhost();
    void ClearTrailGhosts() { trailGhosts_.clear(); }

    /// <summary>
    /// 現在のカメラにカメラシェイクを発生させる
    /// </summary>
    /// <param name="strength">揺れの強さ</param>
    /// <param name="duration">揺れの持続時間（秒）</param>
    void TriggerCameraShake(float strength, float duration);

    // --- ジャスト回避用タイムスケール管理 ---
    void SetJustDodgeTriggeredThisDash(bool triggered) { justDodgeTriggeredThisDash_ = triggered; }

    /// <summary>
    /// ジャスト回避で変更したタイムスケールを通常速度 (1.0) へ戻す
    /// </summary>
    void RestoreTimeScale();

    // --- 待機時の画面左端X・左画面外X・右画面外X・下画面外Yの算出 ---
    /// <summary>
    /// 画面左端での待機ワールドX座標を算出する
    /// </summary>
    float GetWaitX() const;

    /// <summary>
    /// 左画面外の退避ワールドX座標を算出する
    /// </summary>
    float GetOffscreenLeftX() const;

    /// <summary>
    /// 右画面外抜け判定用のワールドX座標を算出する
    /// </summary>
    float GetOffscreenRightX() const;

    /// <summary>
    /// 下画面外落ち判定用のワールドY座標を算出する
    /// </summary>
    float GetOffscreenBottomY() const;

    /// <summary>
    /// ワールドY座標が画面上下端からはみ出ないようクランプする
    /// </summary>
    float ClampYToScreen(float y) const;

private:
    ScreenBounds ComputeScreenBounds(GameCamera* camera) const;
    void SyncFromMap(MapChip2D* map);
    void UpdateVisuals(float deltaTime);
    void UpdateLightning(float deltaTime);
    void RebuildLightningSegments(float startX, float endX, float y, float z);
    void CheckPlayerCollision(Player2D* player, GameCamera* camera);
    void UpdateJustDodge(Player2D* player);
    void UpdateJustDodgePostEffect(float unscaledDeltaTime);
    void RestoreJustDodgePostEffect();

private:
    // ボス本体の球体描画プリミティブ
    std::unique_ptr<PrimitiveObject> spherePrim_;
    // 雷型予告線の描画プリミティブ
    std::unique_ptr<PrimitiveObject> lightningPrim_;
    // ジャスト回避演出用のポストエフェクト設定
    std::unique_ptr<PostEffectEditor> justDodgePostEffect_;
    // ボスの行動状態を管理するステートマシン
    StateMachine<Boss> stateMachine_;

    // 現在有効なボス設定パラメータ
    BossConfig activeConfig_{};
    // マップ設定側のBossConfigと同期するための参照（非所有、未設定時はnullptr）
    BossConfig* linkedMapConfig_ = nullptr;

    // 現在の画面ワールド境界
    ScreenBounds screenBounds_{};
    // ボス中心のワールド座標
    Vector3 position_ = {-12.0f, 0.0f, 0.0f};
    // 予兆振動などの一時的な見た目オフセット（ワールド単位）
    Vector3 visualOffset_ = {0.0f, 0.0f, 0.0f};
    // 潰れ・引き伸ばし演出用のスケール倍率
    Vector3 scaleMultiplier_ = {1.0f, 1.0f, 1.0f};
    // 現在の描画RGBAカラー
    Vector4 currentColor_ = {1.0f, 1.0f, 1.0f, 1.0f};
    // 突進開始時に固定された目標ワールドY座標
    float lockedDashY_ = 0.0f;
    // 直近で取得したプレイヤーのワールドY座標
    float playerY_ = 0.0f;
    // 待機中の浮遊アニメーション用累積時間（秒）
    float bobTimer_ = 0.0f;

    // 現在描画対象として表示されているか
    bool isVisible_ = false;
    // 現在のルームでボス出現が許可されているか
    bool isRoomAllowed_ = true;
    // 前フレームでアクティブ更新が行われていたか（開始時リセット判定用）
    bool wasActive_ = false;
    // 前フレームでプレイヤーが死亡またはリスポーン中だったか（復帰時リセット判定用）
    bool wasPlayerDeadOrRespawning_ = false;

    // 現在フレームで使用中のゲームカメラ（非所有、未設定時はnullptr）
    GameCamera* currentCamera_ = nullptr;
    // 生成中の突進残像リスト
    std::vector<TrailGhost> trailGhosts_;

    // --- ジャスト回避状態 ---
    // ボス側が現在タイムスケールをスロー変更中か
    bool isManagingTimeScale_ = false;
    // 今回の突進中に既にジャスト回避が発動済みか
    bool justDodgeTriggeredThisDash_ = false;
    // ジャスト回避スローの経過実時間タイマー（秒、非スケール時間）
    float justDodgeRealTimer_ = 0.0f;
    // ジャスト回避用ポストエフェクトの読み込みに成功しているか
    bool hasJustDodgePostEffect_ = false;
    // ジャスト回避用ポストエフェクトを現在適用中か
    bool isPostEffectActive_ = false;
    // ポストエフェクト補間ウェイト (0.0〜1.0)
    float justDodgeEffectWeight_ = 0.0f;

    // --- 雷型軌道予告線 ---
    // 雷型予告線を表示中か
    bool showLightning_ = false;
    // 雷形状を再生成する間隔計測タイマー（秒）
    float lightningRefreshTimer_ = 0.0f;
    // 予告線の描画アルファ値 (0.0〜1.0)
    float lightningAlpha_ = 0.0f;
    // 予告線を構成する線分リスト
    std::vector<LightningSegment> lightningSegments_;
};

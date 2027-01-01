#pragma once
#include "BaseBlock.h"
#include <vector>

/// <summary>
/// 曲げ剛性スプリング物理でしなる、連結対応のツタスイング＆登り降りギミック
/// </summary>
class Lvy : public BaseMapObject {
public:
    using BaseMapObject::BaseMapObject;

    /// <summary>
    /// ツタ1セグメント分の角度・角速度を保持する物理データ
    /// </summary>
    struct SegmentPhysics {
        // セグメントの傾き角度（ラジアン）
        float angle = 0.0f;
        // セグメントの角速度（rad/s）
        float angularVelocity = 0.0f;
    };

    /// <summary>
    /// 縦に連結されたツタ全体の構造情報
    /// </summary>
    struct ChainInfo {
        // チェーン最上部の親ブロック（非所有）
        Lvy* rootBlock = nullptr;
        // チェーン最下部の末端ブロック（非所有）
        Lvy* tailBlock = nullptr;
        // チェーン全体の長さ（ワールド単位）
        float totalLength = 1.0f;
        // 連結されているブロック総数
        int totalSegments = 1;
        // 最上部の固定回転軸ワールド座標
        Vector3 pivotPos = { 0.0f, 0.0f, 0.0f };
        // 上から順に並んだ全セグメントへのポインタ配列（非所有）
        std::vector<Lvy*> segments;
    };

    /// <summary>
    /// ツタ上の指定距離におけるワールド座標・速度・姿勢情報
    /// </summary>
    struct VinePoint {
        // ワールド座標
        Vector3 position = { 0.0f, 0.0f, 0.0f };
        // 接線速度ベクトル（ワールド単位/秒）
        Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        // 属しているセグメントのインデックス
        size_t segmentIndex = 0;
        // その地点のセグメント傾き角（ラジアン）
        float angle = 0.0f;
    };

    /// <summary>
    /// モデル・マテリアル・コライダーを初期化する
    /// </summary>
    void Initialize(ID3D12Device* device, Primitive* boxPrimitive, float worldX, float worldY, float width, float height) override;

    /// <summary>
    /// チェーン一括更新により親・子セグメントを完全同期して更新する
    /// </summary>
    void Update() override;

    /// <summary>
    /// つかまりギミックのためソリッドではなくすり抜け可能とする
    /// </summary>
    bool IsSolid() const override { return false; }
    bool IsOneWay() const override { return false; }

    /// <summary>
    /// プレイヤーが接触した瞬間にツタ掴まり処理を実行する
    /// </summary>
    void OnCollision(Player2D* player) override;

    /// <summary>
    /// プレイヤーの掴まり・登り降り・スイング入力を処理する（どのセグメントに触れてもRootに委譲）
    /// </summary>
    /// <param name="player">接触したプレイヤー（非所有）</param>
    /// <param name="chain">連結ツタ全体のチェーン情報</param>
    void HandlePlayerGrab(Player2D* player, const ChainInfo& chain);

    /// <summary>
    /// しなり物理シミュレーションを計算する（Rootが一括計算）
    /// </summary>
    /// <param name="chain">連結ツタ全体のチェーン情報</param>
    /// <param name="deltaTime">経過時間（秒）</param>
    /// <param name="isPhysicsActive">物理計算を進めるか</param>
    void SimulatePhysics(const ChainInfo& chain, float deltaTime, bool isPhysicsActive);

    /// <summary>
    /// ピボットからの距離に応じたツタ上のワールド座標と速度を計算する
    /// </summary>
    /// <param name="chain">連結ツタ全体のチェーン情報</param>
    /// <param name="distance">ピボットからの距離（ワールド単位）</param>
    VinePoint GetPointAtDistance(const ChainInfo& chain, float distance) const;

    /// <summary>
    /// JSONプロパティからパラメータを読み込む
    /// </summary>
    void SetProperties(const nlohmann::json& properties) override;

    /// <summary>
    /// 現在のパラメータをJSONプロパティへ書き出す
    /// </summary>
    void GetProperties(nlohmann::json& properties) const override;

    /// <summary>
    /// ステージ再開時・リトライ時の状態リセット処理
    /// </summary>
    void Reset() override;

    /// <summary>
    /// スイング変形に応じたワールドAABBを取得する
    /// </summary>
    AABB2D GetAABB() const override;

    /// <summary>
    /// 指定セグメントの傾き角（ラジアン）を取得する
    /// </summary>
    float GetSegmentAngle(size_t index) const;

    /// <summary>
    /// 指定セグメントの角速度（rad/s）を取得する
    /// </summary>
    float GetSegmentAngularVelocity(size_t index) const;

    /// <summary>
    /// 上下に連続するLvyブロックを探索してチェーン構造を取得する
    /// </summary>
    ChainInfo GetChainInfo() const;

    /// <summary>
    /// ツタ全長に応じた実効最大角速度（rad/s）を取得する
    /// </summary>
    float GetEffectiveMaxAngularVelocity(float totalLength) const;

    float GetBaseWorldX() const { return baseWorldX_; }
    float GetBaseWorldY() const { return baseWorldY_; }
    float GetWidth() const { return width_; }
    float GetHeight() const { return height_; }

#ifdef USE_IMGUI
    /// <summary>
    /// ImGuiによるリアルタイムパラメータ調整・デバッグ用UIを描画する
    /// </summary>
    void DrawImGui() override;
#endif // USE_IMGUI

private:
    // --- 初期配置情報 ---
    // 配置中心のワールドX座標
    float baseWorldX_ = 0.0f;
    // 配置中心のワールドY座標
    float baseWorldY_ = 0.0f;
    // ブロックの幅（ワールド単位）
    float width_ = 1.0f;
    // セグメント1つ分の長さ（ワールド単位）
    float height_ = 1.0f;
    // ツタの描画幅（ワールド単位）
    float thickness_ = 0.24f;

    // 各セグメントの物理状態（Rootのみが保持・計算）
    std::vector<SegmentPhysics> segmentPhysics_;

    // --- しなり物理パラメータ ---
    // 重力復元トルク係数
    float gravity_ = 26.0f;
    // 曲げ剛性（小さいほど柔らかくしなる）
    float bendStiffness_ = 48.0f;
    // 曲げ内部減衰（しなりの振動を収束させる係数）
    float bendDamping_ = 3.5f;
    // 未掴まり時の空気減衰係数
    float dampingEmpty_ = 0.7f;
    // 掴まり中の空気減衰係数（スイング持続用）
    float dampingHolding_ = 0.14f;
    // 左右入力による漕ぎ加速力
    float swingPower_ = 15.0f;
    // ジャンプ離脱時の上方向初速ボーナス（ワールド単位/秒）
    float jumpReleaseBonusY_ = 10.5f;
    // ジャンプ離脱時の接線速度倍率
    float jumpReleaseBonusX_ = 1.45f;
    // 各セグメントの最大振れ角（ラジアン、約77度）
    float maxAngle_ = 1.35f;
    // 各セグメントの最大角速度（rad/s）
    float maxAngularVelocity_ = 4.5f;
    // ツタ先端の最大接線速度（ワールド単位/秒、0以下で無制限）
    float maxSwingSpeed_ = 12.0f;
    // ツタの上下登り降り速度（ワールド単位/秒）
    float climbSpeed_ = 3.0f;

    // --- 状態管理 ---
    // 現在つかまっているプレイヤー（非所有、Rootのみ保持、未掴まり時はnullptr）
    Player2D* attachedPlayer_ = nullptr;
    // ピボットからのプレイヤー掴まり位置距離（ワールド単位）
    float grabDistance_ = 0.0f;
    // 離脱後の再掴まりクールダウン残り時間（秒）
    float cooldownTimer_ = 0.0f;
    // ギミック有効フラグ
    bool isActive_ = true;
};

#pragma once
#include "Core/Utility/Structs.h"
#include "../PlayerState.h"
#include "../PlayerConfig.h"
#include <array>

class Player2D;
class ColliderComponent;

/// <summary>
/// プレイヤーの当たり判定（胴体/頭AABB生成、Y/X軸の静的・動的ブロック衝突解決、トリガー発火）を担当するクラス
/// </summary>
class PlayerCollisionSolver {
public:
    /// <summary>
    /// プレイヤーの部位別（胴体・頭）当たり判定定義
    /// </summary>
    struct HitPart {
        // プレイヤー基準位置からのXオフセット（ワールド単位）
        float offsetX = 0.0f;
        // プレイヤー基準位置からのYオフセット（ワールド単位）
        float offsetY = 0.0f;
        // 当たり判定の半幅（ワールド単位）
        float halfWidth = 0.4f;
        // 当たり判定の半高（ワールド単位）
        float halfHeight = 0.4f;
        // この部位で壁接触判定を行うか
        bool allowWallTouch = false;
        // この部位で一方向通行床への着地判定を行うか
        bool allowOneWayStand = false;
    };

    /// <summary>
    /// Y軸移動後の静的・動的ブロックとの衝突（着地・天井ヒット）を解決する
    /// </summary>
    /// <param name="state">更新対象のプレイヤー状態</param>
    /// <param name="params">プレイヤーの物理パラメータ</param>
    /// <param name="prevPosY">移動前のワールドY座標</param>
    /// <param name="moveDeltaY">今フレームのY軸移動量（ワールド単位）</param>
    void ResolveCollisionY(PlayerState& state, const PlayerParams& params, float prevPosY, float moveDeltaY);

    /// <summary>
    /// X軸移動後の静的・動的ブロックとの衝突および壁接触状態を解決する
    /// </summary>
    /// <param name="state">更新対象のプレイヤー状態</param>
    /// <param name="params">プレイヤーの物理パラメータ</param>
    /// <param name="prevPosX">移動前のワールドX座標</param>
    /// <param name="moveDeltaX">今フレームのX軸移動量（ワールド単位）</param>
    /// <param name="deltaTime">経過時間（秒）</param>
    void ResolveCollisionX(PlayerState& state, const PlayerParams& params, float prevPosX, float moveDeltaX, float deltaTime);

    /// <summary>
    /// コインやハザードなど全ブロックとの接触判定を行い、OnCollisionを発火する
    /// </summary>
    /// <param name="state">参照するプレイヤー状態</param>
    /// <param name="params">プレイヤーの物理パラメータ</param>
    /// <param name="player">ブロックコールバックへ渡すプレイヤー本体（非所有、nullptr許容）</param>
    void SimulateCollisions(PlayerState& state, const PlayerParams& params, Player2D* player);

    /// <summary>
    /// 胴体と頭を統合したプレイヤー全体のAABBを取得する
    /// </summary>
    /// <returns>ワールド座標系のAABB</returns>
    AABB2D GetAABB(const PlayerState& state, const PlayerParams& params) const;

    /// <summary>
    /// 現在の姿勢に応じた胴体パーツのAABBを取得する
    /// </summary>
    /// <returns>ワールド座標系のAABB</returns>
    AABB2D GetBodyAABB(const PlayerState& state, const PlayerParams& params) const;

    /// <summary>
    /// 現在の姿勢・向きに応じた頭パーツのAABBを取得する
    /// </summary>
    /// <returns>ワールド座標系のAABB</returns>
    AABB2D GetHeadAABB(const PlayerState& state, const PlayerParams& params) const;

private:
    std::array<HitPart, 2> BuildHitParts(const PlayerState& state, const PlayerParams& params, bool usePreviousWallTouch = false) const;
    static AABB2D MakePartAABB(const Vector3& position, const HitPart& part);

    void ResolveStaticCollisionY(PlayerState& state, const PlayerParams& params, const HitPart& part, float prevPosY, float moveDeltaY, float prevBottomOffset = 0.0f);
    void ResolveDynamicCollisionY(PlayerState& state, const PlayerParams& params, const HitPart& part, float prevPosY, float moveDeltaY, float prevBottomOffset = 0.0f, ColliderComponent* prevStandingCollider = nullptr);

    void ResolveStaticCollisionX(PlayerState& state, const PlayerParams& params, const HitPart& part, float prevPosX, float moveDeltaX);
    void ResolveDynamicCollisionX(PlayerState& state, const PlayerParams& params, const HitPart& part, float prevPosX, float moveDeltaX, float deltaTime);

    void ApplyLanding(PlayerState& state, const PlayerParams& params, const HitPart& part, const AABB2D& blockAABB, ColliderComponent* collider);
    void ApplyCeilingHit(PlayerState& state, const HitPart& part, const AABB2D& blockAABB);
    void ResetHorizontalOnWallHit(PlayerState& state, bool clearDashInertia);
};

#pragma once
#include "Core/Utility/Structs.h"
#include "PlayerState.h"
#include "PlayerConfig.h"
#include "PlayerInput.h"
#include "PlayerVisuals.h"
#include "Physics/PlayerMovement.h"
#include "Physics/PlayerJump.h"
#include "Physics/PlayerDash.h"
#include "Physics/PlayerCollisionSolver.h"

class Player2D;

/// <summary>
/// プレイヤーの物理更新全体を統括するファサードクラス
/// 移動・ジャンプ・ダッシュ・衝突解決の各クラスを連携させる
/// </summary>
class PlayerPhysics {
public:
    using HitPart = PlayerCollisionSolver::HitPart;

    PlayerPhysics() = default;
    ~PlayerPhysics() = default;

    /// <summary>
    /// 移動・ジャンプ・ダッシュ・衝突解決を含む1フレーム分の物理更新を行う
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    /// <param name="player">カメラ揺れやブロックコールバックへ渡すプレイヤー本体（非所有、nullptr許容）</param>
    void Update(PlayerState& state_, const PlayerParams& params_, const InputState& input_, PlayerVisuals& visuals_, float deltaTime, Player2D* player);

    /// <summary>
    /// 胴体と頭を統合したプレイヤー全体のAABBを取得する（ワールド座標系）
    /// </summary>
    AABB2D GetAABB(const PlayerState& state_, const PlayerParams& params_) const;

    /// <summary>
    /// 胴体パーツのAABBを取得する（ワールド座標系）
    /// </summary>
    AABB2D GetBodyAABB(const PlayerState& state_, const PlayerParams& params_) const;

    /// <summary>
    /// 頭パーツのAABBを取得する（ワールド座標系）
    /// </summary>
    AABB2D GetHeadAABB(const PlayerState& state_, const PlayerParams& params_) const;

    /// <summary>
    /// 全ブロックとの接触判定を実行し、各ブロックのOnCollisionを発火する
    /// </summary>
    /// <param name="player">ブロックコールバックへ渡すプレイヤー本体（非所有、nullptr許容）</param>
    void SimulateCollisions(PlayerState& state_, const PlayerParams& params_, Player2D* player);

private:
    // 水平移動・タイマー・重力・壁登りの計算担当
    PlayerMovement movement_;
    // 通常・スーパー・壁ジャンプの計算担当
    PlayerJump jump_;
    // ダッシュ開始・継続タイマーの計算担当
    PlayerDash dash_;
    // 部位別AABBの生成と静的/動的ブロックの衝突解決担当
    PlayerCollisionSolver collisionSolver_;
};

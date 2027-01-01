#pragma once
#include "../PlayerState.h"
#include "../PlayerConfig.h"
#include "../PlayerInput.h"

/// <summary>
/// プレイヤーのタイマー更新、水平移動、重力・壁登り、足場速度追跡を担当するクラス
/// </summary>
class PlayerMovement {
public:
    /// <summary>
    /// コヨーテタイム、先行入力バッファ、壁掴み関連の各種タイマーを更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void UpdateTimers(PlayerState& state, const PlayerParams& params, const InputState& input, float deltaTime);

    /// <summary>
    /// 水平方向の加減速、外部慣性減衰、壁スライド／壁張り付き判定を更新する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void UpdateHorizontal(PlayerState& state, const PlayerParams& params, const InputState& input, float deltaTime);

    /// <summary>
    /// 壁登り時の上下移動とスタミナ消費、または通常時の重力と最大落下速度を適用する
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    void ApplyGravityAndClimb(PlayerState& state, const PlayerParams& params, const InputState& input, float deltaTime);

    /// <summary>
    /// 乗っている床や掴まっている動く壁の速度を追跡し、離脱時の慣性情報として記録する
    /// </summary>
    void UpdatePlatformVelocity(PlayerState& state);
};

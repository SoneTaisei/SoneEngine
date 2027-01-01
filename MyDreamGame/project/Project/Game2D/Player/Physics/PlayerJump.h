#pragma once
#include "../PlayerState.h"
#include "../PlayerConfig.h"
#include "../PlayerInput.h"
#include "../PlayerVisuals.h"

/// <summary>
/// プレイヤーのジャンプ全般（地上・スーパー・壁キック・可変ジャンプ・足場慣性）を担当するクラス
/// </summary>
class PlayerJump {
public:
    /// <summary>
    /// ダッシュ中にジャンプ入力があった場合、ダッシュキャンセル（スーパージャンプ／壁キック）を処理する
    /// </summary>
    void HandleDashCancelJump(PlayerState& state, const PlayerParams& params, PlayerVisuals& visuals);

    /// <summary>
    /// 通常ジャンプ・スーパージャンプ・壁ジャンプおよび可変ジャンプの高さカットを処理する
    /// </summary>
    void HandleJump(PlayerState& state, const PlayerParams& params, const InputState& input, PlayerVisuals& visuals);

private:
    void BeginJump(PlayerState& state, const PlayerParams& params);
    void ApplyPlatformInertia(PlayerState& state);
    void ExecuteWallJump(PlayerState& state, const PlayerParams& params, PlayerVisuals& visuals, float wallSide, bool wantWallKick, bool cancelDash);
};

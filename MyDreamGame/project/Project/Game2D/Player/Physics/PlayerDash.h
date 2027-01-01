#pragma once
#include "../PlayerState.h"
#include "../PlayerConfig.h"
#include "../PlayerInput.h"
#include "../PlayerVisuals.h"

class Player2D;

/// <summary>
/// プレイヤーのダッシュ開始判定・方向計算・継続タイマー更新を担当するクラス
/// </summary>
class PlayerDash {
public:
    /// <summary>
    /// ダッシュ入力と残回数を確認し、8方向ダッシュを開始してエフェクトとカメラ揺れを発生させる
    /// </summary>
    /// <param name="state">更新対象のプレイヤー状態</param>
    /// <param name="params">プレイヤーの物理パラメータ</param>
    /// <param name="input">今フレームの入力状態</param>
    /// <param name="visuals">ダッシュ演出を発生させる描画管理オブジェクト</param>
    /// <param name="player">カメラ揺れ連携用のプレイヤー本体（非所有、nullptr許容）</param>
    void TryStartDash(PlayerState& state, const PlayerParams& params, const InputState& input, PlayerVisuals& visuals, Player2D* player);

    /// <summary>
    /// ダッシュ継続タイマーを更新し、終了時にダッシュ後慣性を適用する
    /// </summary>
    /// <param name="state">更新対象のプレイヤー状態</param>
    /// <param name="params">プレイヤーの物理パラメータ</param>
    /// <param name="deltaTime">経過時間（秒）</param>
    void UpdateDashTimer(PlayerState& state, const PlayerParams& params, float deltaTime);
};

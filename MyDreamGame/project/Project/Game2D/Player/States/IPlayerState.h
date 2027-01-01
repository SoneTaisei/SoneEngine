#pragma once
#include "Core/Utility/Vector4.h"

class Player2D;
class MapChip2D;

/// <summary>
/// プレイヤー状態の基底クラス（ポリモーフィズム用）
/// </summary>
class IPlayerState {
public:
    virtual ~IPlayerState() = default;

    /// <summary>
    /// 状態へ遷移した直後に1回だけ呼ばれる初期化処理
    /// </summary>
    /// <param name="player">対象のプレイヤー本体（非所有）</param>
    virtual void Enter(Player2D* player) {}

    /// <summary>
    /// 状態中の毎フレーム更新処理
    /// </summary>
    /// <param name="player">対象のプレイヤー本体（非所有）</param>
    /// <param name="map">ステージのマップチップ参照</param>
    /// <param name="deltaTime">経過時間（秒）</param>
    virtual void Update(Player2D* player, MapChip2D& map, float deltaTime) = 0;

    /// <summary>
    /// 別の状態へ抜ける直前に1回だけ呼ばれる終了処理
    /// </summary>
    /// <param name="player">対象のプレイヤー本体（非所有）</param>
    virtual void Exit(Player2D* player) {}

    /// <summary>
    /// デバッグ表示用の状態名を取得する
    /// </summary>
    virtual const char* GetStateName() const = 0;

    /// <summary>
    /// デバッグ表示用の文字色（RGBA）を取得する
    /// </summary>
    virtual Vector4 GetDebugColor() const { return { 1.0f, 1.0f, 1.0f, 1.0f }; }
};

#pragma once
#include "Core/Utility/Vector3.h"

class GameCamera;
class Player2D;
class MapChip2D;

/// <summary>
/// 2Dゲームシーンにおけるカメラの投影設定・部屋境界追従・見渡し回転を管理するクラス
/// </summary>
class GameCameraController {
public:
    GameCameraController() = default;
    ~GameCameraController() = default;

    /// <summary>
    /// カメラの初期化を行う（直交投影設定、部屋設定、プレイヤー追従設定、スナップ）
    /// </summary>
    /// <param name="camera">制御対象のゲームカメラ（非所有、nullptr時は何もしない）</param>
    /// <param name="player">追従対象のプレイヤー（非所有、nullptr許容）</param>
    /// <param name="map">部屋境界の参照元マップデータ（非所有、nullptr許容）</param>
    void Setup(GameCamera* camera, Player2D* player, MapChip2D* map);

    /// <summary>
    /// 通常プレイ中のカメラ更新を行う（追従ターゲット設定、部屋境界、右スティック見渡し回転）
    /// </summary>
    /// <param name="deltaTime">経過時間（秒）</param>
    /// <param name="player">追従対象のプレイヤー（非所有、nullptr許容）</param>
    /// <param name="map">部屋境界の参照元マップデータ（非所有、nullptr許容）</param>
    /// <param name="isClear">ステージクリア済みか（true時は部屋制限を解除）</param>
    /// <param name="isReplaying">リプレイ再生中か</param>
    void Update(float deltaTime, Player2D* player, MapChip2D* map, bool isClear, bool isReplaying);

    /// <summary>
    /// リスポーン時の部屋境界再設定とカメラスナップを行う
    /// </summary>
    /// <param name="map">部屋境界の参照元マップデータ（非所有、nullptr許容）</param>
    void OnRespawn(MapChip2D* map);

    /// <summary>
    /// カメラスケール・追従オフセットを初期状態へ戻す
    /// </summary>
    void ResetView();

    /// <summary>
    /// エディタ停止中のカメラ追従・スナップ更新を行う
    /// </summary>
    /// <param name="player">追従対象のプレイヤー（非所有、nullptr時は何もしない）</param>
    /// <param name="map">部屋境界の参照元マップデータ（非所有、nullptr許容）</param>
    void UpdateEditor(Player2D* player, MapChip2D* map);

    GameCamera* GetCamera() const { return camera_; }

    /// <summary>
    /// 現在のカメラまたは記録済みの初期カメラスケールを取得する
    /// </summary>
    float GetInitialScale() const;
    void SetInitialScale(float scale) { initialCameraScale_ = scale; }

private:
    // 制御対象のゲームカメラ（非所有、未設定時はnullptr）
    GameCamera* camera_ = nullptr;
    // Setup時に記録した初期カメラスケール
    float initialCameraScale_ = 1.0f;
    // 右スティック見渡しによる現在の相対回転角（ラジアン）
    Vector3 cameraLookRotation_ = { 0.0f, 0.0f, 0.0f };
};

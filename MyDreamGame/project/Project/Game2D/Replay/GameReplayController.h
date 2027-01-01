#pragma once
#include <vector>
#include <memory>

class Player2D;
class MapChip2D;
class GameCamera;
class BaseEffect;

/// <summary>
/// ゲームプレイ中のリプレイ自動録画および再生時のプレイヤー・マップ・カメラ同期を制御するクラス
/// </summary>
class GameReplayController {
public:
    GameReplayController() = default;
    ~GameReplayController() = default;

    /// <summary>
    /// リプレイ再生中のフレーム更新、ループ／シーク時のマップ・プレイヤー・カメラ同期を行う
    /// </summary>
    /// <param name="player">同期対象のプレイヤー（非所有、nullptr許容）</param>
    /// <param name="map">復元対象のマップ（非所有、nullptr許容）</param>
    /// <param name="camera">同期対象のゲームカメラ（非所有、nullptr許容）</param>
    /// <param name="effects">リプレイ巻き戻し時にリセットするエフェクト一覧</param>
    /// <param name="previousScore">コイン獲得エフェクト判定用に同期する直前スコア</param>
    void UpdatePlayback(Player2D* player, MapChip2D* map, GameCamera* camera,
                        const std::vector<std::unique_ptr<BaseEffect>>& effects,
                        int& previousScore);

    /// <summary>
    /// 通常プレイ中にリプレイフレームの自動録画を行い、非プレイ時に録画を停止する
    /// </summary>
    /// <param name="player">録画対象のプレイヤー（非所有、nullptr許容）</param>
    /// <param name="map">初期マップ文字列の取得元（非所有、nullptr許容）</param>
    /// <param name="camera">カメラ座標の取得元（非所有、nullptr許容）</param>
    /// <param name="isCurrentlyPlaying">録画可能なプレイ状態であればtrue</param>
    void UpdateRecording(Player2D* player, MapChip2D* map, GameCamera* camera, bool isCurrentlyPlaying);

    /// <summary>
    /// 録画中であれば録画を停止して履歴を確定する
    /// </summary>
    void StopRecording();

    /// <summary>
    /// 再生追跡フラグを初期状態へリセットする
    /// </summary>
    void Reset();

    bool WasPlayingLastFrame() const { return wasPlayingLastFrame_; }

private:
    // 前フレームでリプレイ再生中だったかを記録し、開始・終了の立ち上がり／立ち下がりを検知するフラグ
    bool wasPlayingLastFrame_ = false;
};

#pragma once
#include <cstdint>
#include <memory>
#include "Game2D/IGameUI.h"

class Sprite;
class SpriteCommon;
class GameCamera;

/// <summary>
/// ステージクリア時の「CLEAR」スプライト表示とカメラズーム演出を管理するUIクラス
/// </summary>
class ClearUI:public IGameUI {
public:
    ClearUI() = default;
    ~ClearUI() = default;

    /// <summary>
    /// クリアロゴ用テクスチャとスプライトを初期化する
    /// </summary>
    /// <param name="spriteCommon">スプライト描画用の共通管理クラス（非所有、nullptr時は初期化しない）</param>
    void Initialize(SpriteCommon *spriteCommon) override;

    /// <summary>
    /// クリアロゴの拡大フェード演出とカメラズーム補間を更新する
    /// </summary>
    void Update() override;

    /// <summary>
    /// 表示中であればクリアロゴスプライトを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// クリア演出を停止し、変更したカメラスケールと注視オフセットを初期状態へ戻す
    /// </summary>
    void Reset() override;

    /// <summary>
    /// ステージセレクト画面へ戻る決定入力が押されたか判定する（Space / Pad A / Pad Start）
    /// </summary>
    bool IsReturnRequested() const;

    bool IsActive() const { return isActive_; }

    /// <summary>
    /// クリア演出を開始し、終了時の復帰用カメラスケールを記録する
    /// </summary>
    /// <param name="initialCameraScale">演出開始時のカメラ拡大率</param>
    void Start(float initialCameraScale);

    void SetCamera(GameCamera *camera) { camera_ = camera; }

private:
    // クリア演出が再生中か
    bool isActive_ = false;
    // クリア演出の経過時間（秒）
    float timer_ = 0.0f;
    // リセット時にカメラを復元するための初期カメラ拡大率
    float initialCameraScale_ = 1.0f;

    // クリアロゴ画像のテクスチャハンドル
    uint32_t clearTextureHandle_ = 0;
    // クリアロゴ表示用スプライト
    std::unique_ptr<Sprite> clearSprite_;

    // ズームおよびオフセット制御対象のゲームカメラ（非所有、未設定時はnullptr）
    GameCamera *camera_ = nullptr;
};

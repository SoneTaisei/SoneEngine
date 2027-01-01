#pragma once
#include "Game2D/IGameUI.h"
#include <cstdint>
#include <memory>
class Sprite;
class SpriteCommon;
/// <summary>
/// ステージ開始時の「READY...」「GO!」カウントダウン演出を管理するUIクラス
/// </summary>
class ReadyGoUI : public IGameUI {
public:
    ReadyGoUI() = default;
    ~ReadyGoUI() override = default;

    /// <summary>
    /// READY/GOロゴおよび進行バー用スプライトを初期化する
    /// </summary>
    /// <param name="spriteCommon">スプライト描画用の共通管理クラス（非所有、nullptr時は初期化しない）</param>
    void Initialize(SpriteCommon *spriteCommon) override;

    /// <summary>
    /// 演出タイマーを0にリセットし、Ready/Go演出を開始する
    /// </summary>
    void Start();

    /// <summary>
    /// 演出タイマーと各スプライトの透明度を初期状態へ戻す
    /// </summary>
    void Reset() override;

    /// <summary>
    /// READY演出・進行バー・GO演出のアニメーションを更新する
    /// </summary>
    void Update() override;

    /// <summary>
    /// 現在の進行時間に応じてREADYまたはGOのスプライトを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 演出全体が終了したか判定する
    /// </summary>
    bool IsFinished() const { return !isActive_; }

    /// <summary>
    /// プレイヤーの操作を許可してよいか判定する（inputDelay経過後または非演出中ならtrue）
    /// </summary>
    bool CanControl() const;

    bool IsActive() const { return isActive_; }

private:
    // Ready/Go演出が再生中か
    bool isActive_ = true;
    // 演出開始からの経過時間（秒）
    float timer_ = 0.0f;

    // 「READY」ロゴのテクスチャハンドル
    uint32_t readyTextureHandle_ = 0;
    // 「GO」ロゴのテクスチャハンドル
    uint32_t goTextureHandle_ = 0;
    // 残り時間バー描画用の白色テクスチャハンドル
    uint32_t whiteTextureHandle_ = 0;

    // 「READY」ロゴ表示用スプライト
    std::unique_ptr<Sprite> readySprite_;
    // 「GO」ロゴ表示用スプライト
    std::unique_ptr<Sprite> goSprite_;
    // READY待機残り時間バーの背景枠スプライト
    std::unique_ptr<Sprite> readyBarBgSprite_;
    // READY待機残り時間バーのゲージ本体スプライト
    std::unique_ptr<Sprite> readyBarFillSprite_;
};

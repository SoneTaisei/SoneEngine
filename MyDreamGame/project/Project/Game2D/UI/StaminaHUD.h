#pragma once
#include "Game2D/IGameUI.h"
#include "Core/Utility/Structs.h"
#include <cstdint>
#include <memory>

class Sprite;
class SpriteCommon;
class Player2D;

/// <summary>
/// 壁登り時のプレイヤースタミナ（体力）バーUI
/// プレイヤーの横（壁と反対側のスペース）に追従して表示する
/// </summary>
class StaminaHUD : public IGameUI {
public:
    StaminaHUD() = default;
    ~StaminaHUD() override = default;

    /// <summary>
    /// ゲージ背景枠・トラック・中身用のスプライトを初期化する
    /// </summary>
    /// <param name="spriteCommon">スプライト描画用の共通管理クラス（非所有、nullptr時は初期化しない）</param>
    void Initialize(SpriteCommon* spriteCommon) override;

    /// <summary>
    /// スタミナ残量に応じた表示倍率・フェード透明度・配置サイドを更新する
    /// </summary>
    void Update() override;

    /// <summary>
    /// プレイヤーの横に追従するスタミナゲージを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// 透明度・表示位置サイド・点滅タイマーを初期状態へ戻す
    /// </summary>
    void Reset() override;

    void SetPlayer(const Player2D* player) { player_ = player; }

private:
    // ワールド座標をSpriteCommonのスクリーン座標へ変換する
    bool WorldToSpritePos(const Vector3& worldPos, Vector2& outSpritePos) const;
    // スタミナ残量比率と疲労フラグからゲージ色（RGBA）を計算する
    Vector4 ComputeFillColor(float ratio, bool isExhausted) const;

    // 座標投影計算に使用するスプライト共通管理クラス（非所有、未初期化時はnullptr）
    SpriteCommon* spriteCommon_ = nullptr;
    // スタミナ・壁接触状態の参照元プレイヤー（非所有、未設定時はnullptr）
    const Player2D* player_ = nullptr;

    // ゲージ描画用の白色テクスチャハンドル
    uint32_t whiteTextureHandle_ = 0;
    // ゲージ外枠の黒背景スプライト
    std::unique_ptr<Sprite> bgBorderSprite_;
    // ゲージ背景トラック（空き領域）スプライト
    std::unique_ptr<Sprite> bgTrackSprite_;
    // スタミナ残量を示すゲージ本体スプライト
    std::unique_ptr<Sprite> fillSprite_;

    // HUD全体のフェード透明度（0.0〜1.0）
    float alpha_ = 0.0f;
    // ゲージを表示する左右サイド（-1.0f: プレイヤー左側, +1.0f: プレイヤー右側）
    float currentSide_ = -1.0f;
    // 疲労／低スタミナ時の点滅演出用累積タイマー（秒）
    float blinkTimer_ = 0.0f;
    // 滑らかに追従させる表示用スタミナ比率（0.0〜1.0）
    float displayRatio_ = 1.0f;
};

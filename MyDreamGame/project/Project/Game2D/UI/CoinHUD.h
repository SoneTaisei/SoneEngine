#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include "Game2D/IGameUI.h"

class Sprite;
class SpriteCommon;
class Player2D;

/// <summary>
/// ステージ内のコイン取得状況（取得数／総数）を画面左上に表示するHUDクラス
/// プレイヤーと重なった場合は視認性確保のため半透明化する
/// </summary>
class CoinHUD:public IGameUI {
public:
    CoinHUD() = default;
    ~CoinHUD() = default;

    /// <summary>
    /// コインアイコンおよび数字スプライト列を初期化する
    /// </summary>
    /// <param name="spriteCommon">スプライト描画用の共通管理クラス（非所有、nullptr時は初期化しない）</param>
    void Initialize(SpriteCommon *spriteCommon) override;

    /// <summary>
    /// 取得アニメーションタイマーとプレイヤー重なり判定による透明度を更新する
    /// </summary>
    void Update() override;

    /// <summary>
    /// コインアイコンと「取得数/総数」のテキストを描画する
    /// </summary>
    void Draw() override;

    /// <summary>
    /// コインカウントやアニメーション状態を初期状態へ戻す
    /// </summary>
    void Reset() override;

    /// <summary>
    /// 現在のコイン取得数とステージ総数を設定し、増加時にポップ演出を開始する
    /// </summary>
    void SetCoinCounts(int collectedCoins, int totalCoins);

    void SetPlayer(const Player2D* player) { player_ = player; }

private:
    // 座標投影計算に使用するスプライト共通管理クラス（非所有、未初期化時はnullptr）
    SpriteCommon* spriteCommon_ = nullptr;
    // UIとの重なり判定に使用するプレイヤー参照（非所有、未設定時はnullptr）
    const Player2D* player_ = nullptr;

    // コインアイコンのテクスチャハンドル
    uint32_t coinTextureHandle_ = 0;
    // コインアイコン表示用スプライト
    std::unique_ptr<Sprite> coinSprite_;
    // 数字・スラッシュ用スプライトシートのテクスチャハンドル
    uint32_t numbersTextureHandle_ = 0;
    // スコア文字列描画用の数字スプライトプール（最大16文字）
    std::vector<std::unique_ptr<Sprite>> numberSprites_;

    // コイン取得時のアイコン拡大ポップアニメーション残り時間（秒）
    float coinPopAnimTimer_ = 0.0f;
    // 現在のHUD描画アルファ値（0.0〜1.0）
    float currentAlpha_ = 1.0f;
    // 増加検知用に保持する前回設定時の回収済みコイン数
    int lastCollectedCoins_ = 0;
    // 表示対象の現在回収済みコイン数
    int currentCollectedCoins_ = 0;
    // 表示対象のステージ内総コイン数
    int currentTotalCoins_ = 0;
};

#pragma once
#include <cstdint>
#include <memory>
#include "Game2D/IGameUI.h"

class Sprite;
class SpriteCommon;

/// <summary>
/// ポーズメニューで確定された操作アクション
/// </summary>
enum class PauseMenuAction {
    None,
    Resume,             // つづける
    ExitToStageSelect   // セレクトに戻る
};

/// <summary>
/// ポーズ中のオーバーレイ背景とメニュー項目選択を管理するUIクラス
/// </summary>
class PauseMenu:public IGameUI {
public:
    PauseMenu() = default;
    ~PauseMenu() = default;

    /// <summary>
    /// オーバーレイおよび各メニュー項目のスプライトを初期化する
    /// </summary>
    /// <param name="spriteCommon">スプライト描画用の共通管理クラス（非所有、nullptr時は初期化しない）</param>
    void Initialize(SpriteCommon* spriteCommon)override;

    /// <summary>
    /// 上下選択入力と決定／キャンセル入力を処理し、項目スプライトを更新する
    /// </summary>
    void Update()override;

    /// <summary>
    /// 暗転オーバーレイと各選択肢スプライトを描画する
    /// </summary>
    void Draw()override;

    /// <summary>
    /// 選択インデックスと直近アクションを初期状態へ戻す
    /// </summary>
    void Reset()override;

    int GetSelectedIndex() const { return selectedIndex_; }

    PauseMenuAction GetAction() const { return lastAction_; }

private:
    // 直近のUpdateで確定したメニューアクション
    PauseMenuAction lastAction_ = PauseMenuAction::None;

    // 現在選択中の項目インデックス（0: つづける, 1: セレクトに戻る）
    int selectedIndex_ = 0;

    // 半透明オーバーレイ用の白色テクスチャハンドル
    uint32_t whiteTextureHandle_ = 0;
    // 「つづける」項目のテクスチャハンドル
    uint32_t continueTextureHandle_ = 0;
    // 「セレクトに戻る」項目のテクスチャハンドル
    uint32_t selectTextureHandle_ = 0;

    // 画面全体を覆う半透明暗転スプライト
    std::unique_ptr<Sprite> overlaySprite_;
    // 「つづける」項目用スプライト
    std::unique_ptr<Sprite> continueSprite_;
    // 「セレクトに戻る」項目用スプライト
    std::unique_ptr<Sprite> selectSprite_;
};

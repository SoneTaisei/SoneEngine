#pragma once
#ifdef USE_IMGUI
#include <string>
#include <imgui.h>
#include "Effect/Fade/FadePreset.h"

/// <summary>
/// フェード演出のプリセット作成・調整・リアルタイムテストを行うImGuiエディター
/// </summary>
class FadeEditor {
public:
    FadeEditor() = default;
    ~FadeEditor() = default;

    /// <summary>
    /// フェードエディターの選択状態とプレビュー設定を初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// ステータスメッセージ表示タイマーを更新する
    /// </summary>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    void Update(float deltaTime);

    /// <summary>
    /// フェードエディターのImGuiウィンドウを描画する
    /// </summary>
    /// <param name="pOpen">ウィンドウの開閉状態フラグへのポインタ（非所有、省略時はnullptr）</param>
    void DrawUI(bool* pOpen = nullptr);

    bool IsShouldFocusWindow() const { return shouldFocusWindow_; }
    void SetShouldFocusWindow(bool focus) { shouldFocusWindow_ = focus; }

private:
    /// <summary>
    /// 指定したイージング関数の補間カーブをプレビューグラフとして描画する
    /// </summary>
    /// <param name="label">グラフ上部に表示するラベル</param>
    /// <param name="type">描画対象のイージング種別</param>
    /// <param name="width">グラフ描画領域の幅（px）</param>
    /// <param name="height">グラフ描画領域の高さ（px）</param>
    /// <param name="lineColor">カーブの描画色</param>
    /// <param name="highlightT">再生中の強調点位置（0.0〜1.0、負値で非表示）</param>
    void DrawEasingCurveGraph(const char* label, EasingType type, float width, float height, ImU32 lineColor, float highlightT = -1.0f);

    /// <summary>
    /// UI通知用のステータスメッセージを設定する
    /// </summary>
    /// <param name="msg">表示するメッセージ</param>
    /// <param name="duration">表示継続時間（秒）</param>
    void SetStatusMessage(const std::string& msg, float duration = 3.0f);

    // 現在選択中のフェードプリセットインデックス
    int selectedIndex_ = 0;
    // プリセット一覧のタグ絞り込みインデックス（0: すべて, 1: Scene, 2: Death）
    int tagFilterIndex_ = 0;

    // 手動進行度スライダーでフェードをリアルタイム確認するプレビューモードフラグ
    bool manualPreview_ = false;
    // 手動プレビュー時のフェード進行度（0.0〜1.0）
    float manualProgress_ = 0.5f;

    // プリセット名編集用のテキスト入力バッファ
    char nameBuf_[128] = "";
    // プリセットタグ編集用のテキスト入力バッファ
    char tagBuf_[64] = "";

    // UI通知用のステータスメッセージ文字列
    std::string statusMessage_;
    // ステータスメッセージの残り表示時間（秒）
    float statusTimer_ = 0.0f;
    // 次回描画時にこのウィンドウへフォーカスを移すかどうかのフラグ
    bool shouldFocusWindow_ = false;
};
#endif // USE_IMGUI

#pragma once
#include <Windows.h>
#include <imm.h>
#include <cstdint>

#pragma comment(lib, "imm32.lib")

/// <summary>
/// Win32ウィンドウの作成・メッセージ処理・表示モード制御およびIME/CapsLock抑制を管理するクラス
/// </summary>
class Window {
public:
    /// <summary>
    /// OSからのウィンドウメッセージを受け取るコールバック関数
    /// </summary>
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

    /// <summary>
    /// 指定したタイトルとクライアント領域サイズでウィンドウを作成し表示する
    /// </summary>
    /// <param name="title">ウィンドウタイトル文字列</param>
    /// <param name="width">クライアント領域の幅（px）</param>
    /// <param name="height">クライアント領域の高さ（px）</param>
    void Create(const wchar_t *title, int32_t width, int32_t height);

    /// <summary>
    /// 溜まっているウィンドウメッセージをすべてディスパッチする
    /// </summary>
    /// <returns>WM_QUITを受信した場合はfalse、継続する場合はtrue</returns>
    bool ProcessMessage();

    // ウィンドウハンドルを取得
    HWND GetHwnd() const { return hwnd_; }

    /// <summary>
    /// キーボードフックを解除し、ウィンドウおよびウィンドウクラスを破棄する
    /// </summary>
    ~Window();

    /// <summary>
    /// フルスクリーンとウィンドウモードを切り替える
    /// </summary>
    void ToggleFullscreen();

    /// <summary>
    /// ボーダレスフルスクリーン表示の有効/無効を設定する
    /// </summary>
    void SetFullscreen(bool fullscreen);

    bool IsFullscreen() const { return isFullscreen_; }

    /// <summary>
    /// ウィンドウが最大化状態か判定する
    /// </summary>
    bool IsMaximized() const;

    /// <summary>
    /// ウィンドウの最大化または通常表示への復元を行う
    /// </summary>
    void SetMaximized(bool maximized);

    /// <summary>
    /// 通常状態（非最大化時）のウィンドウ幅を取得する
    /// </summary>
    /// <returns>ウィンドウ幅（px、ウィンドウ未作成時は1280）</returns>
    int32_t GetNormalWindowWidth() const;

    /// <summary>
    /// 通常状態（非最大化時）のウィンドウ高さを取得する
    /// </summary>
    /// <returns>ウィンドウ高さ（px、ウィンドウ未作成時は720）</returns>
    int32_t GetNormalWindowHeight() const;

    /// <summary>
    /// ウィンドウ外枠サイズを変更する
    /// </summary>
    /// <param name="width">ウィンドウ幅（px）</param>
    /// <param name="height">ウィンドウ高さ（px）</param>
    void SetWindowSize(int32_t width, int32_t height);

    /// <summary>
    /// ゲームウィンドウがアクティブな間のみCapsLockおよびIME切替キーをブロックするか設定する
    /// </summary>
    static void SetCapsLockSuppression(bool enable) { s_EnableCapsLockSuppression_ = enable; }
    static bool IsCapsLockSuppressed() { return s_EnableCapsLockSuppression_; }

private:
    // 低レベルキーボードフック（ゲームウィンドウがアクティブな間のみCapsLockとIME切替キーをブロック）
    static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);

    // フックコールバックからフォーカス判定に参照するメインウィンドウハンドル（非所有）
    static HWND s_Hwnd_;
    // 低レベルキーボードフックハンドル
    static HHOOK s_KeyboardHook_;
    // CapsLockおよびIME切替キーのブロック機能を有効にするかのフラグ
    static bool s_EnableCapsLockSuppression_;

    // 作成したウィンドウハンドル（未作成時はnullptr）
    HWND hwnd_ = nullptr;
    // 登録したウィンドウクラス情報
    WNDCLASS wc_{};
    // 現在ボーダレスフルスクリーン表示中か
    bool isFullscreen_ = false;
    // フルスクリーン移行前のウィンドウ位置・サイズ（復帰用、スクリーン座標）
    RECT windowRect_{};
};


#pragma once
#include <Windows.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <wrl.h>

// ライブラリのリンクを自動化
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")

/// <summary>
/// DirectInputによるキーボード入力とリプレイ再生用のキー状態注入を管理するシングルトンクラス
/// </summary>
class KeyboardInput {
public:
    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    static KeyboardInput *GetInstance();

    /// <summary>
    /// DirectInputキーボードデバイスを生成・初期化する
    /// </summary>
    /// <param name="hInstance">アプリケーションインスタンスハンドル</param>
    /// <param name="hwnd">協調レベル設定対象のウィンドウハンドル</param>
    /// <returns>初期化に成功したか</returns>
    bool Initialize(HINSTANCE hInstance, HWND hwnd);

    /// <summary>
    /// キーボード入力状態を更新する（リプレイモード時はスキップされる）
    /// </summary>
    void Update();

    /// <summary>
    /// 指定キーが現在押され続けているか判定する
    /// </summary>
    /// <param name="keyCode">DirectInputキーコード（DIK_*）</param>
    bool IsKeyDown(BYTE keyCode);

    /// <summary>
    /// 指定キーがこのフレームで押された瞬間（トリガー）か判定する
    /// </summary>
    /// <param name="keyCode">DirectInputキーコード（DIK_*）</param>
    bool IsKeyPressed(BYTE keyCode);

    /// <summary>
    /// 指定キーがこのフレームで離された瞬間か判定する
    /// </summary>
    /// <param name="keyCode">DirectInputキーコード（DIK_*）</param>
    bool IsKeyReleased(BYTE keyCode);

    // --- リプレイ介入用 ---
    void SetReplayMode(bool enable) { isReplayMode_ = enable; }
    bool IsReplayMode() const { return isReplayMode_; }

    /// <summary>
    /// リプレイ再生用に現在フレーム・前フレームのキー状態バッファを外部から上書きする
    /// </summary>
    /// <param name="keys">現フレームの256バイトキー状態配列（nullptr時は上書きしない）</param>
    /// <param name="preKeys">前フレームの256バイトキー状態配列（nullptr時は上書きしない）</param>
    void SetReplayKeyStates(const BYTE* keys, const BYTE* preKeys) {
        if (keys) memcpy(keys_, keys, 256);
        if (preKeys) memcpy(preKeys_, preKeys, 256);
    }

private:
    KeyboardInput() = default;
    ~KeyboardInput() = default;
    KeyboardInput(const KeyboardInput &) = delete;
    KeyboardInput &operator=(const KeyboardInput &) = delete;

    // DirectInput8インターフェース
    Microsoft::WRL::ComPtr<IDirectInput8> directInput_ = nullptr;
    // DirectInputキーボードデバイス
    Microsoft::WRL::ComPtr<IDirectInputDevice8> keyboard_ = nullptr;

    // 現フレームのキー押下状態（256キー分、最上位ビットが1で押下中）
    BYTE keys_[256] = {};
    // 前フレームのキー押下状態（256キー分）
    BYTE preKeys_[256] = {};

    // リプレイ再生用に入力を外部注入するモードが有効か
    bool isReplayMode_ = false;
};


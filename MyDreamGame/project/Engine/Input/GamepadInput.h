#pragma once
#include <Windows.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <wrl.h>
#include <joystickapi.h> // DIJOYSTATE2 のために追加
#include <Xinput.h>
#include "Core/Utility/Structs.h"

// ライブラリのリンク
#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "xinput.lib")

/// <summary>
/// ゲームパッドの論理ボタン種別
/// </summary>
enum class GamepadButton {
    A = 0,         // Aボタン
    B = 1,         // Bボタン
    X = 2,         // Xボタン
    Y = 3,         // Yボタン
    LB = 4,        // 左ショルダーボタン
    RB = 5,        // 右ショルダーボタン
    Back = 6,      // Backボタン
    Start = 7,     // Startボタン
    LStick = 8,    // 左スティック押し込み
    RStick = 9,    // 右スティック押し込み
    DPadUp = 10,   // 十字キー上
    DPadDown = 11, // 十字キー下
    DPadLeft = 12, // 十字キー左
    DPadRight = 13,// 十字キー右
    Count          // ボタン総数
};

/// <summary>
/// XInputおよびDirectInputによるゲームパッド入力を管理するシングルトンクラス
/// </summary>
class GamepadInput {
public:
    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    static GamepadInput *GetInstance();

    /// <summary>
    /// DirectInputデバイスの列挙・初期化およびXInput初期状態の取得を行う
    /// </summary>
    /// <param name="hInstance">アプリケーションインスタンスハンドル</param>
    /// <param name="hwnd">入力を受け取るウィンドウハンドル</param>
    /// <returns>初期化処理が完了した場合はtrue</returns>
    bool Initialize(HINSTANCE hInstance, HWND hwnd);

    /// <summary>
    /// XInput/DirectInputの入力状態とスティックエッジ判定用履歴を毎フレーム更新する
    /// </summary>
    void Update();

    /// <summary>
    /// XInputまたはDirectInputのゲームパッドが接続されているか確認する
    /// </summary>
    bool IsConnected() const;

    // --- ボタン入力 ---
    /// <summary>
    /// 指定ボタンが現在押され続けているか判定する
    /// </summary>
    bool IsButtonDown(GamepadButton button);

    /// <summary>
    /// 指定ボタンがこのフレームで押された瞬間か判定する
    /// </summary>
    bool IsButtonPressed(GamepadButton button);

    /// <summary>
    /// 指定ボタンがこのフレームで離された瞬間か判定する
    /// </summary>
    bool IsButtonReleased(GamepadButton button);

    /// <summary>
    /// ボタンインデックス指定で押下継続を判定する（DirectInput拡張ボタン互換用）
    /// </summary>
    /// <param name="buttonIndex">GamepadButton相当値またはDirectInputのボタン番号（0〜127）</param>
    bool IsButtonDown(int buttonIndex);

    /// <summary>
    /// ボタンインデックス指定で押下瞬間を判定する（DirectInput拡張ボタン互換用）
    /// </summary>
    /// <param name="buttonIndex">GamepadButton相当値またはDirectInputのボタン番号（0〜127）</param>
    bool IsButtonPressed(int buttonIndex);

    /// <summary>
    /// ボタンインデックス指定で離上瞬間を判定する（DirectInput拡張ボタン互換用）
    /// </summary>
    /// <param name="buttonIndex">GamepadButton相当値またはDirectInputのボタン番号（0〜127）</param>
    bool IsButtonReleased(int buttonIndex);

    // --- D-Pad入力 ---
    /// <summary>
    /// 十字キー上が押され続けているか判定する
    /// </summary>
    bool IsDPadUp();

    /// <summary>
    /// 十字キー下が押され続けているか判定する
    /// </summary>
    bool IsDPadDown();

    /// <summary>
    /// 十字キー左が押され続けているか判定する
    /// </summary>
    bool IsDPadLeft();

    /// <summary>
    /// 十字キー右が押され続けているか判定する
    /// </summary>
    bool IsDPadRight();

    /// <summary>
    /// 十字キー上が押された瞬間か判定する
    /// </summary>
    bool IsDPadPressedUp();

    /// <summary>
    /// 十字キー下が押された瞬間か判定する
    /// </summary>
    bool IsDPadPressedDown();

    /// <summary>
    /// 十字キー左が押された瞬間か判定する
    /// </summary>
    bool IsDPadPressedLeft();

    /// <summary>
    /// 十字キー右が押された瞬間か判定する
    /// </summary>
    bool IsDPadPressedRight();

    // --- アナログスティック入力 ---
    /// <summary>
    /// 左アナログスティックの入力値（デッドゾーン処理済み）を取得する
    /// </summary>
    /// <returns>-1.0f 〜 1.0f に正規化された2D入力ベクトル</returns>
    Vector2 GetLeftStick();

    /// <summary>
    /// 右アナログスティックの入力値（デッドゾーン処理済み）を取得する
    /// </summary>
    /// <returns>-1.0f 〜 1.0f に正規化された2D入力ベクトル</returns>
    Vector2 GetRightStick();

    /// <summary>
    /// 左スティックを左方向へ倒した瞬間か判定する（メニュー操作等のエッジ検出用）
    /// </summary>
    /// <param name="threshold">判定しきい値（0.0f 〜 1.0f）</param>
    bool IsLeftStickPushedLeft(float threshold = 0.5f);

    /// <summary>
    /// 左スティックを右方向へ倒した瞬間か判定する（メニュー操作等のエッジ検出用）
    /// </summary>
    /// <param name="threshold">判定しきい値（0.0f 〜 1.0f）</param>
    bool IsLeftStickPushedRight(float threshold = 0.5f);

    /// <summary>
    /// 左スティックを上方向へ倒した瞬間か判定する（メニュー操作等のエッジ検出用）
    /// </summary>
    /// <param name="threshold">判定しきい値（0.0f 〜 1.0f）</param>
    bool IsLeftStickPushedUp(float threshold = 0.5f);

    /// <summary>
    /// 左スティックを下方向へ倒した瞬間か判定する（メニュー操作等のエッジ検出用）
    /// </summary>
    /// <param name="threshold">判定しきい値（0.0f 〜 1.0f）</param>
    bool IsLeftStickPushedDown(float threshold = 0.5f);

    // --- トリガー入力 ---
    /// <summary>
    /// 左トリガーの押し込み量（デッドゾーン処理済み）を取得する
    /// </summary>
    /// <returns>0.0f 〜 1.0f の正規化値（未接続またはDirectInput時は0.0f）</returns>
    float GetLeftTrigger();

    /// <summary>
    /// 右トリガーの押し込み量（デッドゾーン処理済み）を取得する
    /// </summary>
    /// <returns>0.0f 〜 1.0f の正規化値（未接続またはDirectInput時は0.0f）</returns>
    float GetRightTrigger();

private:
    GamepadInput() = default;
    ~GamepadInput() = default;
    GamepadInput(const GamepadInput &) = delete;
    GamepadInput &operator=(const GamepadInput &) = delete;

    // --- スティックエッジ検出用 ---
    // 前フレームの左スティック正規化入力値
    Vector2 preLeftStick_{};
    // 現フレームの左スティック正規化入力値
    Vector2 curLeftStick_{};

    // --- XInput関連 ---
    // 現フレームのXInput状態
    XINPUT_STATE xState_{};
    // 前フレームのXInput状態
    XINPUT_STATE preXState_{};
    // XInputコントローラ（スロット0）が接続されているか
    bool isXInputConnected_ = false;

    // --- DirectInput関連 ---
    // DirectInput8インターフェース
    Microsoft::WRL::ComPtr<IDirectInput8> directInput_ = nullptr;
    // DirectInputゲームパッドデバイス
    Microsoft::WRL::ComPtr<IDirectInputDevice8> device_ = nullptr;
    // 現フレームのDirectInput状態
    DIJOYSTATE2 state_{};
    // 前フレームのDirectInput状態
    DIJOYSTATE2 preState_{};
    // 最初に見つかったDirectInputデバイスのGUID
    GUID gamepadGuid_{};
    // DirectInputデバイスが列挙で見つかったか
    bool isDeviceFound_ = false;

    // デバイスを検索するためのコールバック関数
    static BOOL CALLBACK EnumJoysticksCallback(const DIDEVICEINSTANCE *pdidInstance, VOID *pContext);

    // GamepadButtonに対応するXInputのビットマスクを取得する
    WORD GetXInputMask(GamepadButton button) const;

    // 指定したXInput状態内でボタンが押されているか判定する
    bool CheckXInputButton(const XINPUT_STATE& state, GamepadButton button) const;
};

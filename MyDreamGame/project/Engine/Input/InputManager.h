#pragma once
#include"Core/Utility/Structs.h" // 必要なら自作Vector2型を定義

/// <summary>
/// ImGui経由のマウスおよび修飾キー入力を保持・提供する静的クラス
/// </summary>
class InputManager {
public:
    /// <summary>
    /// ImGui::GetIO() から現在のマウス・Ctrlキー入力状態を読み込んで更新する（USE_IMGUI有効時のみ機能）
    /// </summary>
    static void UpdateFromImGui();

    /// <summary>
    /// 前フレームからのマウス移動量（px）を取得する（x, yに格納、zは0）
    /// </summary>
    static Vector3 GetMouseDelta();

    /// <summary>
    /// 指定したマウスボタンが押されているか判定する
    /// </summary>
    /// <param name="button">ボタン番号（0: 左, 1: 右, 2: 中, 3〜4: 拡張ボタン）</param>
    static bool IsMouseDown(int button);

    /// <summary>
    /// マウスホイールのスクロール量を取得する
    /// </summary>
    static float GetWheelDelta();

    /// <summary>
    /// Ctrlキーが押されているか判定する
    /// </summary>
    static bool IsCtrlPressed();

private:
    // 前フレームからのマウス移動量（px、zは未使用）
    static inline Vector3 mouseDelta_ = { 0, 0 };
    // 各マウスボタンの押下状態（インデックス0〜4）
    static inline bool mouseDown_[5] = {};
    // マウスホイールの回転量
    static inline float wheelDelta_ = 0.0f;
    // Ctrlキーが押されているか
    static inline bool ctrlDown_ = false;
};


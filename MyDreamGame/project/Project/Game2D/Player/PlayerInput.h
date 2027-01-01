#pragma once

/// <summary>
/// プレイヤーの操作入力状態を表す構造体
/// 特定の入力デバイス（キーボードやパッド）に依存しない論理的な意図を持つ
/// </summary>
struct InputState {
    // 水平方向の入力（-1.0f: 左 〜 1.0f: 右）
    float moveX = 0.0f;
    // 垂直方向の入力（-1.0f: 下 〜 1.0f: 上）
    float moveY = 0.0f;

    // ジャンプキーが押された瞬間か
    bool isJumpPressed = false;
    // ジャンプキーが押され続けているか
    bool isJumpHeld = false;
    // ジャンプキーが離された瞬間か
    bool isJumpReleased = false;
    // ダッシュキーが押された瞬間か
    bool isDashPressed = false;
    // 壁つかみキーが押され続けているか
    bool isClingHeld = false;
};

/// <summary>
/// プレイヤーの入力を監視し、論理的なInputStateに変換するクラス
/// </summary>
class PlayerInput {
public:
    PlayerInput() = default;
    ~PlayerInput() = default;

    /// <summary>
    /// 入力デバイスの状態を読み取り、InputStateを更新する
    /// </summary>
    /// <param name="outState">読み取った入力を格納する出力先構造体</param>
    void Update(InputState& outState);
};

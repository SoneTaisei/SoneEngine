#include "PlayerInput.h"
#include "Input/KeyboardInput.h"
#include "Input/GamepadInput.h"
#include "Editor/Replay/ReplayManager.h"
#include <algorithm>
#include <cmath>

void PlayerInput::Update(InputState& outState) {
    KeyboardInput* keyboard = KeyboardInput::GetInstance();
    GamepadInput* gamepad = GamepadInput::GetInstance();
    bool isReplayMode = keyboard->IsReplayMode();

    // 移動入力（X軸）
    float keyMoveX = 0.0f;
    if (keyboard->IsKeyDown(DIK_A) || keyboard->IsKeyDown(DIK_LEFT)) {
        keyMoveX -= 1.0f;
    }
    if (keyboard->IsKeyDown(DIK_D) || keyboard->IsKeyDown(DIK_RIGHT)) {
        keyMoveX += 1.0f;
    }

    float padMoveX = 0.0f;
    Vector2 stick = { 0.0f, 0.0f };
    if (!isReplayMode) {
        if (gamepad->IsDPadLeft()) {
            padMoveX -= 1.0f;
        }
        if (gamepad->IsDPadRight()) {
            padMoveX += 1.0f;
        }
        stick = gamepad->GetLeftStick();
        if (std::abs(stick.x) > 0.35f) {
            padMoveX += (stick.x > 0.0f) ? 1.0f : -1.0f;
        }
    }

    outState.moveX = std::clamp(keyMoveX + padMoveX, -1.0f, 1.0f);

    // 移動入力（Y軸）※主にはしごやダッシュ方向指定用
    float keyMoveY = 0.0f;
    if (keyboard->IsKeyDown(DIK_S) || keyboard->IsKeyDown(DIK_DOWN)) {
        keyMoveY -= 1.0f;
    }
    if (keyboard->IsKeyDown(DIK_W) || keyboard->IsKeyDown(DIK_UP)) {
        keyMoveY += 1.0f;
    }

    float padMoveY = 0.0f;
    if (!isReplayMode) {
        if (gamepad->IsDPadDown()) {
            padMoveY -= 1.0f;
        }
        if (gamepad->IsDPadUp()) {
            padMoveY += 1.0f;
        }
        if (std::abs(stick.y) > 0.25f) {
            padMoveY += (stick.y > 0.0f) ? 1.0f : -1.0f;
        }
    }

    outState.moveY = std::clamp(keyMoveY + padMoveY, -1.0f, 1.0f);

    // ジャンプ（キーボード SPACE / パッド Aボタン）
    outState.isJumpPressed = keyboard->IsKeyPressed(DIK_SPACE) || (!isReplayMode && gamepad->IsButtonPressed(GamepadButton::A));
    outState.isJumpHeld = keyboard->IsKeyDown(DIK_SPACE) || (!isReplayMode && gamepad->IsButtonDown(GamepadButton::A));
    outState.isJumpReleased = keyboard->IsKeyReleased(DIK_SPACE) || (!isReplayMode && gamepad->IsButtonReleased(GamepadButton::A));

    // ダッシュ（キーボード J / パッド Xボタン）
    outState.isDashPressed = keyboard->IsKeyPressed(DIK_J) || (!isReplayMode && gamepad->IsButtonPressed(GamepadButton::X));

    // 崖つかまり・壁つかみ（キーボード K / パッド RB または RT）
    bool isClingPad = !isReplayMode && (gamepad->IsButtonDown(GamepadButton::RB) || (gamepad->GetRightTrigger() > 0.3f));
    outState.isClingHeld = keyboard->IsKeyDown(DIK_K) || isClingPad;
}


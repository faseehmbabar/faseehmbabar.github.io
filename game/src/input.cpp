// Keyboard, controller, and optional mobile touch input.
#include "input.h"
#include "raylib.h"
#include <cmath>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#define KEEP_FOR_WEB extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define KEEP_FOR_WEB
#endif

// Raylib numbers the connected controllers from 0 to 3.
const int GAMEPAD_SLOTS = 4;

// These values are set by the touch buttons on the web page.
bool touchLeft = false;
bool touchRight = false;
bool touchJump = false;
bool touchJumpPressed = false;
bool touchJumpReleased = false;

// JavaScript calls this when a finger presses or releases a mobile control.
KEEP_FOR_WEB void SetTouchButtons(int left, int right, int jump) {
    touchLeft = left != 0;
    touchRight = right != 0;
    bool jumpIsDown = jump != 0;
    if (jumpIsDown && !touchJump) touchJumpPressed = true;
    if (!jumpIsDown && touchJump) touchJumpReleased = true;
    touchJump = jumpIsDown;
}

float MoveInput() {
    float move = 0;

    // Keyboard controls still work on computers.
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) move -= 1;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) move += 1;

    // Touch controls are only shown on the mobile version of the page.
    if (touchLeft) move -= 1;
    if (touchRight) move += 1;

    // Raylib maps common Xbox, PlayStation, and other controllers to these
    // standard buttons and axes. Check every controller slot, not just slot 0.
    for (int pad = 0; pad < GAMEPAD_SLOTS; pad++) {
        if (!IsGamepadAvailable(pad)) continue;

        if (IsGamepadButtonDown(pad, GAMEPAD_BUTTON_LEFT_FACE_LEFT)) move -= 1;
        if (IsGamepadButtonDown(pad, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) move += 1;

        float stick = GetGamepadAxisMovement(pad, GAMEPAD_AXIS_LEFT_X);
        if (fabsf(stick) > 0.3f) move += stick; // ignore small stick drift
    }

    // Keep the combined keyboard, controller, and touch value in range.
    if (move > 1) move = 1;
    if (move < -1) move = -1;
    return move;
}

bool JumpPressed() {
    if (touchJumpPressed) {
        touchJumpPressed = false;
        return true;
    }
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) return true;

    // The bottom face button is A on Xbox and Cross on PlayStation.
    for (int pad = 0; pad < GAMEPAD_SLOTS; pad++) {
        if (IsGamepadAvailable(pad) && IsGamepadButtonPressed(pad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) return true;
    }
    return false;
}

bool JumpReleased() {
    if (touchJumpReleased) {
        touchJumpReleased = false;
        return true;
    }
    if (IsKeyReleased(KEY_SPACE) || IsKeyReleased(KEY_W) || IsKeyReleased(KEY_UP)) return true;

    for (int pad = 0; pad < GAMEPAD_SLOTS; pad++) {
        if (IsGamepadAvailable(pad) && IsGamepadButtonReleased(pad, GAMEPAD_BUTTON_RIGHT_FACE_DOWN)) return true;
    }
    return false;
}

bool ConfirmPressed() {
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) return true;

    // The middle-right face button is Start/Menu on standard gamepad layouts.
    for (int pad = 0; pad < GAMEPAD_SLOTS; pad++) {
        if (IsGamepadAvailable(pad) && IsGamepadButtonPressed(pad, GAMEPAD_BUTTON_MIDDLE_RIGHT)) return true;
    }
    return false;
}

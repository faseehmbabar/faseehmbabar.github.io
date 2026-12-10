// player.cpp
#include "player.h"
#include "config.h"
#include "level.h"
#include "sprites.h"
#include <cmath>

// There is one player for the level, so other files can read this same value.
Player player;

Animation idleAnim;
Animation runAnim;
Animation jumpAnim;

// Thalion's jump sheet: frames 0-1 are the crouch before take-off and 13-14 the
// landing, so while in the air we only use frames 2 to 12.
const int JUMP_FIRST_FRAME = 2;
const int JUMP_LAST_FRAME = 12;

void LoadPlayerArt() {
	// The idle sheet has non-square frames, so its frame count is given below.
    idleAnim = LoadAnimation(ART_PLAYER_IDLE, 6.0f, 4);   // 4 frames of 64x80
    runAnim = LoadAnimation(ART_PLAYER_RUN, 14.0f);
    jumpAnim = LoadAnimation(ART_PLAYER_JUMP, 0.0f);
    // Feet positions measured from the PNGs (the run frames have empty space under the feet).
    SetAnchor(idleAnim, 32, 64);
    SetAnchor(runAnim, 45, 67);
    SetAnchor(jumpAnim, 24, 64);
}

void UnloadPlayerArt() {
    UnloadAnimation(idleAnim);
    UnloadAnimation(runAnim);
    UnloadAnimation(jumpAnim);
}

void ResetPlayer(Vector2 feet) {
	// The map stores the player's feet location; the box starts above that point.
    player.box = Rectangle{feet.x - PLAYER_WIDTH / 2, feet.y - PLAYER_HEIGHT, PLAYER_WIDTH, PLAYER_HEIGHT};
    player.velocity = Vector2{0, 0};
    player.onGround = true;
    player.facingLeft = false;
    player.coyoteTimer = 0;
    player.previousBottom = feet.y;
    player.animTime = 0;
}

// ----------------------------- input -----------------------------

float MoveInput() {
	// Keyboard and controller input are added together, then limited to -1..1.
    float move = 0;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) move -= 1;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) move += 1;
    if (IsGamepadAvailable(0)) {
        if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_LEFT)) move -= 1;
        if (IsGamepadButtonDown(0, GAMEPAD_BUTTON_LEFT_FACE_RIGHT)) move += 1;
        float stick = GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X);
        if (fabsf(stick) > 0.3f) move += stick;
    }
    if (move > 1) move = 1;
    if (move < -1) move = -1;
    return move;
}

bool JumpPressed() {
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) return true;
    return IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
}

bool JumpReleased() {
    if (IsKeyReleased(KEY_SPACE) || IsKeyReleased(KEY_W) || IsKeyReleased(KEY_UP)) return true;
    return IsGamepadAvailable(0) && IsGamepadButtonReleased(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
}

bool ConfirmPressed() {
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_R)) return true;
    return IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT);
}

// ----------------------------- update -----------------------------

// Moves `value` towards `target` by at most `step`.
float MoveTowards(float value, float target, float step) {
	// This prevents the speed from jumping past the requested target.
    if (value < target) {
        value += step;
        if (value > target) value = target;
        return value;
    }

    if (value > target) {
        value -= step;
        if (value < target) value = target;
        return value;
    }

    return value;
}

void UpdatePlayer(float dt) {
    player.previousBottom = player.box.y + player.box.height;

	// Work out left/right speed. Air movement is weaker than ground movement.
    float move = MoveInput();
    float targetSpeed = move * WALK_SPEED;
    float accel;
    if (!player.onGround) accel = AIR_ACCEL;
    else if (move == 0) accel = GROUND_DECEL;
    else accel = GROUND_ACCEL;
    player.velocity.x = MoveTowards(player.velocity.x, targetSpeed, accel * dt);
    if (move < 0) player.facingLeft = true;
    if (move > 0) player.facingLeft = false;

	// Refresh the jump grace timer while grounded; count it down in the air.
    if (player.onGround) player.coyoteTimer = COYOTE_TIME;
    else player.coyoteTimer -= dt;

    if (JumpPressed() && player.coyoteTimer > 0) {
        player.velocity.y = -JUMP_SPEED;
        player.coyoteTimer = 0;
        player.onGround = false;
    }
	// Releasing jump cuts the upward speed, giving a shorter jump.
    if (JumpReleased() && player.velocity.y < 0) player.velocity.y *= JUMP_CUT;

    player.velocity.y += GRAVITY * dt;
    if (player.velocity.y > MAX_FALL_SPEED) player.velocity.y = MAX_FALL_SPEED;

    bool hitWall;
    MoveAndCollide(player.box, player.velocity, dt, player.onGround, hitWall);
    player.animTime += dt;
}

void BouncePlayer() {
    player.velocity.y = -STOMP_BOUNCE;
    player.onGround = false;
}

// ----------------------------- draw -----------------------------

void DrawPlayer(Color tint) {
	// Draw the sprite from its feet so it lines up with the collision box.
    float feetX = player.box.x + player.box.width / 2;
    float feetY = player.box.y + player.box.height;
    bool moving = fabsf(player.velocity.x) > 20.0f;

    if (!player.onGround && jumpAnim.loaded) {
        // Pick the jump frame from vertical speed so the pose follows the arc:
        // going up fast = first frame, falling fast = last frame.
        float t = (player.velocity.y + JUMP_SPEED) / (2 * JUMP_SPEED);
        if (t < 0) t = 0;
        if (t > 1) t = 1;
        int last = JUMP_LAST_FRAME < jumpAnim.frameCount ? JUMP_LAST_FRAME : jumpAnim.frameCount - 1;
        int first = JUMP_FIRST_FRAME <= last ? JUMP_FIRST_FRAME : 0;
        int frame = first + (int)(t * (last - first) + 0.5f);
        DrawAnimation(jumpAnim, frame, feetX, feetY, PLAYER_SCALE, player.facingLeft, tint);
    } else if (moving && runAnim.loaded) {
        DrawAnimation(runAnim, LoopingFrame(runAnim, player.animTime), feetX, feetY,
                      PLAYER_SCALE, player.facingLeft, tint);
    } else if (idleAnim.loaded) {
        DrawAnimation(idleAnim, LoopingFrame(idleAnim, player.animTime), feetX, feetY,
                      PLAYER_SCALE, player.facingLeft, tint);
    } else if (runAnim.loaded) {
        // No idle sheet yet: stand still on the first run frame.
        DrawAnimation(runAnim, 0, feetX, feetY, PLAYER_SCALE, player.facingLeft, tint);
    } else {
        DrawRectangleRec(player.box, Color{60, 200, 90, 255});   // placeholder
    }
}

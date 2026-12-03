// player.h
#ifndef PLAYER_H
#define PLAYER_H

#include "raylib.h"

struct Player {
    Rectangle box;        // collision box in level pixels
    Vector2 velocity;
    bool onGround;
    bool facingLeft;
    float coyoteTimer;    // time left to jump after leaving a ledge
    float previousBottom; // bottom of the box last frame (used to detect stomps)
    float animTime;
};

extern Player player;

void LoadPlayerArt();
void UnloadPlayerArt();
void ResetPlayer(Vector2 feet);
void UpdatePlayer(float dt);              // reads input, applies physics and collisions
void BouncePlayer();                      // small hop after stomping an enemy
void DrawPlayer(Color tint);

// Input helpers (keyboard + controller), also used by main.cpp
bool JumpPressed();
bool ConfirmPressed();                    // Enter / R / controller Start: start or retry

#endif

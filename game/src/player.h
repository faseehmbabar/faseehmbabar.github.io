// Player data and the functions used by the rest of the game.
#ifndef PLAYER_H
#define PLAYER_H

#include "raylib.h"

struct Player {
    Rectangle box;        // position and size of the invisible collision box
    Vector2 velocity;     // horizontal and vertical speed
    bool onGround;        // true after landing on a solid tile
    bool facingLeft;      // tells the drawing code which way to flip the art
    float coyoteTimer;    // small grace period for jumping after a ledge
    float previousBottom; // old foot position, used to tell if a hit was a stomp
    float animTime;       // seconds since the animation timer was reset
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

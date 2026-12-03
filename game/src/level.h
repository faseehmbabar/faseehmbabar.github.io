// level.h
// The level is drawn as text in level.cpp. Each character is one 45x45 tile.
#ifndef LEVEL_H
#define LEVEL_H

#include "raylib.h"
#include "config.h"

extern int levelWidth;                  // in pixels
extern Vector2 playerStart;             // feet position of the player at the start
extern Vector2 enemySpawns[MAX_ENEMIES];
extern int enemySpawnCount;

void LoadLevelArt();
void UnloadLevelArt();

// Rebuilds the level from the text map (coins come back, spawn points found).
void ResetLevel();

bool IsSolidTile(int col, int row);

// Moves a box by velocity * dt and stops it at solid tiles.
// onGround becomes true when the box lands on something; hitWall when it bumps sideways.
void MoveAndCollide(Rectangle &box, Vector2 &velocity, float dt, bool &onGround, bool &hitWall);

// True if there is solid ground just under the given point (used by enemies to avoid ledges).
bool IsGroundBelow(float x, float feetY);

int CollectCoins(Rectangle box);        // returns how many coins the box picked up
bool ReachedFlag(Rectangle box);

void DrawBackground(float cameraX);     // draws in screen space (parallax)
void DrawLevel(float cameraX);          // draws in world space (call inside BeginMode2D)

#endif

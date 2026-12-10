// Animation information and helper functions for drawing sprite sheets.
#ifndef SPRITES_H
#define SPRITES_H

#include "raylib.h"

struct Animation {
    Texture2D texture; // the full image loaded by raylib
    bool loaded;       // false if the PNG was missing -> the game draws a placeholder
    int frameW;
    int frameH;
    int frameCount;
    float fps;         // frames per second when looping
    float anchorX;     // where the character's feet are inside one frame (in frame pixels)
    float anchorY;
};

// Loads a horizontal strip of frames. A missing file is not an error.
// frames = 0 means "square frames, count them for me".
Animation LoadAnimation(const char *path, float fps, int frames = 0);

// Moves the "feet" point if the art has empty space under or beside the character.
void SetAnchor(Animation &anim, float x, float y);

// Which frame to show after `time` seconds of looping.
int LoopingFrame(const Animation &anim, float time);

// Draws a frame so its feet land on (feetX, feetY). Flips when facing left.
// tint WHITE = normal colours, RED = flash red, etc.
void DrawAnimation(const Animation &anim, int frame, float feetX, float feetY,
                   float scale, bool facingLeft, Color tint);

void UnloadAnimation(Animation &anim);

// Plain picture (background, tile, tree). Returns texture.id == 0 if missing.
Texture2D LoadOptionalTexture(const char *path);

#endif

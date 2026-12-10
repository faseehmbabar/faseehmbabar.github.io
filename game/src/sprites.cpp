// sprites.cpp
#include "sprites.h"
#include <cmath>

Texture2D LoadOptionalTexture(const char *path) {
    Texture2D texture = {};
    if (FileExists(path)) {
        texture = LoadTexture(path);
        // Use nearest-pixel scaling so enlarged pixel art stays sharp.
        SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    }
    return texture;
}

Animation LoadAnimation(const char *path, float fps, int frames) {
    Animation anim = {};
    anim.texture = LoadOptionalTexture(path);
    anim.loaded = anim.texture.id != 0;
    anim.fps = fps;
    if (!anim.loaded) return anim;

    // A sprite sheet is one row of pictures, so the image height is one frame.
    anim.frameH = anim.texture.height;
    if (frames > 0) {
        // We were told how many frames there are: 256 wide / 4 frames = 64 wide each.
        anim.frameCount = frames;
        anim.frameW = anim.texture.width / frames;
    } else {
        // Square frames side by side: a 640x80 strip holds 8 frames of 80x80.
        anim.frameW = anim.texture.height;
        anim.frameCount = anim.texture.width / anim.frameW;
        if (anim.frameCount < 1) {        // a single picture that is taller than wide
            anim.frameW = anim.texture.width;
            anim.frameCount = 1;
        }
    }
    // Default feet point: bottom-centre of the frame.
    anim.anchorX = anim.frameW / 2.0f;
    anim.anchorY = (float)anim.frameH;
    return anim;
}

void SetAnchor(Animation &anim, float x, float y) {
    anim.anchorX = x;
    anim.anchorY = y;
}

int LoopingFrame(const Animation &anim, float time) {
	// Convert elapsed time to a frame number, then wrap back to frame zero.
    if (!anim.loaded) return 0;
    return (int)(time * anim.fps) % anim.frameCount;
}

void DrawAnimation(const Animation &anim, int frame, float feetX, float feetY,
                   float scale, bool facingLeft, Color tint) {
    if (!anim.loaded) return;
    if (frame < 0) frame = 0;
    if (frame >= anim.frameCount) frame = anim.frameCount - 1;

    // 'source' selects one frame from the full sprite sheet.
    Rectangle source = {(float)(frame * anim.frameW), 0, (float)anim.frameW, (float)anim.frameH};
    float anchorX = anim.anchorX;
    if (facingLeft) {
        source.width = -source.width;       // negative width = mirror image in raylib
        anchorX = anim.frameW - anim.anchorX;
    }
    // Whole-pixel positions keep the pixel art crisp while things move smoothly.
    // 'dest' is where that frame appears after scaling it up for the game.
    Rectangle dest = {roundf(feetX - anchorX * scale), roundf(feetY - anim.anchorY * scale),
                      anim.frameW * scale, anim.frameH * scale};
    DrawTexturePro(anim.texture, source, dest, Vector2{0, 0}, 0.0f, tint);
}

void UnloadAnimation(Animation &anim) {
    if (anim.loaded) UnloadTexture(anim.texture);
    anim.loaded = false;
}

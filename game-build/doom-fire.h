#ifndef DOOM_FIRE_H
#define DOOM_FIRE_H

#include "raylib.h"

const int DOOM_FIRE_WIDTH = 200;
const int DOOM_FIRE_HEIGHT = 113;

struct DoomFire {
    int heat[DOOM_FIRE_WIDTH * DOOM_FIRE_HEIGHT];
    int ticks;
    int coolRow;
    bool finished;
};

void InitDoomFire(DoomFire *fire);
void StartDoomFire(DoomFire *fire);
void UpdateDoomFire(DoomFire *fire);
void DrawDoomFire(const DoomFire *fire, int screenWidth, int screenHeight);
bool IsDoomFireFinished(const DoomFire *fire);

#endif

#include "doom-fire.h"

static const int FIRE_PALETTE_SIZE = 37;
static const Color FIRE_PALETTE[FIRE_PALETTE_SIZE] = {
    {0,0,0,0}, {7,7,7,255}, {31,7,7,255}, {47,15,7,255}, {71,15,7,255},
    {87,23,7,255}, {103,31,7,255}, {119,31,7,255}, {143,39,7,255}, {159,47,7,255},
    {175,63,7,255}, {191,71,7,255}, {199,71,7,255}, {223,79,7,255}, {223,87,7,255},
    {223,87,7,255}, {215,95,7,255}, {215,95,7,255}, {215,103,15,255}, {207,111,15,255},
    {207,119,15,255}, {207,127,15,255}, {207,135,23,255}, {199,135,23,255}, {199,143,23,255},
    {199,151,31,255}, {191,159,31,255}, {191,159,31,255}, {191,167,39,255}, {191,167,39,255},
    {191,175,47,255}, {183,175,47,255}, {183,183,47,255}, {183,183,55,255}, {207,207,111,255},
    {223,223,159,255}, {239,239,199,255}
};

void InitDoomFire(DoomFire *fire) {
    for (int i = 0; i < DOOM_FIRE_WIDTH * DOOM_FIRE_HEIGHT; i++) fire->heat[i] = 0;
    fire->ticks = 0;
    fire->coolRow = DOOM_FIRE_HEIGHT;
    fire->finished = true;
}

void StartDoomFire(DoomFire *fire) {
    for (int i = 0; i < DOOM_FIRE_WIDTH * DOOM_FIRE_HEIGHT; i++) fire->heat[i] = 0;
    for (int x = 0; x < DOOM_FIRE_WIDTH; x++)
        fire->heat[(DOOM_FIRE_HEIGHT - 1) * DOOM_FIRE_WIDTH + x] = 36;
    fire->ticks = 0;
    fire->coolRow = DOOM_FIRE_HEIGHT - 1;
    fire->finished = false;
}

void UpdateDoomFire(DoomFire *fire) {
    if (fire->finished) return;
    fire->ticks++;

    // Keep the source hot briefly, then switch it off row-by-row to extinguish upward.
    if (fire->ticks > 55 && fire->coolRow >= 0 && fire->ticks % 2 == 0) {
        for (int x = 0; x < DOOM_FIRE_WIDTH; x++)
            fire->heat[fire->coolRow * DOOM_FIRE_WIDTH + x] = 0;
        fire->coolRow--;
    }

    for (int y = DOOM_FIRE_HEIGHT - 1; y > 0; y--) {
        for (int x = 0; x < DOOM_FIRE_WIDTH; x++) {
            int source = y * DOOM_FIRE_WIDTH + x;
            int heat = fire->heat[source];
            int decay = GetRandomValue(0, 1);
            int horizontalShift = GetRandomValue(0, 3);
            int destinationX = x - horizontalShift + 1;
            if (destinationX < 0) destinationX = 0;
            if (destinationX >= DOOM_FIRE_WIDTH) destinationX = DOOM_FIRE_WIDTH - 1;
            int destinationY = y - (GetRandomValue(0, 18) == 0 ? 2 : 1);
            if (destinationY < 0) destinationY = 0;
            int destination = destinationY * DOOM_FIRE_WIDTH + destinationX;
            fire->heat[destination] = heat > decay ? heat - decay : 0;
        }
    }

    if (fire->coolRow < 0) {
        bool hasHeat = false;
        for (int i = 0; i < DOOM_FIRE_WIDTH * DOOM_FIRE_HEIGHT; i++) {
            if (fire->heat[i] > 0) { hasHeat = true; break; }
        }
        if (!hasHeat) fire->finished = true;
    }
}

void DrawDoomFire(const DoomFire *fire, int screenWidth, int screenHeight) {
    float cellWidth = (float)screenWidth / (float)DOOM_FIRE_WIDTH;
    float cellHeight = (float)screenHeight / (float)DOOM_FIRE_HEIGHT;
    for (int y = 0; y < DOOM_FIRE_HEIGHT; y++) {
        for (int x = 0; x < DOOM_FIRE_WIDTH; x++) {
            int heat = fire->heat[y * DOOM_FIRE_WIDTH + x];
            if (heat <= 0) continue;
            if (heat >= FIRE_PALETTE_SIZE) heat = FIRE_PALETTE_SIZE - 1;
            DrawRectangle((int)(x * cellWidth), (int)(y * cellHeight),
                          (int)(cellWidth + 1.0f), (int)(cellHeight + 1.0f), FIRE_PALETTE[heat]);
        }
    }
}

bool IsDoomFireFinished(const DoomFire *fire) {
    return fire->finished;
}

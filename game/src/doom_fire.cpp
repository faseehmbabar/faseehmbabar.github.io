// doom_fire.cpp
// Same algorithm as our doom.cpp side project: every pixel copies the heat of the
// pixel below it, minus a random 0 or 1, and drifts left a little (wind).
// Changes for the game:
//   * classic palette only, and heat 0 is transparent so the game shows through
//   * pixel size comes from config.h so the fire grid covers the window exactly
//   * the fire is written into one texture and drawn in a single call
//     (instead of 14,400 DrawRectangle calls every frame)
//   * the simulation runs 60 steps per second on any monitor (60 Hz or 144 Hz)
#include "doom_fire.h"
#include "config.h"
#include "raylib.h"



// Total number of small squares in the fire grid.
const int NUMBER_OF_PIXELS = FIRE_WIDTH * FIRE_HEIGHT;

// Classic Doom fire palette: index = heat, 0 (cold) ... 37 (white hot).
const Color FIRE_PALETTE[FIRE_MAX_INTENSITY + 1] = {
    {0, 0, 0, 0},       {7, 7, 7, 255},       {31, 7, 7, 255},      {47, 15, 7, 255},     {71, 15, 7, 255},
    {87, 23, 7, 255},   {103, 31, 7, 255},    {119, 31, 7, 255},    {143, 39, 7, 255},    {159, 47, 7, 255},
    {175, 63, 7, 255},  {191, 71, 7, 255},    {199, 71, 7, 255},    {223, 79, 7, 255},    {223, 87, 7, 255},
    {223, 87, 7, 255},  {215, 95, 7, 255},    {215, 95, 7, 255},    {215, 103, 15, 255},  {207, 111, 15, 255},
    {207, 119, 15, 255},{207, 127, 15, 255},  {207, 135, 23, 255},  {199, 135, 23, 255},  {199, 143, 23, 255},
    {199, 151, 31, 255},{191, 159, 31, 255},  {191, 159, 31, 255},  {191, 167, 39, 255},  {191, 167, 39, 255},
    {191, 175, 47, 255},{183, 175, 47, 255},  {183, 183, 47, 255},  {183, 183, 55, 255},  {207, 207, 111, 255},
    {223, 223, 159, 255},{239, 239, 199, 255},{255, 255, 255, 255}
};

int firePixelsArray[NUMBER_OF_PIXELS];   // heat of every fire pixel
Color fireColors[NUMBER_OF_PIXELS];      // the same pixels as colours, uploaded to the GPU
Texture2D fireTexture;
bool sourceOn = false;
bool burning = false;
float stepTimer = 0;

void InitFire() {
	// Start with a transparent texture so the level shows through cold areas.
    for (int i = 0; i < NUMBER_OF_PIXELS; i++) firePixelsArray[i] = 0;
    Image image = GenImageColor(FIRE_WIDTH, FIRE_HEIGHT, BLANK);
    fireTexture = LoadTextureFromImage(image);
    UnloadImage(image);
    SetTextureFilter(fireTexture, TEXTURE_FILTER_POINT);   // keep the big chunky pixels sharp
}

void UnloadFire() {
    UnloadTexture(fireTexture);
}

void StartFire() {
    // createFireSource() from doom.cpp: the bottom row is set to full heat.
    for (int column = 0; column < FIRE_WIDTH; column++) {
        int pixelIndex = (NUMBER_OF_PIXELS - FIRE_WIDTH) + column;
        firePixelsArray[pixelIndex] = FIRE_MAX_INTENSITY;
    }
    // Keep feeding heat into the bottom row until StopFireSource is called.
    sourceOn = true;
    burning = true;
    stepTimer = 0;
}

void StopFireSource() {
    sourceOn = false;
}

// decreaseFireSource() from doom.cpp: cool the bottom row by a random amount.
void decreaseFireSource() {
    for (int column = 0; column < FIRE_WIDTH; column++) {
        int pixelIndex = (NUMBER_OF_PIXELS - FIRE_WIDTH) + column;
        int currentIntensity = firePixelsArray[pixelIndex];
        if (currentIntensity > 0) {
            int decay = GetRandomValue(0, 14);
            int newIntensity = currentIntensity - decay;
            if (newIntensity < 0) newIntensity = 0;
            firePixelsArray[pixelIndex] = newIntensity;
        }
    }
}

// updateFireIntensityPerPixel() from doom.cpp
void updateFireIntensityPerPixel(int currentPixelIndex) {
	// Heat moves upward from the square below and cools as it travels.
    int belowPixelIndex = currentPixelIndex + FIRE_WIDTH;
    if (belowPixelIndex >= NUMBER_OF_PIXELS) return;

    int decay = GetRandomValue(0, 1);
    // Once the source is off we cool one extra step per row, so the flames
    // collapse quickly instead of floating over the level for seconds.
    int cooling = sourceOn ? 0 : 1;
    int belowPixelFireIntensity = firePixelsArray[belowPixelIndex];
    int newFireIntensity = belowPixelFireIntensity - decay - cooling;
    if (newFireIntensity < 0) newFireIntensity = 0;

    int targetIndex = currentPixelIndex - decay;   // the "- decay" makes the flames lean (wind)
    if (targetIndex >= 0) firePixelsArray[targetIndex] = newFireIntensity;
}

// calculateFirePropagation() from doom.cpp, plus a check whether anything is still hot.
void calculateFirePropagation() {
	// Update each square, then check whether any heat remains.
    for (int column = 0; column < FIRE_WIDTH; column++) {
        for (int row = 0; row < FIRE_HEIGHT; row++) {
            updateFireIntensityPerPixel(column + FIRE_WIDTH * row);
        }
    }
    burning = false;
    for (int i = 0; i < NUMBER_OF_PIXELS; i++) {
        if (firePixelsArray[i] > 0) {
            burning = true;
            break;
        }
    }
}

void UpdateFire(float dt) {
    if (!burning) return;
    // Run the simulation at 60 updates per second, even if drawing is faster.
    const float STEP = 1.0f / 60.0f;
    stepTimer += dt;
    while (stepTimer >= STEP) {
        if (!sourceOn) decreaseFireSource();
        calculateFirePropagation();
        stepTimer -= STEP;
    }
}

void DrawFire() {
    if (!burning) return;
    // renderFire() from doom.cpp, but into a colour array instead of rectangles.
    for (int i = 0; i < NUMBER_OF_PIXELS; i++) {
        int heat = firePixelsArray[i];
        fireColors[i] = FIRE_PALETTE[heat];
        if (heat < 8) fireColors[i].a = (unsigned char)(heat * 32);   // soft, smoky edges
    }
    // Turn the heat numbers into colours and upload the grid to the GPU.
    UpdateTexture(fireTexture, fireColors);
    Rectangle source = {0, 0, (float)FIRE_WIDTH, (float)FIRE_HEIGHT};
    Rectangle dest = {0, 0, (float)(FIRE_WIDTH * FIRE_PIXEL_SIZE), (float)(FIRE_HEIGHT * FIRE_PIXEL_SIZE)};
    DrawTexturePro(fireTexture, source, dest, Vector2{0, 0}, 0.0f, WHITE);
}

bool IsFireBurning() {
    return burning;
}

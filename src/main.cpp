#include "raylib.h"
#include "doom-fire.h"
#include <emscripten/emscripten.h>

// Fixed-lane endless runner. Gameplay uses fixed-size arrays and plain functions.
const int SCREEN_W = 800;
const int SCREEN_H = 450;
const int GROUND_Y = 365;
const int OBSTACLE_COUNT = 8;
const float PLAYER_X = 112.0f;
const float PLAYER_DRAW_SIZE = 80.0f;
const float GRAVITY = 1550.0f;
const float JUMP_SPEED = -620.0f;
const float START_SPEED = 300.0f;
const float MAX_SPEED = 520.0f;

enum GameState { WAITING, FIRE_TRANSITION, RUNNING, GAME_OVER };
enum ObstacleKind { OBSTACLE_CACTUS, OBSTACLE_ENEMY, OBSTACLE_OBJECT };
enum ArtKind { ART_BACKGROUND, ART_GROUND, ART_PLATFORM, ART_CACTUS, ART_ENEMY, ART_OBJECT, ART_COUNT };
struct Player {
    float y;
    float velocityY;
    int runFrame;
    int jumpFrame;
    float frameTimer;
    bool grounded;
};
struct Obstacle {
    float x;
    float width;
    float height;
    int kind;
    bool active;
};
struct SpriteSheet {
    Texture2D texture;
    int frameWidth;
    int frameHeight;
    int frameCount;
    bool loaded;
};
struct ArtAsset {
    Texture2D texture;
    bool loaded;
};

Player player;
Obstacle obstacles[OBSTACLE_COUNT];
SpriteSheet runSheet;
SpriteSheet jumpSheet;
ArtAsset worldArt[ART_COUNT];
DoomFire fireEffect;
GameState gameState = WAITING;
bool deathAfterFire = false;
float elapsedSeconds = 0.0f;
float scrollSpeed = START_SPEED;
float groundDashOffset = 0.0f;
float backgroundScrollOffset = 0.0f;
int score = 0;

const char *ART_PATHS[ART_COUNT] = {
    "assets/game-art/background.png",
    "assets/game-art/ground.png",
    "assets/game-art/platform.png",
    "assets/game-art/cactus.png",
    "assets/game-art/enemy.png",
    "assets/game-art/object.png"
};

void LoadWorldArt(void) {
    for (int i = 0; i < ART_COUNT; i++) {
        worldArt[i].loaded = false;
        if (FileExists(ART_PATHS[i])) {
            worldArt[i].texture = LoadTexture(ART_PATHS[i]);
            worldArt[i].loaded = worldArt[i].texture.id != 0;
            if (worldArt[i].loaded) SetTextureFilter(worldArt[i].texture, TEXTURE_FILTER_POINT);
        }
    }
}

void UnloadWorldArt(void) {
    for (int i = 0; i < ART_COUNT; i++) {
        if (worldArt[i].loaded) UnloadTexture(worldArt[i].texture);
    }
}

void StartFireTransition(bool afterDeath) {
    deathAfterFire = afterDeath;
    gameState = FIRE_TRANSITION;
    StartDoomFire(&fireEffect);
}

void ResetRun(void) {
    player.y = (float)GROUND_Y - PLAYER_DRAW_SIZE;
    player.velocityY = 0.0f;
    player.runFrame = 0;
    player.jumpFrame = 0;
    player.frameTimer = 0.0f;
    player.grounded = true;
    elapsedSeconds = 0.0f;
    scrollSpeed = START_SPEED;
    groundDashOffset = 0.0f;
    backgroundScrollOffset = 0.0f;
    score = 0;
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        obstacles[i].x = 850.0f + (float)i * 390.0f;
        obstacles[i].width = (i % 3 == 0) ? 54.0f : 38.0f;
        obstacles[i].height = (i % 3 == 0) ? 68.0f : 48.0f;
        obstacles[i].kind = i % 3;
        obstacles[i].active = true;
    }
    gameState = RUNNING;
}

bool JumpPressed(void) {
    bool keyboard = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP);
    bool controller = IsGamepadAvailable(0) &&
        (IsGamepadButtonPressed(0, GAMEPAD_BUTTON_RIGHT_FACE_DOWN) ||
         IsGamepadButtonPressed(0, GAMEPAD_BUTTON_LEFT_FACE_DOWN));
    return keyboard || controller;
}

void DrawRunner(void) {
    Rectangle destination = {PLAYER_X, player.y, PLAYER_DRAW_SIZE, PLAYER_DRAW_SIZE};
    if (!player.grounded && jumpSheet.loaded) {
        Rectangle source = {(float)(player.jumpFrame % jumpSheet.frameCount) * jumpSheet.frameWidth,
                            0.0f, (float)jumpSheet.frameWidth, (float)jumpSheet.frameHeight};
        DrawTexturePro(jumpSheet.texture, source, destination, (Vector2){0, 0}, 0.0f, WHITE);
    } else if (player.grounded && runSheet.loaded) {
        Rectangle source = {(float)(player.runFrame % runSheet.frameCount) * runSheet.frameWidth,
                            0.0f, (float)runSheet.frameWidth, (float)runSheet.frameHeight};
        DrawTexturePro(runSheet.texture, source, destination, (Vector2){0, 0}, 0.0f, WHITE);
    } else {
        DrawRectangleRounded((Rectangle){PLAYER_X + 18, player.y + 8, 44, 68}, 0.25f, 6,
                             (Color){73, 194, 111, 255});
    }
}

void DrawObstacle(Obstacle obstacle) {
    float baseY = (float)GROUND_Y;
    int artKind = obstacle.kind == OBSTACLE_ENEMY ? ART_ENEMY :
                  (obstacle.kind == OBSTACLE_OBJECT ? ART_OBJECT : ART_CACTUS);
    if (worldArt[artKind].loaded) {
        Texture2D texture = worldArt[artKind].texture;
        Rectangle source = {0, 0, (float)texture.width, (float)texture.height};
        Rectangle destination = {obstacle.x, baseY - obstacle.height, obstacle.width, obstacle.height};
        DrawTexturePro(texture, source, destination, (Vector2){0, 0}, 0, WHITE);
        return;
    }

    if (obstacle.kind == OBSTACLE_ENEMY) {
        float y = baseY - obstacle.height + 12.0f;
        Color body = (Color){224, 107, 82, 255};
        DrawTriangle((Vector2){obstacle.x + 8, y + 16}, (Vector2){obstacle.x + 2, y},
                     (Vector2){obstacle.x + obstacle.width * 0.48f, y + 11}, body);
        DrawTriangle((Vector2){obstacle.x + obstacle.width - 8, y + 16},
                     (Vector2){obstacle.x + obstacle.width - 2, y},
                     (Vector2){obstacle.x + obstacle.width * 0.52f, y + 11}, body);
        DrawEllipse((int)(obstacle.x + obstacle.width / 2), (int)(y + 18),
                    obstacle.width * 0.32f, 12.0f, body);
        DrawCircle((int)(obstacle.x + obstacle.width / 2 + 6), (int)(y + 16), 2, WHITE);
        return;
    }

    if (obstacle.kind == OBSTACLE_OBJECT) {
        DrawPoly((Vector2){obstacle.x + obstacle.width / 2, baseY - obstacle.height / 2},
                 6, obstacle.width * 0.55f, 0.0f, (Color){178, 151, 104, 255});
        DrawLine((int)(obstacle.x + 12), (int)(baseY - 12),
                 (int)(obstacle.x + obstacle.width - 10), (int)(baseY - obstacle.height + 12),
                 (Color){215, 189, 139, 255});
        return;
    }

    float bodyX = obstacle.x + obstacle.width * 0.36f;
    float bodyW = obstacle.width * 0.3f;
    float bodyY = baseY - obstacle.height;
    Color green = (Color){57, 148, 85, 255};
    Color lightGreen = (Color){99, 196, 113, 255};
    DrawRectangleRounded((Rectangle){bodyX, bodyY, bodyW, obstacle.height}, 0.3f, 5, green);
    DrawRectangle((int)(bodyX + 4), (int)bodyY + 5, 4, (int)obstacle.height - 10, lightGreen);
    if (obstacle.width > 45.0f) {
        float armY = bodyY + obstacle.height * 0.48f;
        DrawRectangleRounded((Rectangle){obstacle.x, armY, obstacle.width * 0.38f, 10}, 0.4f, 4, green);
        DrawRectangleRounded((Rectangle){obstacle.x + 2, armY - 17, 10, 22}, 0.4f, 4, green);
        DrawRectangleRounded((Rectangle){bodyX + bodyW - 2, bodyY + obstacle.height * 0.3f,
                                          obstacle.width * 0.32f, 9}, 0.4f, 4, green);
        DrawRectangleRounded((Rectangle){obstacle.x + obstacle.width - 11,
                                          bodyY + obstacle.height * 0.3f - 16, 10, 22}, 0.4f, 4, green);
    }
}

void UpdateRun(float dt) {
    elapsedSeconds += dt;
    scrollSpeed = START_SPEED + elapsedSeconds * 8.0f;
    if (scrollSpeed > MAX_SPEED) scrollSpeed = MAX_SPEED;
    score = (int)(elapsedSeconds * 10.0f);
    groundDashOffset += scrollSpeed * dt;
    if (groundDashOffset > 10000.0f) groundDashOffset = 0.0f;
    backgroundScrollOffset += scrollSpeed * dt * 0.12f;
    if (backgroundScrollOffset >= SCREEN_W) backgroundScrollOffset -= SCREEN_W;

    if (JumpPressed() && player.grounded) {
        player.velocityY = JUMP_SPEED;
        player.grounded = false;
        player.jumpFrame = 0;
        player.frameTimer = 0.0f;
    }
    if (!player.grounded) {
        player.velocityY += GRAVITY * dt;
        player.y += player.velocityY * dt;
        player.frameTimer += dt;
        if (player.frameTimer >= 0.055f) {
            player.frameTimer = 0.0f;
            if (player.jumpFrame < jumpSheet.frameCount - 1) player.jumpFrame++;
        }
        if (player.y + PLAYER_DRAW_SIZE >= GROUND_Y) {
            player.y = (float)GROUND_Y - PLAYER_DRAW_SIZE;
            player.velocityY = 0.0f;
            player.grounded = true;
            player.runFrame = 0;
            player.frameTimer = 0.0f;
        }
    } else {
        player.frameTimer += dt;
        if (player.frameTimer >= 0.09f) {
            player.runFrame = (player.runFrame + 1) % runSheet.frameCount;
            player.frameTimer = 0.0f;
        }
    }

    Rectangle playerHitbox = {PLAYER_X + 22.0f, player.y + 16.0f, 43.0f, 59.0f};
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        if (!obstacles[i].active) continue;
        obstacles[i].x -= scrollSpeed * dt;
        Rectangle hazard = {obstacles[i].x + obstacles[i].width * 0.22f,
                            (float)GROUND_Y - obstacles[i].height + 7.0f,
                            obstacles[i].width * 0.56f, obstacles[i].height - 7.0f};
        if (CheckCollisionRecs(playerHitbox, hazard)) {
            StartFireTransition(true);
            return;
        }
        if (obstacles[i].x + obstacles[i].width < -5.0f) {
            float rightmost = (float)SCREEN_W;
            for (int j = 0; j < OBSTACLE_COUNT; j++) {
                if (obstacles[j].x > rightmost) rightmost = obstacles[j].x;
            }
            int variation = GetRandomValue(0, 2);
            obstacles[i].width = variation == 2 ? 54.0f : 38.0f;
            obstacles[i].height = variation == 0 ? 48.0f : (variation == 1 ? 60.0f : 72.0f);
            obstacles[i].kind = GetRandomValue(0, 2);
            obstacles[i].x = rightmost + (float)GetRandomValue(300, 470);
        }
    }
}

void DrawWorld(void) {
    ClearBackground((Color){19, 24, 31, 255});
    if (worldArt[ART_BACKGROUND].loaded) {
        Texture2D background = worldArt[ART_BACKGROUND].texture;
        Rectangle source = {0, 0, (float)background.width, (float)background.height};
        float x = -backgroundScrollOffset;
        while (x < SCREEN_W) {
            DrawTexturePro(background, source, (Rectangle){x, 0, SCREEN_W, SCREEN_H},
                           (Vector2){0, 0}, 0, WHITE);
            x += SCREEN_W;
        }
    }

    int floorArtKind = worldArt[ART_GROUND].loaded ? ART_GROUND : ART_PLATFORM;
    if (worldArt[floorArtKind].loaded) {
        Texture2D floor = worldArt[floorArtKind].texture;
        float tileWidth = (float)floor.width;
        float offset = groundDashOffset;
        while (offset >= tileWidth) offset -= tileWidth;
        Rectangle source = {0, 0, (float)floor.width, (float)floor.height};
        for (float x = -offset; x < SCREEN_W; x += tileWidth) {
            DrawTexturePro(floor, source, (Rectangle){x, GROUND_Y, tileWidth, SCREEN_H - GROUND_Y},
                           (Vector2){0, 0}, 0, WHITE);
        }
    } else {
        DrawRectangle(0, GROUND_Y, SCREEN_W, SCREEN_H - GROUND_Y, (Color){36, 42, 47, 255});
        DrawLine(0, GROUND_Y, SCREEN_W, GROUND_Y, (Color){159, 169, 157, 255});
        float offset = groundDashOffset;
        while (offset >= 70.0f) offset -= 70.0f;
        for (int i = 0; i < 13; i++) {
            float x = (float)i * 70.0f - offset;
            DrawRectangle((int)x, GROUND_Y + 24, 28, 3, (Color){74, 83, 83, 255});
        }
    }
    for (int i = 0; i < OBSTACLE_COUNT; i++) {
        if (obstacles[i].active) DrawObstacle(obstacles[i]);
    }
    DrawRunner();
    DrawText(TextFormat("SCORE  %04i", score), 28, 24, 22, RAYWHITE);
    DrawText("SPACE / W / UP  •  JUMP", 28, 55, 14, (Color){182, 192, 190, 255});
}

void DrawGameOver(void) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){8, 10, 13, 210});
    DrawText("RUN OVER", 318, 145, 38, RAYWHITE);
    DrawText(TextFormat("SCORE  %04i", score), 345, 202, 22, (Color){120, 220, 133, 255});
    Rectangle retryButton = {310, 252, 180, 52};
    DrawRectangleRounded(retryButton, 0.2f, 6, (Color){65, 179, 94, 255});
    DrawText("RUN AGAIN", 342, 268, 20, (Color){15, 26, 18, 255});
    DrawText("Press R / ENTER or click to retry", 276, 326, 16, RAYWHITE);
}

void UpdateDrawFrame(void) {
    float dt = GetFrameTime();
    if (dt > 0.05f) dt = 0.05f;

    if (gameState == WAITING && (IsKeyPressed(KEY_ENTER) || JumpPressed())) StartFireTransition(false);
    if (gameState == GAME_OVER && (IsKeyPressed(KEY_R) || IsKeyPressed(KEY_ENTER) ||
        (IsGamepadAvailable(0) && IsGamepadButtonPressed(0, GAMEPAD_BUTTON_MIDDLE_RIGHT)))) {
        StartFireTransition(false);
    }
    if (gameState == FIRE_TRANSITION) {
        UpdateDoomFire(&fireEffect);
        if (IsDoomFireFinished(&fireEffect)) {
            if (deathAfterFire) gameState = GAME_OVER;
            else ResetRun();
        }
    } else if (gameState == RUNNING) {
        UpdateRun(dt);
    }

    BeginDrawing();
    DrawWorld();
    if (gameState == WAITING) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){8, 10, 13, 185});
        DrawText("THALION'S ENDLESS RUN", 228, 156, 30, RAYWHITE);
        DrawText("Jump over obstacles and see how far you can run.", 190, 205, 17, (Color){199, 207, 204, 255});
        DrawText("Choose START GAME above", 282, 248, 16, (Color){120, 220, 133, 255});
    } else if (gameState == GAME_OVER) {
        DrawGameOver();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            if (CheckCollisionPointRec(mouse, (Rectangle){310, 252, 180, 52})) StartFireTransition(false);
        }
    }
    if (gameState == FIRE_TRANSITION) DrawDoomFire(&fireEffect, SCREEN_W, SCREEN_H);
    EndDrawing();
}

int main(void) {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "Thalion's Endless Run");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);

    // Actual supplied sheets: run 640x80 = 8 frames of 80x80;
    // jump 960x64 = 15 frames of 64x64.
    runSheet.frameWidth = 80;
    runSheet.frameHeight = 80;
    runSheet.frameCount = 8;
    runSheet.loaded = FileExists("assets/sprites/Thalion-Run.png");
    if (runSheet.loaded) {
        runSheet.texture = LoadTexture("assets/sprites/Thalion-Run.png");
        runSheet.loaded = runSheet.texture.id != 0;
    }
    jumpSheet.frameWidth = 64;
    jumpSheet.frameHeight = 64;
    jumpSheet.frameCount = 15;
    jumpSheet.loaded = FileExists("assets/sprites/Thalion-jump.png");
    if (jumpSheet.loaded) {
        jumpSheet.texture = LoadTexture("assets/sprites/Thalion-jump.png");
        jumpSheet.loaded = jumpSheet.texture.id != 0;
    }
    LoadWorldArt();
    InitDoomFire(&fireEffect);

    emscripten_set_main_loop(UpdateDrawFrame, 60, 1);
    if (runSheet.loaded) UnloadTexture(runSheet.texture);
    if (jumpSheet.loaded) UnloadTexture(jumpSheet.texture);
    UnloadWorldArt();
    CloseWindow();
    return 0;
}

extern "C" void StartGame(void) {
    if (gameState == WAITING) StartFireTransition(false);
}

// main.cpp
// Game states, the Doom-fire transitions, the HUD and the main loop.
#include "raylib.h"
#include "config.h"
#include "level.h"
#include "player.h"
#include "input.h"
#include "enemy.h"
#include "doom_fire.h"
#include <cmath>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#define WEB_EXPORT extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define WEB_EXPORT extern "C"
#endif

// The game is always in one of these states. This keeps title, play, and
// end-of-game behaviour from being mixed together.
enum GameState { TITLE, PLAYING, DYING, TRANSITION, GAME_OVER, LEVEL_COMPLETE };
// The fire can lead into a new game, a respawn, or the game-over screen.
enum AfterFire { NEW_GAME, RESPAWN, SHOW_GAME_OVER };

// Messages for the web page (platformer.html shows its own buttons for these).
const int EVENT_PLAYING = 1;
const int EVENT_GAME_OVER = 2;
const int EVENT_LEVEL_COMPLETE = 3;

const float DYING_TIME = 0.8f;      // death hop before the fire starts
const float REVEAL_TIME = 0.6f;     // after the swap, fade the black away over this long

GameState gameState = TITLE;
AfterFire afterFire = NEW_GAME;
bool transitionActive = false;
float transitionTimer = 0;
bool sceneSwapped = false;
float dyingTimer = 0;
int lives = START_LIVES;
int coins = 0;
int score = 0;
float cameraX = 0;

void TellWebPage(int event) {
#if defined(PLATFORM_WEB)
	// JavaScript on platformer.html listens for these three event numbers.
    EM_ASM({ if (window.onGameEvent) window.onGameEvent($0, $1); }, event, score);
#else
    (void)event;
#endif
}

// ----------------------------- flow -----------------------------

void StartLife() {
	// A new life starts at the beginning with the original coins and enemies.
	ResetLevel();
    ResetPlayer(playerStart);
    ResetEnemies();
    cameraX = 0;
}

void BeginFireTransition(AfterFire next) {
	// Hide the change between scenes behind the fire animation.
    afterFire = next;
    gameState = TRANSITION;
    transitionActive = true;
    transitionTimer = 0;
    sceneSwapped = false;
    StartFire();
}

// Called once the flames cover the screen, so the player never sees the swap.
void SwapScene() {
    sceneSwapped = true;
    StopFireSource();
    if (afterFire == NEW_GAME) {
		// Starting over also resets the score and lives.
        lives = START_LIVES;
        coins = 0;
        score = 0;
        StartLife();
    } else if (afterFire == RESPAWN) {
		// A respawn keeps the score and remaining lives.
        StartLife();
    } else {
        gameState = GAME_OVER;
        TellWebPage(EVENT_GAME_OVER);
    }
}

void KillPlayer() {
    gameState = DYING;
    dyingTimer = DYING_TIME;
    player.velocity = Vector2{0, -600};      // Mario-style death hop
}

void UpdateCamera(float dt) {
    // Keep the player a little left of centre, but never show outside the level.
    float target = player.box.x + player.box.width / 2 - SCREEN_W * 0.4f;
    if (target > levelWidth - SCREEN_W) target = (float)(levelWidth - SCREEN_W);
    if (target < 0) target = 0;
	// Move part of the distance each frame so camera movement looks smooth.
    cameraX += (target - cameraX) * (1.0f - expf(-CAMERA_SMOOTHING * dt));
}

void UpdatePlaying(float dt) {
	// Update movement first, then check things the player touched this frame.
    UpdatePlayer(dt);
    UpdateEnemies(dt, player.box);

    int found = CollectCoins(player.box);
    coins += found;
    score += found * COIN_POINTS;

	// A falling player can stomp an enemy. Touching from any other direction hurts.
	for (int i = 0; i < enemyCount; i++) {
        Enemy &e = enemies[i];
        if (!e.alive || !CheckCollisionRecs(player.box, e.box)) continue;
        // Falling and our feet were above its head last frame = stomp. Otherwise we get hurt.
        bool stomp = player.velocity.y > 0 && player.previousBottom <= e.box.y + 12;
        if (stomp) {
            StompEnemy(e);
            BouncePlayer();
            score += ENEMY_POINTS;
        } else {
            KillPlayer();
            return;
        }
    }

    if (player.box.y > SCREEN_H) {           // fell into a pit
        KillPlayer();
        return;
    }
    if (ReachedFlag(player.box)) {
        gameState = LEVEL_COMPLETE;
        TellWebPage(EVENT_LEVEL_COMPLETE);
        return;
    }
    UpdateCamera(dt);
}

void UpdateTransition(float dt) {
    if (!transitionActive) return;
    transitionTimer += dt;
	// Change the level while the screen is covered by flames.
	if (!sceneSwapped && transitionTimer >= FIRE_RISE_TIME) SwapScene();
    // Hand control back while the last flames are still burning out.
    if (transitionTimer >= FIRE_RISE_TIME + REVEAL_TIME) {
        transitionActive = false;
        if (gameState == TRANSITION) {
            gameState = PLAYING;
            TellWebPage(EVENT_PLAYING);
        }
    }
}

void UpdateGame(float dt) {
    UpdateFire(dt);
    UpdateTransition(dt);

    switch (gameState) {
        case TITLE:
        case GAME_OVER:
        case LEVEL_COMPLETE:
            if (ConfirmPressed()) BeginFireTransition(NEW_GAME);
            break;

        case PLAYING:
            UpdatePlaying(dt);
            break;

        case DYING:
            // Fly up, then fall off the screen, ignoring the ground.
            player.velocity.y += GRAVITY * dt;
            player.box.y += player.velocity.y * dt;
            dyingTimer -= dt;
            if (dyingTimer <= 0) {
                lives--;
                if (lives > 0) {
                    BeginFireTransition(RESPAWN);
                } else {
                    BeginFireTransition(SHOW_GAME_OVER);
                }
            }
            break;

        case TRANSITION:
            break;   // handled by UpdateTransition()
    }
}

// ----------------------------- drawing -----------------------------

void DrawCenteredText(const char *text, int y, int size, Color color) {
    int width = MeasureText(text, size);
    DrawText(text, (SCREEN_W - width) / 2 + 2, y + 2, size, Fade(BLACK, 0.6f));   // shadow
    DrawText(text, (SCREEN_W - width) / 2, y, size, color);
}

void DrawHud() {
	// TextFormat puts the changing numbers into one line of text.
    const char *hud = TextFormat("LIVES %i    COINS %i    SCORE %05i", lives, coins, score);
    DrawText(hud, 22, 20, 24, Fade(BLACK, 0.6f));
    DrawText(hud, 20, 18, 24, WHITE);
}

// How dark the screen is during a transition: black at the moment of the swap.
float TransitionDarkness() {
    if (!transitionActive) return 0;
    float darkness;
    if (!sceneSwapped) darkness = transitionTimer / FIRE_RISE_TIME;
    else darkness = 1.0f - (transitionTimer - FIRE_RISE_TIME) / REVEAL_TIME;
    if (darkness < 0) darkness = 0;
    if (darkness > 1) darkness = 1;
    return darkness;
}

void DrawGame() {
    BeginDrawing();
    ClearBackground(BLACK);

	// The background stays in place; the camera moves the level and characters.
	DrawBackground(cameraX);
    Camera2D camera = {};
    camera.target = Vector2{floorf(cameraX), 0};   // whole pixels = no gaps between tiles
    camera.zoom = 1.0f;
    BeginMode2D(camera);
        DrawLevel(cameraX);
        DrawEnemies();
        if (gameState != TITLE) DrawPlayer(gameState == DYING ? RED : WHITE);
    EndMode2D();

    if (gameState != TITLE) DrawHud();

    if (gameState == TITLE) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.55f));
        DrawCenteredText("THALION'S ADVENTURE", 170, 48, WHITE);
        DrawCenteredText("Press START GAME or ENTER", 250, 24, Color{255, 200, 60, 255});
    } else if (gameState == GAME_OVER) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.6f));
        DrawCenteredText("GAME OVER", 170, 56, Color{255, 90, 60, 255});
        DrawCenteredText(TextFormat("SCORE %i", score), 245, 28, WHITE);
        DrawCenteredText("Press ENTER or R to try again", 300, 22, LIGHTGRAY);
    } else if (gameState == LEVEL_COMPLETE) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.5f));
        DrawCenteredText("LEVEL COMPLETE!", 170, 52, Color{120, 230, 120, 255});
        DrawCenteredText(TextFormat("SCORE %i    COINS %i", score, coins), 245, 28, WHITE);
        DrawCenteredText("Press ENTER or R to play again", 300, 22, LIGHTGRAY);
    }

    float darkness = TransitionDarkness();
    if (darkness > 0) DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, darkness));
    DrawFire();

    EndDrawing();
}

void UpdateDrawFrame() {
    float dt = GetFrameTime();
    if (dt > 1.0f / 30.0f) dt = 1.0f / 30.0f;   // e.g. after switching browser tabs
    UpdateGame(dt);
    DrawGame();
}

// The web page's "Start Game" / "Play again" buttons call this.
WEB_EXPORT void StartGame() {
    if (gameState == TITLE || gameState == GAME_OVER || gameState == LEVEL_COMPLETE)
        BeginFireTransition(NEW_GAME);
}

int main() {
    InitWindow(SCREEN_W, SCREEN_H, "Thalion's Adventure");
    SetExitKey(KEY_NULL);           // Esc should not close the game

	// Load pictures once at startup instead of loading them every frame.
	LoadLevelArt();
    LoadPlayerArt();
    LoadEnemyArt();
    InitFire();
    StartLife();                    // so the title screen shows the level behind it

#if defined(PLATFORM_WEB)
    // 0 = let the browser decide (requestAnimationFrame): smooth and pauses in hidden tabs.
    emscripten_set_main_loop(UpdateDrawFrame, 0, 1);
#else
	// Desktop builds run their own 60-frame-per-second loop.
    SetTargetFPS(60);
    while (!WindowShouldClose()) UpdateDrawFrame();
#endif

	// Free the textures before closing the window.
	UnloadFire();
    UnloadEnemyArt();
    UnloadPlayerArt();
    UnloadLevelArt();
    CloseWindow();
    return 0;
}

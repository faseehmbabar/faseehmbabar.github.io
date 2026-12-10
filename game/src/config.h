// config.h
// Game settings live in one place. For example, changing WALK_SPEED here
// changes how fast the player moves everywhere in the game.
#ifndef CONFIG_H
#define CONFIG_H

// ---------- Window ----------
// The website canvas is 16:9, so the game is too. CSS scales it to fit the page.
const int SCREEN_W = 960;
const int SCREEN_H = 540;

// ---------- Level grid ----------
const int TILE_SIZE = 45;           // 540 / 45 = 12 rows, exactly one screen tall
const int LEVEL_ROWS = 12;

// Physics values use pixels and seconds. Gravity is how much falling speed
// increases each second. Speeds are measured in pixels per second.
const float GRAVITY        = 2200.0f;
const float MAX_FALL_SPEED = 900.0f;
const float WALK_SPEED     = 320.0f;  // top running speed
const float GROUND_ACCEL   = 2400.0f; // how fast you reach top speed (about 0.13 s)
const float GROUND_DECEL   = 3200.0f; // how fast you stop when you let go
const float AIR_ACCEL      = 1600.0f; // a little less control in the air
const float JUMP_SPEED     = 820.0f;  // starting upward speed of a jump
const float JUMP_CUT       = 0.45f;   // letting go of jump early keeps this much speed (short hops)
const float COYOTE_TIME    = 0.10f;   // you can still jump this long after walking off a ledge
const float STOMP_BOUNCE   = 560.0f;  // bounce after landing on an enemy

// The collision box is the invisible rectangle used for walls and enemies.
// It is smaller than the character picture so collisions feel fair.
const float PLAYER_WIDTH = 28.0f;
const float PLAYER_HEIGHT = 64.0f;
const float PLAYER_SCALE = 1.5f;     // how much to enlarge the player sprites

// The camera follows the player. A larger smoothing value catches up faster.
const float CAMERA_SMOOTHING = 10.0f; // higher = camera catches up faster

// Enemies use these values for their size, patrol, and charge behaviour.
const int   MAX_ENEMIES   = 32;
const float ENEMY_WIDTH       = 36.0f;
const float ENEMY_HEIGHT       = 40.0f;
const float ENEMY_SCALE   = 1.5f;
const float ENEMY_SPEED   = 70.0f;   // patrol speed
const float ENEMY_CHARGE  = 230.0f;  // speed while attacking
const float ENEMY_SIGHT   = 170.0f;  // how close the player must be to trigger an attack
const float ATTACK_TIME   = 0.7f;
const float ATTACK_COOLDOWN = 1.2f;
const float IDLE_TIME     = 0.8f;    // pause at each turn-around

// ---------- Rules ----------
const int START_LIVES  = 3;
const int COIN_POINTS  = 10;
const int ENEMY_POINTS = 50;

// The fire effect uses a small grid instead of one value per screen pixel.
// FIRE_PIXEL_SIZE tells us how large each coloured fire square appears.
// One fire "pixel" is FIRE_PIXEL_SIZE screen pixels. 960 and 540 both divide
// by 6, so the fire grid (160 x 90) covers the window exactly.
const int FIRE_PIXEL_SIZE = 6;
const int FIRE_WIDTH  = SCREEN_W / FIRE_PIXEL_SIZE;
const int FIRE_HEIGHT = SCREEN_H / FIRE_PIXEL_SIZE;
const int FIRE_MAX_INTENSITY = 37;  // hottest colour in the palette (white)
const float FIRE_RISE_TIME = 1.1f;   // seconds the flames climb before the scene swaps

// These paths point to pictures inside game/assets/. If a picture is missing,
// the drawing code uses a simple placeholder shape instead.
// Character sheets are one horizontal strip of frames. Square frames are counted
// automatically (width / height); other sheets pass their frame count to LoadAnimation.
// tile.png: one square tile, or a strip of square tiles where the LAST one is the
// fill (dirt) and the others are surface (grass) variants.
#define ART_BACKGROUND   "assets/background.png"
#define ART_TILE         "assets/tile.png"
#define ART_TREE         "assets/tree.png"
#define ART_TREE2        "assets/tree2.png"  // optional second tree, used for every other 'T'
const float TREE_SCALE = 1.3f;
#define ART_PLAYER_IDLE  "assets/player-idle.png"
#define ART_PLAYER_RUN   "assets/player-run.png"
#define ART_PLAYER_JUMP  "assets/player-jump.png"
#define ART_ENEMY_IDLE   "assets/enemy-idle.png"
#define ART_ENEMY_RUN    "assets/enemy-run.png"
#define ART_ENEMY_ATTACK "assets/enemy-attack.png"

#endif

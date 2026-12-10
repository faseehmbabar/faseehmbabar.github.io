// level.cpp
#include "level.h"
#include "sprites.h"
#include <cmath>
#include <cstring>

// ---------------------------------------------------------------------------
// LEVEL MAP - edit these rows to design the level. Keep every row the same length.
//   #  ground (solid)          =  floating platform (solid)
//   P  player start            E  enemy
//   o  coin                    T  tree (decoration)
//   F  goal flag (top of pole) .  empty air
// Leave gaps in the bottom rows to make pits.
// ---------------------------------------------------------------------------
const char *LEVEL_MAP[LEVEL_ROWS] = {
    "............................................................................................................................................",
    "............................................................................................................................................",
    "...................................................................................................................................F........",
    ".............................................................................................................................#..............",
    "............................................................................................................................##..............",
    "..................................................................o...................ooo..................................###..............",
    "................oo................................................#.........E.o....o................oooo..................####..............",
    "...............====.........ooo..........oo..............oo......##........====...===...............====.................#####..............",
    "........ooo.............................####.............==.....###.....................................................######..............",
    ".T.P........T..........E...........E.T..####....E..............####..T..E......................T.E........E....E....T..#######..............",
    "############################...#########################....##########################...###################################################",
    "############################...#########################....##########################...###################################################",
};

// The array has room for up to 400 map columns.
const int MAX_COLS = 400;
char grid[LEVEL_ROWS][MAX_COLS];   // working copy that changes while playing (coins vanish)
int levelCols = 0;
int levelWidth = 0;
int flagCol = -1;
Vector2 playerStart = {0, 0};
Vector2 enemySpawns[MAX_ENEMIES];
int enemySpawnCount = 0;

Texture2D backgroundTex;
Texture2D tileTex;
Texture2D treeTex;
Texture2D tree2Tex;

void LoadLevelArt() {
    backgroundTex = LoadOptionalTexture(ART_BACKGROUND);
    tileTex = LoadOptionalTexture(ART_TILE);
    treeTex = LoadOptionalTexture(ART_TREE);
    tree2Tex = LoadOptionalTexture(ART_TREE2);
}

void UnloadLevelArt() {
    if (backgroundTex.id != 0) UnloadTexture(backgroundTex);
    if (tileTex.id != 0) UnloadTexture(tileTex);
    if (treeTex.id != 0) UnloadTexture(treeTex);
    if (tree2Tex.id != 0) UnloadTexture(tree2Tex);
}

void ResetLevel() {
	// Copy the original map. Coins disappear from this working copy when collected.
    levelCols = (int)strlen(LEVEL_MAP[0]);
    if (levelCols > MAX_COLS) levelCols = MAX_COLS;
    levelWidth = levelCols * TILE_SIZE;
    enemySpawnCount = 0;
    flagCol = -1;

    for (int row = 0; row < LEVEL_ROWS; row++) {
        for (int col = 0; col < levelCols; col++) {
            char c = LEVEL_MAP[row][col];
            float centerX = col * TILE_SIZE + TILE_SIZE / 2.0f;
            float bottomY = (row + 1) * TILE_SIZE;
            if (c == 'P') {
                playerStart = Vector2{centerX, bottomY};
                c = '.';
            } else if (c == 'E') {
                if (enemySpawnCount < MAX_ENEMIES) enemySpawns[enemySpawnCount++] = Vector2{centerX, bottomY};
                c = '.';
            } else if (c == 'F') {
                flagCol = col;
            }
            grid[row][col] = c;
        }
    }
}

char TileAt(int col, int row) {
	// Outside the top/bottom is empty; outside the left/right is a wall.
	if (row < 0 || row >= LEVEL_ROWS) return '.';
    if (col < 0 || col >= levelCols) return '#';     // invisible walls at both ends
    return grid[row][col];
}

bool IsSolidTile(int col, int row) {
    char c = TileAt(col, row);
    return c == '#' || c == '=';
}

// Is any tile touched by this box solid? If so, report the first one found.
bool BoxHitsSolid(Rectangle box, int &hitCol, int &hitRow) {
	// Find the map cells under this box, then check those cells for walls.
    int left   = (int)floorf(box.x / TILE_SIZE);
    int right  = (int)floorf((box.x + box.width - 0.01f) / TILE_SIZE);
    int top    = (int)floorf(box.y / TILE_SIZE);
    int bottom = (int)floorf((box.y + box.height - 0.01f) / TILE_SIZE);
    for (int row = top; row <= bottom; row++) {
        for (int col = left; col <= right; col++) {
            if (IsSolidTile(col, row)) {
                hitCol = col;
                hitRow = row;
                return true;
            }
        }
    }
    return false;
}

void MoveAndCollide(Rectangle &box, Vector2 &velocity, float dt, bool &onGround, bool &hitWall) {
    int col, row;
    onGround = false;
    hitWall = false;

	// Move on one axis at a time so we know whether a wall or floor was hit.
	// First move sideways, then push back out of any wall.
    box.x += velocity.x * dt;
    if (BoxHitsSolid(box, col, row)) {
        if (velocity.x > 0) box.x = col * TILE_SIZE - box.width;
        else                box.x = (col + 1) * TILE_SIZE;
        velocity.x = 0;
        hitWall = true;
    }

	// Next move vertically, then push out of a floor or ceiling.
    box.y += velocity.y * dt;
    if (BoxHitsSolid(box, col, row)) {
        if (velocity.y > 0) {
            box.y = row * TILE_SIZE - box.height;   // landed on top
            onGround = true;
        } else {
            box.y = (row + 1) * TILE_SIZE;          // bumped head
        }
        velocity.y = 0;
    }
}

bool IsGroundBelow(float x, float feetY) {
    int col = (int)floorf(x / TILE_SIZE);
    int row = (int)floorf((feetY + 2.0f) / TILE_SIZE);
    return IsSolidTile(col, row);
}

int CollectCoins(Rectangle box) {
	// Only check map cells touching the player, not every coin in the whole level.
    int collected = 0;
    int left   = (int)floorf(box.x / TILE_SIZE);
    int right  = (int)floorf((box.x + box.width) / TILE_SIZE);
    int top    = (int)floorf(box.y / TILE_SIZE);
    int bottom = (int)floorf((box.y + box.height) / TILE_SIZE);
    for (int row = top; row <= bottom; row++) {
        for (int col = left; col <= right; col++) {
            if (TileAt(col, row) != 'o') continue;
            Rectangle coin = {col * TILE_SIZE + 12.0f, row * TILE_SIZE + 10.0f,
                              TILE_SIZE - 24.0f, TILE_SIZE - 20.0f};
            if (CheckCollisionRecs(box, coin)) {
                grid[row][col] = '.';
                collected++;
            }
        }
    }
    return collected;
}

bool ReachedFlag(Rectangle box) {
    if (flagCol < 0) return false;
    return box.x + box.width >= flagCol * TILE_SIZE + TILE_SIZE / 2.0f;
}

// ----------------------------- drawing -----------------------------

void DrawBackground(float cameraX) {
    if (backgroundTex.id != 0) {
        // Stretch to screen height, repeat sideways, scroll slower than the level (parallax).
        // Every second copy is mirrored, so the edges always match: no visible seam.
        float scale = (float)SCREEN_H / backgroundTex.height;
        float width = roundf(backgroundTex.width * scale);
        float scroll = floorf(cameraX * 0.3f);
        int first = (int)floorf(scroll / width);
        for (int i = first; i * width - scroll < SCREEN_W; i++) {
            Rectangle source = {0, 0, (float)backgroundTex.width, (float)backgroundTex.height};
            if (i % 2 != 0) source.width = -source.width;        // mirror odd copies
            DrawTexturePro(backgroundTex, source, Rectangle{i * width - scroll, 0, width, (float)SCREEN_H},
                           Vector2{0, 0}, 0.0f, WHITE);
        }
        return;
    }
    // If no background picture is available, draw a basic sky and repeating hills.
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, Color{92, 148, 252, 255}, Color{180, 214, 255, 255});
    float offset = fmodf(cameraX * 0.3f, 320.0f);
    for (float x = -offset - 160; x < SCREEN_W + 320; x += 320) {
        DrawCircle((int)x, SCREEN_H - 60, 150, Color{120, 190, 110, 255});
    }
}

void DrawTree(int col, int row) {
    float centerX = col * TILE_SIZE + TILE_SIZE / 2.0f;
    float groundY = (row + 1) * TILE_SIZE;
    // Alternate between the two tree pictures (if there is a second one).
    Texture2D tex = (col % 2 == 1 && tree2Tex.id != 0) ? tree2Tex : treeTex;
    if (tex.id != 0) {
        float height = tex.height * TREE_SCALE;
        float width = tex.width * TREE_SCALE;
        Rectangle source = {0, 0, (float)tex.width, (float)tex.height};
        DrawTexturePro(tex, source, Rectangle{roundf(centerX - width / 2), groundY - height, width, height},
                       Vector2{0, 0}, 0.0f, WHITE);
        return;
    }
    DrawRectangle((int)centerX - 8, (int)groundY - 70, 16, 70, Color{110, 72, 40, 255});
    DrawCircle((int)centerX, (int)groundY - 95, 42, Color{40, 140, 60, 255});
    DrawCircle((int)centerX - 28, (int)groundY - 72, 28, Color{50, 160, 70, 255});
    DrawCircle((int)centerX + 28, (int)groundY - 72, 28, Color{50, 160, 70, 255});
}

void DrawTile(int col, int row, char c) {
    int x = col * TILE_SIZE;
    int y = row * TILE_SIZE;
    if (tileTex.id != 0) {
        // tile.png is a strip of square tiles: the last one is dirt (fill),
        // the ones before it are grass-top variants used on surfaces.
        int size = tileTex.height;
        int count = tileTex.width / size;
        int index = 0;
        if (count > 1) {
            bool surface = !IsSolidTile(col, row - 1);
            index = surface ? col % (count - 1) : count - 1;
        }
        Rectangle source = {(float)(index * size), 0, (float)size, (float)size};
        DrawTexturePro(tileTex, source, Rectangle{(float)x, (float)y, (float)TILE_SIZE, (float)TILE_SIZE},
                       Vector2{0, 0}, 0.0f, WHITE);
        return;
    }
    if (c == '=') {   // brick platform
        DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, Color{200, 90, 50, 255});
        DrawRectangleLines(x, y, TILE_SIZE, TILE_SIZE, Color{90, 40, 20, 255});
        DrawLine(x, y + TILE_SIZE / 2, x + TILE_SIZE, y + TILE_SIZE / 2, Color{90, 40, 20, 255});
        return;
    }
    DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, Color{150, 96, 52, 255});     // dirt
    if (!IsSolidTile(col, row - 1)) {
        DrawRectangle(x, y, TILE_SIZE, 10, Color{70, 180, 70, 255});        // grass on top
    }
}

void DrawLevel(float cameraX) {
    // Skip off-screen columns instead of drawing the entire long level each frame.
    int firstCol = (int)(cameraX / TILE_SIZE) - 2;
    int lastCol = (int)((cameraX + SCREEN_W) / TILE_SIZE) + 2;
    if (firstCol < 0) firstCol = 0;
    if (lastCol >= levelCols) lastCol = levelCols - 1;

    for (int row = 0; row < LEVEL_ROWS; row++)
        for (int col = firstCol; col <= lastCol; col++)
            if (grid[row][col] == 'T') DrawTree(col, row);

    float time = (float)GetTime();
    for (int row = 0; row < LEVEL_ROWS; row++) {
        for (int col = firstCol; col <= lastCol; col++) {
            char c = grid[row][col];
            if (c == '#' || c == '=') {
                DrawTile(col, row, c);
            } else if (c == 'o') {
                // Spinning coin: squash its width with a sine wave.
                float spin = fabsf(sinf(time * 4.0f + col));
                int cx = col * TILE_SIZE + TILE_SIZE / 2;
                int cy = row * TILE_SIZE + TILE_SIZE / 2;
                DrawEllipse(cx, cy, 3 + 9 * spin, 13, Color{255, 200, 40, 255});
                DrawEllipse(cx, cy, 1 + 5 * spin, 8, Color{255, 236, 140, 255});
            }
        }
    }

    if (flagCol >= 0 && flagCol >= firstCol && flagCol <= lastCol) {
        // Find the flag's row and the ground under it, then draw the pole between them.
        int flagRow = 0;
        while (flagRow < LEVEL_ROWS && grid[flagRow][flagCol] != 'F') flagRow++;
        int groundRow = flagRow;
        while (groundRow < LEVEL_ROWS && !IsSolidTile(flagCol, groundRow)) groundRow++;
        int poleX = flagCol * TILE_SIZE + TILE_SIZE / 2;
        int topY = flagRow * TILE_SIZE;
        DrawRectangle(poleX - 3, topY, 6, groundRow * TILE_SIZE - topY, Color{230, 230, 230, 255});
        DrawCircle(poleX, topY, 7, Color{255, 210, 60, 255});
        DrawTriangle(Vector2{(float)poleX - 3, (float)topY + 8}, Vector2{(float)poleX - 60, (float)topY + 28},
                     Vector2{(float)poleX - 3, (float)topY + 48}, Color{60, 200, 90, 255});
    }
}

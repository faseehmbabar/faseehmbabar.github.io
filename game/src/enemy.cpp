// enemy.cpp
#include "enemy.h"
#include "level.h"
#include "sprites.h"
#include <cmath>

// The level has a fixed maximum number of enemies to keep storage simple.
Enemy enemies[MAX_ENEMIES];
int enemyCount = 0;

Animation enemyIdleAnim;
Animation enemyRunAnim;
Animation enemyAttackAnim;

// Set to true if your enemy PNGs are drawn facing left.
const bool ENEMY_ART_FACES_LEFT = false;

void LoadEnemyArt() {
    enemyIdleAnim = LoadAnimation(ART_ENEMY_IDLE, 6.0f);
    enemyRunAnim = LoadAnimation(ART_ENEMY_RUN, 10.0f);
    enemyAttackAnim = LoadAnimation(ART_ENEMY_ATTACK, 12.0f);
}

void UnloadEnemyArt() {
    UnloadAnimation(enemyIdleAnim);
    UnloadAnimation(enemyRunAnim);
    UnloadAnimation(enemyAttackAnim);
}

void ResetEnemies() {
	// Recreate enemies from the spawn points found in the level map.
    enemyCount = enemySpawnCount;
    for (int i = 0; i < enemyCount; i++) {
        Enemy &e = enemies[i];
        e.box = Rectangle{enemySpawns[i].x - ENEMY_WIDTH / 2, enemySpawns[i].y - ENEMY_HEIGHT, ENEMY_WIDTH, ENEMY_HEIGHT};
        e.velocity = Vector2{0, 0};
        e.alive = true;
        e.onGround = false;
        e.facingLeft = true;          // start walking towards the player
        e.state = ENEMY_RUN;
        e.stateTimer = 0;
        e.cooldown = 0;
        e.animTime = 0;
        e.puffTimer = 0;
    }
}

void ChangeState(Enemy &e, EnemyState newState, float time) {
	// Reset the animation when the behaviour changes.
    e.state = newState;
    e.stateTimer = time;
    e.animTime = 0;
}

void UpdateEnemies(float dt, Rectangle playerBox) {
	// Compare each enemy with the player to decide when it should attack.
    float playerX = playerBox.x + playerBox.width / 2;
    float playerFeet = playerBox.y + playerBox.height;

    for (int i = 0; i < enemyCount; i++) {
        Enemy &e = enemies[i];
        if (e.puffTimer > 0) e.puffTimer -= dt;
        if (!e.alive) continue;

        e.animTime += dt;
        e.stateTimer -= dt;
        e.cooldown -= dt;
        float direction = e.facingLeft ? -1.0f : 1.0f;
        float dx = playerX - (e.box.x + e.box.width / 2);
        float dy = playerFeet - (e.box.y + e.box.height);

        if (e.state == ENEMY_IDLE) {
            e.velocity.x = 0;
            if (e.stateTimer <= 0) ChangeState(e, ENEMY_RUN, 0);
        } else if (e.state == ENEMY_RUN) {
            e.velocity.x = direction * ENEMY_SPEED;
            // Player close and on the same level? Charge!
            if (e.cooldown <= 0 && fabsf(dx) < ENEMY_SIGHT && fabsf(dy) < TILE_SIZE) {
                e.facingLeft = dx < 0;
                ChangeState(e, ENEMY_ATTACK, ATTACK_TIME);
            }
        } else if (e.state == ENEMY_ATTACK) {
            e.velocity.x = direction * ENEMY_CHARGE;
            if (e.stateTimer <= 0) {
                e.cooldown = ATTACK_COOLDOWN;
                ChangeState(e, ENEMY_RUN, 0);
            }
        }

		// Gravity also pulls enemies down if they walk off a platform.
		e.velocity.y += GRAVITY * dt;
        if (e.velocity.y > MAX_FALL_SPEED) e.velocity.y = MAX_FALL_SPEED;
        bool hitWall;
        MoveAndCollide(e.box, e.velocity, dt, e.onGround, hitWall);

        // Turn around at walls and at the edge of a platform, then rest a moment.
        float frontX = e.facingLeft ? e.box.x - 2 : e.box.x + e.box.width + 2;
        bool ledgeAhead = e.onGround && !IsGroundBelow(frontX, e.box.y + e.box.height);
        if (e.state != ENEMY_IDLE && (hitWall || ledgeAhead)) {
            e.facingLeft = !e.facingLeft;
            if (e.state == ENEMY_ATTACK) e.cooldown = ATTACK_COOLDOWN;
            ChangeState(e, ENEMY_IDLE, IDLE_TIME);
        }

        if (e.box.y > SCREEN_H) e.alive = false;   // fell into a pit
    }
}

void StompEnemy(Enemy &enemy) {
	// Keep the enemy for a moment so its small defeat effect can finish.
    enemy.alive = false;
    enemy.puffTimer = 0.3f;
}

void DrawEnemies() {
	// Draw living enemies with their animation; stomped ones get a ring.
    for (int i = 0; i < enemyCount; i++) {
        const Enemy &e = enemies[i];
        float feetX = e.box.x + e.box.width / 2;
        float feetY = e.box.y + e.box.height;

        if (!e.alive) {
            if (e.puffTimer > 0) {   // expanding white ring
                float t = 1.0f - e.puffTimer / 0.3f;
                DrawCircleLines((int)feetX, (int)(feetY - ENEMY_HEIGHT / 2), 10 + 30 * t, Fade(WHITE, 1 - t));
            }
            continue;
        }

        const Animation *anim = &enemyRunAnim;
        int frame = LoopingFrame(enemyRunAnim, e.animTime);
        if (e.state == ENEMY_IDLE) {
            anim = &enemyIdleAnim;
            frame = LoopingFrame(enemyIdleAnim, e.animTime);
        } else if (e.state == ENEMY_ATTACK) {
            anim = &enemyAttackAnim;
            frame = (int)(e.animTime * enemyAttackAnim.fps);   // play once, hold the last frame
        }
        if (!anim->loaded) {                                  // missing sheet -> fall back to run
            anim = &enemyRunAnim;
            frame = LoopingFrame(enemyRunAnim, e.animTime);
        }

        bool flip = ENEMY_ART_FACES_LEFT ? !e.facingLeft : e.facingLeft;
        if (anim->loaded) {
            DrawAnimation(*anim, frame, feetX, feetY, ENEMY_SCALE, flip, WHITE);
        } else {
            // Placeholder enemy: red blob with eyes, brighter when attacking.
            Color body = e.state == ENEMY_ATTACK ? Color{255, 70, 50, 255} : Color{190, 50, 60, 255};
            DrawRectangleRounded(e.box, 0.5f, 6, body);
            float eyeX = e.facingLeft ? e.box.x + 9 : e.box.x + e.box.width - 15;
            DrawRectangle((int)eyeX, (int)e.box.y + 10, 6, 8, WHITE);
        }
    }
}

// enemy.h
#ifndef ENEMY_H
#define ENEMY_H

#include "raylib.h"
#include "config.h"

// IDLE: pauses at a wall or ledge.  RUN: patrols.  ATTACK: charges at the player.
enum EnemyState { ENEMY_IDLE, ENEMY_RUN, ENEMY_ATTACK };

struct Enemy {
	Rectangle box;        // invisible rectangle used for collisions
	Vector2 velocity;     // how far it moves each second
	bool alive;            // stomped enemies stop moving and drawing
	bool onGround;         // used to check for a ledge
	bool facingLeft;       // movement and sprite direction
	EnemyState state;      // pause, patrol, or charge
    float stateTimer;     // counts down while idling or attacking
    float cooldown;       // time before it may attack again
    float animTime;
    float puffTimer;      // little "poof" after being stomped
};

extern Enemy enemies[MAX_ENEMIES];
extern int enemyCount;

void LoadEnemyArt();
void UnloadEnemyArt();
void ResetEnemies();                       // one enemy per 'E' in the level map
void UpdateEnemies(float dt, Rectangle playerBox);
void StompEnemy(Enemy &enemy);
void DrawEnemies();

#endif

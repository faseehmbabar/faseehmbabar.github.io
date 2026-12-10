// Public functions for the fire transition effect.
#ifndef DOOM_FIRE_H
#define DOOM_FIRE_H

void InitFire();          // call once after InitWindow
void UnloadFire();
void StartFire();         // light the bottom row: flames start climbing
void StopFireSource();    // stop feeding the fire: it burns out from the bottom up
void UpdateFire(float dt);
void DrawFire();          // draws over the whole screen (black/cold pixels are see-through)
bool IsFireBurning();     // false once every pixel has cooled down

#endif

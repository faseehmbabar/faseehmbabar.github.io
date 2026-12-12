// Input shared by the player and the start screen.
#ifndef INPUT_H
#define INPUT_H

// Movement is between -1 (left) and 1 (right).
float MoveInput();
bool JumpPressed();
bool JumpReleased();
bool ConfirmPressed();

// The website calls this when a mobile touch button is held or released.
#if defined(PLATFORM_WEB)
extern "C" void SetTouchButtons(int left, int right, int jump);
#else
void SetTouchButtons(int left, int right, int jump);
#endif

#endif

cat << 'EOF' > src/main.cpp
#include "raylib.h"
#include <emscripten/emscripten.h>

void UpdateDrawFrame() {
    BeginDrawing();
        ClearBackground(DARKGRAY);
        DrawText("WebAssembly + Raylib Ready!", 180, 200, 30, RAYWHITE);
    EndDrawing();
}

int main() {
    InitWindow(800, 450, "Test Build");
    emscripten_set_main_loop(UpdateDrawFrame, 60, 1);
    CloseWindow();
    return 0;
}
EOF
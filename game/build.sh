#!/bin/sh
# Builds the C++ game for the website.
# Output: game/web/game.js, game.wasm and game.data (the art). Commit all three.
#
# You only need this after changing the C++ code or the art. The built files
# are already committed, so the website works without running it.
#
# Usage (from anywhere):  sh game/build.sh
# Needs Emscripten once:  brew install emscripten
set -eu

GAME_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
RAYLIB_SRC="$GAME_DIR/raylib"
RAYLIB_BUILD="$GAME_DIR/raylib-build"
RAYLIB_LIB="$RAYLIB_BUILD/raylib/libraylib.a"
# Use a short, real path for Emscripten's cache. On macOS /tmp is a symlink to
# /private/tmp; using its real path avoids broken relative paths in Emscripten.
if [ -z "${EM_CACHE:-}" ]; then
	EM_CACHE="$(CDPATH= cd -- /tmp && pwd -P)/emscripten-cache"
fi
export EM_CACHE

if ! command -v emcc >/dev/null 2>&1; then
	echo "Emscripten (emcc) not found. Install it with: brew install emscripten"
	exit 1
fi

# 1) Download raylib 6.0 the first time.
if [ ! -f "$RAYLIB_SRC/CMakeLists.txt" ]; then
	git clone --depth 1 --branch 6.0 https://github.com/raysan5/raylib.git "$RAYLIB_SRC"
fi

# 2) Compile raylib for the browser the first time (takes a minute).
if [ ! -f "$RAYLIB_LIB" ]; then
	emcmake cmake -S "$RAYLIB_SRC" -B "$RAYLIB_BUILD" \
		-DPLATFORM=Web -DBUILD_EXAMPLES=OFF -DCUSTOMIZE_BUILD=OFF -DUSE_AUDIO=OFF \
		-DCMAKE_BUILD_TYPE=Release
	cmake --build "$RAYLIB_BUILD" --parallel 4
fi

# 3) Compile our game. Every .cpp in src/ is included automatically.
#    -O2                 optimised, small and fast
#    --preload-file      packs game/assets/ into game.data so the PNGs load in the browser
#    no -sASYNCIFY       not needed because main.cpp uses emscripten_set_main_loop
mkdir -p "$GAME_DIR/web"
cd "$GAME_DIR"
emcc src/*.cpp -o web/game.js \
	-Isrc -I"$RAYLIB_SRC/src" "$RAYLIB_LIB" \
	-DPLATFORM_WEB -O2 \
	-sUSE_GLFW=3 -sALLOW_MEMORY_GROWTH=1 \
	-sEXPORTED_FUNCTIONS='["_main","_StartGame","_SetTouchButtons"]' \
	--preload-file assets@/assets

echo "Done: game/web/ is ready. Test with: python3 -m http.server 8000  ->  http://localhost:8000/platformer.html"

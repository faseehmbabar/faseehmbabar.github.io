#!/bin/sh
set -eu

ROOT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ -z "${RAYLIB_SOURCE:-}" ] && [ -f /private/tmp/raylib-web-source/CMakeLists.txt ]; then
	RAYLIB_SOURCE=/private/tmp/raylib-web-source
else
	RAYLIB_SOURCE=${RAYLIB_SOURCE:-"$ROOT_DIR/raylib"}
fi
RAYLIB_BUILD="$ROOT_DIR/build/raylib-web"
if [ "${LOCAL_ART:-0}" = "1" ]; then
	OUTPUT_DIR="$ROOT_DIR/game-build-local"
	set -- --preload-file assets/sprites@/assets/sprites \
		--preload-file assets/game-art@/assets/game-art
else
	OUTPUT_DIR="$ROOT_DIR/game-build"
	set --
fi

if ! command -v emcc >/dev/null 2>&1; then
	printf '%s\n' 'Emscripten is missing. Install it with: brew install emscripten' >&2
	exit 1
fi

if [ ! -f "$RAYLIB_SOURCE/CMakeLists.txt" ]; then
	printf '%s\n' "Raylib source was not found at: $RAYLIB_SOURCE" >&2
	printf '%s\n' 'Set RAYLIB_SOURCE to your Raylib 6.0 source folder, or run the script without that variable to download Raylib into ./raylib.' >&2
	if [ "$RAYLIB_SOURCE" = "$ROOT_DIR/raylib" ]; then
		git clone --depth 1 --branch 6.0 https://github.com/raysan5/raylib.git "$RAYLIB_SOURCE"
	fi
fi

if [ ! -f "$RAYLIB_SOURCE/CMakeLists.txt" ]; then
	printf '%s\n' 'Raylib source folder is still unavailable.' >&2
	exit 1
fi

# Keep this cache path shallow: Emscripten 7's generated WebGL library uses
# relative paths that fail when the cache is nested deeply under macOS TMPDIR.
export EM_CACHE=${EM_CACHE:-"/private/tmp/emscripten-cache"}
cd "$ROOT_DIR"

emcmake cmake -S "$RAYLIB_SOURCE" -B "$RAYLIB_BUILD" \
	-DPLATFORM=Web \
	-DBUILD_EXAMPLES=OFF \
	-DCUSTOMIZE_BUILD=OFF \
	-DUSE_AUDIO=OFF \
	-DCMAKE_BUILD_TYPE=Release
cmake --build "$RAYLIB_BUILD" --parallel 4

mkdir -p "$OUTPUT_DIR"
emcc src/main.cpp game-build/doom-fire.cpp \
	-o "$OUTPUT_DIR/game.js" \
	-Igame-build \
	-I"$RAYLIB_SOURCE/src" \
	"$RAYLIB_BUILD/raylib/libraylib.a" \
	-DPLATFORM_WEB -DGRAPHICS_API_OPENGL_ES2 \
	-sUSE_GLFW=3 -sASYNCIFY \
	-sALLOW_MEMORY_GROWTH=1 \
	-sEXPORTED_FUNCTIONS='["_main","_StartGame"]' \
	"$@" \
	-sASSERTIONS=1

if [ "$OUTPUT_DIR" = "$ROOT_DIR/game-build" ]; then
	# The public build deliberately contains no private sprites or art package.
	rm -f "$OUTPUT_DIR/game.data"
	printf '%s\n' 'Public WebAssembly game built in game-build/ without private art.'
else
	printf '%s\n' 'Private art preview built in game-build-local/; do not publish this folder.'
fi

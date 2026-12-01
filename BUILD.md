# Browser platformer build

The game page is `platformer.html`; gameplay and the Doom-fire transition run in C++ through Raylib and WebAssembly. Source files are `src/main.cpp` and `game-build/doom-fire.cpp` (with its header). Public builds contain `game.js` and `game.wasm`, plus procedural fallback art. They do not bundle your private images. Local art builds are written to the Git-ignored `game-build-local/` folder.

## Requirements

- Emscripten (`emcc`) with its environment initialized in the shell.
- Git, to download Raylib 6.0 source the first time the build script runs.
- Optional private art at the paths listed in `assets/game-art/README.md`, plus your local sprite sheets in `assets/sprites/`.

## One-time compiler install

```sh
brew install emscripten
```

## Build or rebuild after C++ changes

From the repository root, run:

```sh
sh build-web.sh
```

`build-web.sh` downloads Raylib 6.0 into the Git-ignored `raylib/` folder if it is missing, builds Raylib for WebAssembly into the ignored `build/` folder, and compiles a safe public build with procedural art. To reuse Raylib source stored elsewhere, run `RAYLIB_SOURCE=/path/to/raylib sh build-web.sh`.

For a local preview with your ignored art, run:

```sh
LOCAL_ART=1 sh build-web.sh
```

Then open `http://localhost:8000/platformer.html?localArt=1`. That build bundles the images into `game-build-local/game.data`, which is ignored by Git. The run sheet is 640×80, sliced into eight horizontal 80×80 frames. The jump sheet is 960×64, sliced into fifteen horizontal 64×64 frames. Optional world art paths and behavior are documented in `assets/game-art/README.md`.

The default build writes `game-build/game.js` and `game-build/game.wasm` and removes any stale `.data` file that might contain private art. Keep the public `game.js` and `game.wasm` eligible for GitHub Pages. Do not commit `game-build-local/` or private image files. The start button and every collision activate the Doom-fire effect; after the death effect, the game-over screen offers keyboard/controller and click-to-retry options.

Editing a C++ file does not change the live game by itself. Rebuild with `sh build-web.sh` to update the public browser files. For GitHub Pages, commit and push the generated `game.js` and `game.wasm` along with any source changes. A local art preview is separate and remains private.

## Run locally

Browsers block Emscripten's data package when a page is opened directly as a `file://` URL. Start a local server from the repository root:

```sh
python3 -m http.server 8000
```

Then visit `http://localhost:8000/platformer.html`. Press Space, W, or Up to jump. After game over, press R or Enter, use the controller's Start button, or click **Run Again**. The page intercepts scrolling keys while the game canvas has focus. You do not need to push to GitHub to run this local preview.

## GitHub team split

1. **Gameplay:** maintain `src/main.cpp`, tune movement, collisions, level pacing, and test keyboard/controller play.
2. **Web integration:** maintain `platformer.html` and `game-build/platformer.css`; check the start button, focus, and phone layout.
3. **Art and release:** maintain local PNG sheets and world art, run a private-art build for local preview, then run the default build and publish only the approved public output files.

Use feature branches and pull requests into `main`; coordinate shared changes to `src/main.cpp` and the sprite dimensions before merging.

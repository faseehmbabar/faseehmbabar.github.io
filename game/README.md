# Thalion's Adventure (C++ / raylib / WebAssembly)

A small Mario-style platformer. It is written in C++ with raylib, compiled to WebAssembly with Emscripten, and played on `platformer.html`. The Doom fire effect plays when you start, when you die, and on game over.

## Folders

```
game/
  src/            C++ source (one file per job, see "Who owns what")
  assets/         PNG art, packed into the web build
  web/            build output: game.js, game.wasm, game.data (commit these)
  build.sh        builds web/ from src/ + assets/
platformer.html   the page that shows the game
assets/css/platformer.css
```

## Build for the website

The built files in `game/web/` are already committed, so the website works as-is. Rebuild only after changing the C++ code or the art:

```sh
brew install emscripten      # once
sh game/build.sh             # each time you change C++ code or art
```

The first build downloads and compiles raylib 6.0, which takes a minute. Later builds take a few seconds.

To test locally, run the command below from the repository root, then open http://localhost:8000/platformer.html. Opening the page by double-clicking it won't work, because browsers block WebAssembly on `file://` pages.

```sh
python3 -m http.server 8000
```

To publish, commit `game/web/game.js`, `game.wasm` and `game.data` along with your source changes, then push. GitHub Pages serves them as-is.

## Run on the desktop (faster for testing)

If raylib is installed (`brew install raylib`), run from inside `game/`:

```sh
g++ -std=c++11 src/*.cpp -o thalion $(pkg-config --cflags --libs raylib) && ./thalion
```

On the desktop, press Enter to start, because there is no HTML button.

## Controls

- **Keyboard:** Left/Right arrows or A/D to move; Space, W or Up to jump. Enter or R starts or restarts.
- **Controller:** Use the D-pad or left stick to move, the bottom face button (A on Xbox / Cross on PlayStation) to jump, and Start/Menu to begin or retry. Raylib handles the common controller button layouts; the game checks all four controller slots.
- **Phone or tablet:** The page shows left, right, and jump buttons on touch screens. These use the browser's built-in pointer events and do not need another library.

Keyboard and controller input are in `src/input.cpp`. The game website's touch buttons call the same input code.

## Adding your art

Put PNGs in `game/assets/` with these exact names. A missing file is not an error: the game draws a placeholder shape instead.

| File | What it is |
|---|---|
| `background.png` | Stretched to the screen height, repeats sideways (every second copy mirrored so there's no seam), scrolls slowly (parallax) |
| `tile.png` | One square tile, or a strip of square tiles: the **last** tile is dirt, the others are grass-top variants. Drawn at 45×45 |
| `tree.png`, `tree2.png` | Decorations; every second `T` uses `tree2.png`. Size set by `TREE_SCALE` |
| `player-idle.png`, `player-run.png`, `player-jump.png` | Player animations |
| `enemy-idle.png`, `enemy-run.png`, `enemy-attack.png` | Enemy animations |

Character sheets must be **one horizontal row of frames**. Square frames are counted automatically (640×80 means 8 frames of 80×80). For other frame sizes, pass the count, e.g. `LoadAnimation(ART_PLAYER_IDLE, 6.0f, 4)` for 4 frames of 64×80.

Use PNGs exported straight from your art tool. JPEGs (or images sent through WhatsApp) lose transparency and get blurry edges.

- **Feet position.** By default, a character's feet are assumed to be at the bottom-centre of each frame. If the art has empty space under the feet, call `SetAnchor` (see `LoadPlayerArt` in `player.cpp`; Thalion's run and jump sheets already have this).
- **Enemy facing left.** If the enemy art faces left, set `ENEMY_ART_FACES_LEFT = true` in `enemy.cpp`.
- **Sizes.** Use `PLAYER_SCALE`, `ENEMY_SCALE` and the hitbox sizes in `config.h`.
- **Tilesets.** If `tile.png` is a whole tileset rather than one tile, change the `source` rectangle in `DrawTile` (`level.cpp`) to pick one tile.

## Designing the level

The level is text in `level.cpp`, with one character per tile and 12 rows:

```
#  ground     =  platform    P  player start   E  enemy
o  coin       T  tree        F  flag (goal)    .  air
```

Every row must be the same length. To make a pit, leave a gap in the bottom two rows. The player can jump about 3 tiles high and 4 tiles across.

## Who owns what (team split)

| File | Job |
|---|---|
| `config.h` | All tunable numbers: speeds, gravity, sizes, file names |
| `main.cpp` | Game states, Doom-fire transitions, HUD, main loop, link to the web page |
| `input.cpp` | Keyboard, controller, and touch input |
| `player.cpp` | Player movement, jumping, and animation |
| `enemy.cpp` | Enemy AI (idle → run → attack) and enemy animation |
| `level.cpp` | Level map, tile collisions, coins, flag, background and trees |
| `doom_fire.cpp` | The Doom fire from our `doom.cpp`, classic palette only |
| `sprites.cpp` | Loading sprite sheets and drawing one frame |

## How it works (short version)

- **States** (`main.cpp`): `TITLE → TRANSITION → PLAYING → DYING → TRANSITION → PLAYING`, or `GAME_OVER` when lives run out, or `LEVEL_COMPLETE` at the flag.
- **Transition.** The fire climbs for 1.1 s while the screen darkens. When the flames cover everything, the scene is swapped (new game or respawn). The fire then burns out and you can already move.
- **Collisions.** Move on X, push out of walls, then move on Y and push out of floors and ceilings (`MoveAndCollide` in `level.cpp`). Player and enemies share this code.
- **Stomping.** If the player is falling and their feet were above the enemy's head on the previous frame, the enemy dies. Any other contact kills the player.
- **Web link.** The page's button calls the C++ function `StartGame()`. The C++ code calls `window.onGameEvent()` in the page when the run ends.

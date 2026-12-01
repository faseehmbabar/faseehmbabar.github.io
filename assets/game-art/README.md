# Local pixel art

Drop private, local-only PNG artwork into this folder. The PNG files are ignored by Git and are included only when you run `LOCAL_ART=1 sh build-web.sh`.

Supported optional files:

- `background.png` — full-screen parallax background; design around 800×450.
- `ground.png` — repeating ground tile. If absent, `platform.png` is used.
- `platform.png` — repeating floor/platform tile.
- `cactus.png` — ground obstacle.
- `enemy.png` — enemy obstacle.
- `object.png` — alternate object obstacle (for example, a rock or crate).

Use transparent PNGs for individual objects. Cactus, enemy, and object images appear as randomly recycled hazards. The runner has one continuous collision floor; `platform.png` replaces its repeating floor art. Adding floating platforms with their own collision rules would require a gameplay change in `src/main.cpp`.

Keep sprite sheets in `assets/sprites/`: Thalion's run sheet is eight 80×80 frames and the jump sheet is fifteen 64×64 frames. Public builds omit these local images and use procedural fallback art. Never commit a private-art build from `game-build-local/`.

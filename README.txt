SDL2 Mini Game - Final Project

Overview
- Complete mini-game in C with SDL2.
- Systems included: player movement + animation states + attack + HP, NPC AI + attack + HP, combat collisions, and health bars.
- Architecture is modular under src/ and include/.

Controls
- Move Left: A or Left Arrow
- Move Right: D or Right Arrow
- Jump / Climb Up: W or Up Arrow
- Climb Down: S or Down Arrow
- Attack: Space
- Quit: ESC or close window

Compile (Windows / MinGW)
1) Make sure SDL2 development package is installed and available in your compiler paths.
2) From project root, run:

gcc -std=c11 -Wall -Wextra -Iinclude src/main.c src/player.c src/npc.c src/combat.c src/render.c -o game.exe -lmingw32 -lSDL2main -lSDL2

Run
- Execute:
  game.exe

Notes
- Attack hit timing is synchronized to attack animation frames (active on middle frames).
- Knockback is applied on successful hits.
- Health bars:
  - Player: fixed on top-left
  - NPC: above NPC head
- If you want to replace placeholder visuals with sprite assets, hook texture loading/drawing in render.c while keeping the same game logic.
- This version uses BMP demo assets in `assets/bmp/` (generated from your current files).
- Missing textures are auto-replaced by built-in placeholder textures so the demo keeps running.
- Run the executable from the project root so relative `assets/` paths resolve correctly.

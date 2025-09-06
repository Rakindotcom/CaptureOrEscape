# Capture or Escape

A fast-paced 2D action game built with **Raylib**. Control **Pikachu** (or **Raichu** when powered up), dodge enemies, shoot, collect power-ups, and fight for a second chance in a bowling-style mini‑game.

---

## Table of Contents

* [Overview](#overview)
* [Features](#features)
* [Requirements](#requirements)
* [Installation & Setup](#installation--setup)

  * [Prerequisites](#prerequisites)
  * [Assets](#assets)
  * [Build](#build)
  * [Run](#run)
* [Gameplay Guide](#gameplay-guide)

  * [Main Menu](#main-menu)
  * [Gameplay](#gameplay)
  * [Mini-Game (Second Chance)](#mini-game-second-chance)
  * [Game Over](#game-over)
* [Controls](#controls)
* [Technical Details](#technical-details)

  * [Game States](#game-states)
  * [Entities](#entities)
  * [Mechanics](#mechanics)
  * [Audio](#audio)
* [Notes](#notes)
* [Known Issues](#known-issues)
* [Contributing](#contributing)
* [License](#license)

---

## Overview

**Capture or Escape** is a 2D action game built using the **Raylib** library. Players control Pikachu (or Raichu when powered up) to avoid enemies (**Pokeballs**) and obstacles, shoot bullets, and collect power-ups like **elixirs** and **thunderstones**. The game features multiple difficulty levels and a **bowling-style mini‑game** that offers a second chance when the player is hit.

---

## Features

* **Game Modes:** Three difficulty levels (**Easy**, **Medium**, **Hard**) with varying enemy spawn rates and speeds.
* **Gameplay Mechanics:**

  * Move Pikachu using **arrow keys** and shoot with **Space**.
  * Collect **elixirs** to clear all enemies (press `S` to activate).
  * Collect **thunderstones** to evolve into **Raichu**, enabling multi‑directional shooting for a short duration.
  * **Hard** mode includes **obstacles** that can trigger the mini‑game upon collision.
* **Mini‑Game:** Bowling-style challenge. Score a **strike** to revive after being hit.
* **Second Chance:** Available in all difficulties, triggered by enemy or obstacle collision (**once per game**).
* **Audio & Visuals:** Background music, sound effects for hits and death, and textures for characters, enemies, and backgrounds.

---

## Requirements

* **Raylib** (installed and configured)
* **C toolchain** (e.g., `gcc`/MinGW/Clang)

### Assets

Place the following files in the `resources/` directory (relative to the executable):

* `logo.png` — Game logo
* `home.png` — Home screen background
* `emoji_font.ttf` — Font for text rendering
* `pikachu.png` — Player character (Pikachu)
* `raichu.png` — Player character (Raichu, evolved form)
* `pokeball.png` — Enemy texture
* `balh.png` — Game over screen image
* `aoi.png` — Difficulty transition image
* `easy.png`, `medium.png`, `hard.png` — Backgrounds for each difficulty
* `Rock.png` — Obstacle texture
* `elixir.png` — Elixir power-up texture
* `thunderstone.png` — Thunderstone power-up texture
* `background.png` — Bowling mini‑game background
* `strike.wav` — Sound for pin hits in the mini‑game
* `dead.mp3` — Sound for player death
* `bgm.mp3` — Background music

> **Note:** Missing assets will trigger warnings, and fallbacks (colored shapes or default font) will be used.

---

## Installation & Setup

### Prerequisites

* Install **Raylib** for your platform.
* Ensure your compiler can find Raylib headers and libraries.

### Build

> These are example commands. Adjust include/library paths for your setup.

**Linux (GCC):**

```bash
gcc main.c -o capture_or_escape -lraylib -lGL -lm -lpthread -ldl -lrt
```

**Windows (MinGW):**

```bash
gcc main.c -o capture_or_escape.exe -I path\to\raylib\include -L path\to\raylib\lib \
  -lraylib -lopengl32 -lgdi32 -lwinmm
```

### Run

**Linux/macOS:**

```bash
./capture_or_escape
```

**Windows:**

```powershell
./capture_or_escape.exe
```

---

## Gameplay Guide

### Main Menu

* Select difficulty (**Easy**, **Medium**, **Hard**) by clicking the respective buttons.
* Click **Start** to begin the game.

### Gameplay

* Use **Arrow Keys** to move Pikachu.
* Press **Space** to shoot bullets (upward normally; **Raichu** shoots in four directions).
* Collect **elixirs** (purple, shows `E` if texture missing) to enable clearing all enemies with `S`.
* Collect **thunderstones** (orange, shows `T` if texture missing) to evolve into **Raichu** for \~3 seconds.
* Avoid **Pokeballs** (enemies) and, in **Hard** mode, **obstacles**.
* Score points by destroying enemies with bullets or using an elixir.

### Mini-Game (Second Chance)

* Triggered when hit by an enemy or obstacle (**once per game**).
* **Controls:**

  * Left/Right arrows → Aim bowling ball
  * `Space` → Charge power
  * `S` → Toggle strike mode
* Score a **strike** (knock down all pins) to **revive** and return to gameplay; otherwise, the game ends.

### Game Over

* Press `R` to **replay** with the same difficulty.
* Press `H` to **return to the main menu**.

---

## Controls

| Action                    | Key(s)           |
| ------------------------- | ---------------- |
| Move Pikachu              | Arrow Keys       |
| Shoot Bullets             | Space            |
| Activate Elixir           | S                |
| Replay (Closing Scene)    | R                |
| Main Menu (Closing Scene) | H                |
| Select Menu Options       | Mouse Left Click |

---

## Technical Details

### Game States

* `OPENING_SCENE` — Main menu for difficulty selection.
* `DIFFICULTY_TRANSITION` — Brief transition screen before gameplay.
* `GAMEPLAY` — Player movement, shooting, and power-ups.
* `MINI_GAME` — Bowling mini‑game for second chance.
* `CLOSING_SCENE` — Game over screen with replay or home options.

### Entities

* **Player:** Pikachu/Raichu with position, speed, and shooting mechanics.
* **Enemies:** Pokeballs that chase the player; speed scales with difficulty.
* **Bullets:** Projectiles shot by the player (single or multi‑directional as Raichu).
* **Obstacles:** Static barriers in **Hard** mode.
* **Elixirs:** Power-up to clear all enemies.
* **Thunderstones:** Power-up to temporarily evolve into Raichu.
* **Pins & Ball:** Bowling mini‑game elements with physics‑based collisions.

### Mechanics

* Enemy spawn rate increases based on **score** and **difficulty**.
* Power-up spawn intervals (by difficulty):

  * **Easy:** Elixir \~8s, Thunderstone \~8s
  * **Medium:** Elixir \~5s, Thunderstone \~10s
  * **Hard:** Elixir \~7s, Thunderstone \~12s
* Mini‑game ball follows an **elliptical path**; pins use collision detection.

### Audio

* **Background Music:** `bgm.mp3` loops continuously.
* **SFX:** `strike.wav` (pins), `dead.mp3` (player death).

---

## Notes

* Window is resizable (`FLAG_WINDOW_RESIZABLE`).
* Assets are loaded at startup; fallbacks are used if files are missing.
* Target framerate: **60 FPS**.
* Mini‑game uses a simplified physics model with an elliptical trajectory.

---

## Known Issues

* Missing assets cause warnings and fallback rendering (e.g., colored shapes or default font).
* The game assumes all assets are in the `resources/` directory.
* No pause functionality is implemented.

---

## Contributing

Contributions are welcome! Fork the repo, create a feature branch, and open a pull request. Suggestions for new features, bug fixes, or optimizations are appreciated.

---

## License

This project is **unlicensed** and free to use, modify, and distribute. Ensure you have the rights to use any assets included in the `resources/` directory.

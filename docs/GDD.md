# JAILBREAK 3D — Game Design Document

**Developer:** Stuart Lance Richards-Weir (NIA 288001) — solo project
**Course:** Jocs Electrònics 2026, UPF

---

## 1. Introduction

### Title
JAILBREAK 3D

### Abstract
**One-line:** A third-person stealth game where a prisoner sneaks out of a high-security prison at night, avoiding guards' sight and using noise to manipulate them.

**Full abstract:** The sequel to my 2D game *JAILBREAK*, now in 3D. The player controls a prisoner who must escape through three cell blocks of an open-roof prison under a starry night sky. Each block is a maze of brick corridors patrolled by guards with limited vision. The prisoner has no weapons: he can only stay out of sight, sprint (which is loud), and throw pebbles to lure guards away from their posts. Each block requires finding a key, opening a locked cell door and reaching the green exit hatch.

### Lore
The prisoner was jailed for a crime he didn't commit. Tonight the power is low, the guards are tired, and the walls have no roof. It's the only chance to get out.

---

## 2. Gameplay

### Mechanics overview
- **Movement:** walk (quiet) or sprint (fast, consumes stamina, makes noise every 0.3 s that nearby guards hear).
- **Stamina:** limited sprint bar that regenerates while walking or standing.
- **Pebbles:** 3 per block. Thrown in the camera direction with a parabolic arc; where they land they make a noise that pulls nearby guards to investigate.
- **Keys and doors:** keys float in the level; walking into a locked door with a key opens it (the door sinks into the floor).
- **Guards (AI):** state machine
  - *Patrol*: walk back and forth along a corridor, pausing at each end.
  - *Alert* ("!"): when the prisoner enters the vision cone (distance + angle + line-of-sight ray), the guard stops for 0.6 s and the cone turns red.
  - *Chase*: runs to the prisoner using A* pathfinding on the level grid, re-planning as the prisoner moves.
  - *Investigate*: goes to the position of a heard noise (sprint or pebble).
  - *Search*: looks around for a few seconds when the target is lost.
  - *Return*: walks back to its patrol post with A*.
- **Lives:** 3 per escape. Being touched by a guard costs a life and restarts the block (keys/doors keep their state).

### Core loop
Observe the guards' patrols (minimap + cones) → plan a route → sneak / distract with pebbles → get the key → open the door → reach the exit → next block (harder: more guards, more doors).

### Win / lose conditions
- **Win:** reach the exit of the third block. The end screen shows the total time and times caught.
- **Lose:** lose all 3 lives. The end screen shows the block reached.
- Both end screens allow playing again or returning to the menu.

---

## 3. The 3 C's

### Character
A blocky prisoner in an orange jumpsuit (built from boxes, with swinging arms and legs while walking). Not a fighter: vulnerable, so the game is about patience and timing. Guards are blue with caps, so they're easy to tell apart at a glance.

### Camera
Third-person orbit camera behind and above the player (about 6 units away, pitched down about 35°) so the player can see over the low prison walls and read the guards' vision cones on the floor. If a wall gets between the camera and the player, the camera rises over it instead of zooming in, so the view stays readable in narrow corridors. A minimap in the top-right corner rotates with the camera.

### Control
- **WASD / arrows:** move relative to the camera
- **Mouse:** rotate the camera (yaw / pitch)
- **Left Shift:** sprint
- **Left click:** throw pebble
- **ESC:** back to the menu
- Menus are used with the mouse (buttons).

---

## 4. Visual style references
- Low-poly / voxel look (Minecraft-like characters built from boxes), consistent with the pixel art of my 2D game.
- Night palette: dark blue fog, starry skybox, warm light around the player, yellow/red vision cones as the main readable gameplay element (inspired by *Commandos* and *Desperados* cones).

## 5. Similar game references
- **Commandos / Desperados III / Shadow Tactics:** vision cones and noise-based distraction.
- **Metal Gear Solid (1998):** "!" alert, guards investigating noises, searching state.
- **Monaco: What's Yours Is Mine:** top-down prison/heist stealth with simple readable visuals.

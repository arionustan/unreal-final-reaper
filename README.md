# Ultimatum: Reaper of Souls

## Submission contents

* **Unreal project (source files):** this repository, open `Ultimatum.uproject`.
* **Packaged playable build (Windows):** [`PlayableBuild/Ultimatum_Build.zip`](PlayableBuild/Ultimatum_Build.zip). Open the file page, press *Download raw file*, unzip, run `Ultimatum.exe`. Download it from that page, not from *Code > Download ZIP*, because the build is stored in Git LFS.
* **Gameplay video:** in the [`Video`](Video) folder. `Gameplay_Victory.mp4` is a full playthrough from the main menu to the victory screen. `Gameplay_Defeat.mp4` shows losing all three lives, respawning at the checkpoint after the first two deaths, and the defeat screen with the restart button.

Final project for **Unreal for Software Engineers, Fall 2026** (KBTU GameLab).
Engine: **Unreal Engine 5.6.1**, C++ + Blueprints, Windows.

## Idea and setting

You play a Reaper, a cloaked soul-collector with a scythe and a book of soul magic.
The Reaper descends into old catacombs to recover a lost relic, then crosses a portal
into the Arena of Souls, where cursed ghouls and soul casters guard the way out.
The mood is dark fantasy: stone halls, torches, purple fog and glowing souls.

## How to play

1. **Main menu**: Play, Controls, Quit.
2. **Chapter 1, Catacombs** (`/Game/Midterm/Maps/Midterm_Level`): open the gate with a button,
   ride the lift, avoid the pit and the laser, carry an energy crystal to the generator,
   solve the pressure-plate sequence puzzle and open the secret room. Wraiths patrol the halls.
   Take the **Reaper's relic**: the sealed portal opens and leads to chapter 2.
3. **Chapter 2, Arena of Souls** (`/Game/Endterm/Maps/Endterm_Arena`): kill 2 ghouls (melee, lunge,
   enrage) and 2 soul casters (ranged homing orbs, keep distance). When the arena is clear the exit
   portal opens. Entering it shows the **Victory** screen with time, kills and deaths.
4. You have **3 lives per chapter**. Each death respawns you at the last checkpoint.
   When the lives run out the **Game Over** screen offers *Restart chapter* or *Main menu*.

### Controls

| Key | Action |
|---|---|
| WASD, Space, Shift | move, jump, sprint |
| RMB / LMB | combat stance / scythe swing or spell |
| 1 / 2 | scythe / soul tome |
| Q | dash (invulnerable) |
| R | meditate (restore mana) |
| E | interact / pick up |
| F, G, Tab, Z / X | use item, drop item, inventory, change slot |
| M or Esc | pause menu (Esc only in the packaged build, in PIE Esc stops play) |

## Implementation (C++, `Source/Ultimatum`)

| Area | Classes |
|---|---|
| Hero, combat, death and respawn | `AHeroCharacter`, `AScytheWeapon`, `SoulMagic`, `UDashAbilityComponent`, `UInventoryComponent`, `AItemPickup` |
| Run state between levels (lives, deaths, kills, timer) | `UGameRun` (GameInstance subsystem) |
| Menus: main, controls, pause, game over, victory | `FinalUI` (Slate widgets added to the game viewport) |
| Main menu level | `AMainMenuGameMode` (no pawn, camera tagged `MenuCamera`) |
| Level flow | `AChapterPortal` (locked until relic is found / all enemies are dead, then travels or shows victory) |
| HUD | `AReaperHUD` (health, mana, stamina, hotbar, objective, chapter, lives, timer, enemy bars, enemies left) |
| Messages, banners, objectives | `UGameMessages` |
| Enemies and AI | `AEnemyBase`, `AEnemyAIController` (AI Perception sight + Behavior Tree), `EnemyBTNodes` (service, attack task, patrol point, combat position), `AEnemyWraith` |
| Puzzles and level props | gates, buttons, lift, jump pad, fuse + generator, laser `AKillGate`, pressure plate sequence lock, secret door, `AFallZone`, `ACheckpoint`, `ATorch`, `AQuestGoal` |
| FX and sound | `ReaperFX` (particle bursts, glow material, 2D/3D sounds) |

AI assets: `/Game/Endterm/AI/BB_Enemy`, `BT_Ghoul`, `BT_SoulCaster`.
Levels: `/Game/Final/Maps/MainMenu` (default map), `Midterm_Level`, `Endterm_Arena`.

## Build and run

* Open `Ultimatum.uproject` with UE 5.6, let it build the C++ module (or build `Ultimatum` in Visual Studio 2022, editor closed).
* Press Play on `MainMenu`.
* To package it again: `Platforms > Windows > Package Project`.

## Assets

* Hero (Nightshade) and ghoul (skeleton zombie) models and animations: Mixamo.
* Soul caster: UE Mannequin (Manny) with a custom dark material.
* Scythe mesh, stone textures and sound effects were generated procedurally for this project.

## Credits

Made by Alinur for KBTU GameLab. Developed with AI assistance (Claude) for code and level scripting.

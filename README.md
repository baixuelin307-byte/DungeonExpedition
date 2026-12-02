# Dungeon Expedition

A turn-based dungeon RPG written in C++17 for the Object Oriented Programming course (Project 4).
A party of three heroes (Warrior, Mage, Healer) fights through eight rooms and faces a two-phase Dragon boss.
The game has a graphical window (SFML 3) and a text mode.

## Features

- Three hero classes with different skills: Warrior (Slash, Power Strike, Guard), Mage (Staff Hit, Fireball, Poison Cloud), Healer (Smite, Heal, Barrier)
- Skills with MP cost and cooldown; shield and poison status effects
- Four enemy types with different behaviors: Goblin, Skeleton, Dark Priest and the Dragon boss
- The Dragon changes its behavior when its HP drops to 50 %
- Eight rooms: battle rooms, treasure rooms (equipment and potions), rest rooms (full recovery) and the boss room
- Equipment and items (Health Potion, Mana Potion)
- Mouse-driven menus, HP/MP bars, damage numbers and a battle log

## Requirements

- Windows 10/11 (the text mode also builds on Linux and macOS)
- A C++17 compiler (Visual Studio 2022 or later, or g++ 9 or later)
- CMake 3.15 or later
- Git and an internet connection for the first configuration (CMake downloads SFML 3.0.2 from GitHub)

## Build

### Visual Studio

1. Start Visual Studio, choose **Open a local folder** and select this folder (it contains `CMakeLists.txt`).
2. Wait until the CMake configuration has finished.
3. Choose the startup item `DungeonExpedition.exe` and press **Ctrl+F5**.

### Command line

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Text mode only (no SFML, no download):

```
cmake -S . -B build -DDUNGEON_GUI=OFF
cmake --build build
```

The executable looks for `assets/DejaVuSans.ttf` next to itself; the build copies the `assets` folder there.
When the executable is moved to another folder, move the `assets` folder with it.

## Run and controls

```
DungeonExpedition.exe [--console] [--auto] [--seed N] [--room N]
```

| Option | Meaning |
| --- | --- |
| (none) | graphical window |
| `--console` | text mode in the terminal |
| `--auto` | the game plays itself with random choices (text, for testing) |
| `--seed N` | fixed random seed |
| `--room N` | start in room N (1 to 8), useful for demos |

In the window, click a button or press the number shown on it. `Esc` goes back.
In text mode, type the number of a menu entry and press Enter.

Each round, every hero acts once (choose a skill and a target), then all enemies act.
Between rooms the camp menu lets you enter the next room, change equipment or use an item.
The run is won when the Dragon is defeated and lost when all heroes are down.

## Game rules

- Damage = max(1, attack x skill multiplier - defense), after shields absorb damage
- Poison ignores defense
- Every character regains 2 MP per turn
- Cooldowns tick down at the start of the owner's turn
- After a won battle, fallen heroes may be revived with 25 HP

## Project structure

```
CMakeLists.txt
assets/            font used by the window
src/
  Character.*      abstract base class of all fighters
  Hero.*           Warrior, Mage, Healer
  Enemy.*          Enemy, Boss, enemy behaviors (strategy)
  Skill.*          abstract Skill and the Attack, Heal, Shield, Poison skills
  StatusEffect.*   abstract StatusEffect, Shield and Poison
  Item.*           Equipment, Item (potions), Inventory
  Party.h          the three heroes
  Room.*           abstract Room, BattleRoom, TreasureRoom, RestRoom, Dungeon
  BattleManager.*  one battle: rounds, targets, items
  Context.h        state shared by rooms and battles
  Input.h          where decisions come from: console, automatic, window
  Gui.*            SFML front end (implements Input)
  Game.*, main.cpp menus, main loop, command line
```

## Object oriented design

| Concept | Where |
| --- | --- |
| Encapsulation | `Character` keeps HP, MP and stats private; changes go through `takeDamage`, `heal`, `spendMp` |
| Inheritance | `Character` -> `Hero` -> `Warrior`, `Mage`, `Healer`; `Character` -> `Enemy` -> `Boss` |
| Abstract classes and polymorphism | `Skill::execute`, `StatusEffect`, `Item`, `Room::enter`, `EnemyBehavior::act` |
| Strategy pattern | `EnemyBehavior` (Aggressive, Random, Cautious, Enraged); the Boss swaps its strategy in phase 2 |
| Template method | `Skill::use` checks cost and cooldown, then calls the virtual `execute` |
| Composition | `Party` owns its heroes, `Character` owns skills, effects and equipment, `Dungeon` owns rooms |
| Factory functions | `makeHero`, `makeEnemy`, `makeItem` |
| Interface / dependency inversion | the game logic only talks to `Input` and `ui::print`; console, automatic and SFML front ends plug in |
| STL and smart pointers | `std::vector`, `std::unique_ptr`, `std::function`, `std::map` |

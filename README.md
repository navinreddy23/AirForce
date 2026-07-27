# CPPND: AirForce

This is a repo for the Capstone project on Udacity. The game AirForce uses SFML for graphics and audio rendering.
The Player (Hero) flies an aircraft, fires a cannon and launches homing missiles to destroy the Enemy. As the Game
progresses through ten levels the difficulty increases, and bosses guard levels 4, 7 and 10.
Coins upgrade the Player's powers: lives, speed and missile ammunition. These components, such as Game, Player,
Coins etc., are divided into classes.

Game class takes the responsibility of managing the interaction between the different classes.
Menu class serves as a maintenance/service area during the initial-pause-gameover states.
Player class exists as long as the Game class exists.

The aim of the game is to score as high as possible. Enjoy playing AirForce!

## Controls

| Input | Action |
|---|---|
| Arrow keys **or** WASD | Fly |
| **Space** (hold) | Fire the cannon, about seven shots per second |
| **X** or **Left Ctrl** | Launch a homing missile |
| **Esc** or **P** | Pause |
| **Enter** | Select a menu item |

## Gameplay

- **Cannon.** Hold the fire key for continuous fire; there is a short cooldown between shots.
- **Missiles.** Ammunition is limited and earned from coins, so a missile is a decision rather than a
  second trigger. A missile turns at a capped rate, so it homes onto the nearest enemy convincingly but
  can still be out-manoeuvred. A direct hit **destroys any regular enemy outright**, at any level.
  The blast is centred on the aircraft it strikes and carries a generous radius, so nearby enemies take
  heavy splash damage too and firing into a cluster is far better than picking off a single target.
  The explosion also **destroys any incoming enemy fire** caught in it, which gives a missile a
  defensive use when you are boxed in. Against a boss, a missile is the heaviest weapon you have.
- **Coins.** Gold grants a life and two missiles. Silver grants extra speed (up to a ceiling) and one
  missile.
- **Grace period.** Taking a hit grants about a second of invulnerability, shown by the aircraft
  blinking. Without it, a single overlap could drain several lives in a handful of frames.
- **Combo.** Consecutive kills build a multiplier, up to **x4**, shown centre screen and applied to
  everything you score. Letting an enemy slip past you, dying, or simply going quiet for a few seconds
  drops it back to x1 — so it rewards staying on the offensive rather than turtling.
- **Levels.** Ten levels, driven by score. Enemies get faster, tougher, more numerous and more
  aggressive; from level 7 some of their shots are homing missiles. The scenery changes at level 6.
- **Enemy behaviour.** From level 3, enemies stop all flying the same way. **Hunters** track your
  altitude, **weavers** sweep on their own rhythm and ignore you, and **rushers** come in straight and
  noticeably faster. The mix tilts towards the aggressive types as the levels climb.
- **Bosses.** Levels 4, 7 and 10 are guarded by a boss with a health bar that flies in, holds station
  and weaves while firing. Regular enemy spawning pauses for the fight. The level 4 boss uses guns
  only; later bosses also launch missiles.
- **High score** persists between runs, in `highscore.txt` next to the `Assets` directory.

## Presentation

The backdrop is no longer a still image. Two banks of generated clouds drift across it at different
speeds — the near bank several times faster than the far one — and the drift accelerates with the
level, so the later stages feel faster as well as harder. There is no layered background art in the
repository, so the silhouettes are generated at startup and baked to textures, which keeps them
looking like one soft mass rather than a stack of translucent circles.

Everything that happens now leaves a mark: engine wash trails the aircraft, hits throw sparks, kills
throw tumbling debris, coins pop with a sparkle, the score you earn floats up from where you earned it,
enemies flash when damaged but survive, and going down takes the aircraft apart properly instead of
quietly swapping in a wreck sprite.

## Dependencies for Running Locally
* cmake >= 3.16
  * All OSes: [click here for installation instructions](https://cmake.org/install/)
  * On MacOS: `brew install cmake`
* make >= 4.1 (Linux, Mac), 3.81 (Windows)
  * Linux: make is installed by default on most Linux distros
  * Mac: [install Xcode command line tools to get make](https://developer.apple.com/xcode/features/)
  * Windows: [Click here for installation instructions](http://gnuwin32.sourceforge.net/packages/make.htm)
* A C++17 compiler (gcc/g++ >= 7, clang >= 5)
  * Linux: gcc / g++ is installed by default on most Linux distros
  * Mac: same deal as make - [install Xcode command line tools](https://developer.apple.com/xcode/features/)
  * Windows: recommend using [MinGW](http://www.mingw.org/)
* SFML > 2.3, recommended = 2.5.1
  * Linux: Install these dependencies on Linux [Click here] (https://gist.github.com/NoobsArePeople2/8086528)
    It is not required to install SFML on Linux by default.
  * MacOS: [Click here for instruction] (https://giovanni.codes/sfml-2-5-1-setup-on-macos-with-clion/)

On most platforms the installation of SFML is not required as it is provided with this repository.

## Basic Build Instructions

Clone this repo. `git clone https://github.com/navinreddy23/AirForce.git`

1. Configure and build: `cmake -S . -B build && cmake --build build -j`
2. Run it: `./build/AirForce`

The older workflow still works:

1. `mkdir build && cd build`
2. `cmake .. && make`
3. `./AirForce`

The game locates its assets from an absolute path recorded at configure time, so the binary runs from
any working directory. Add `-DCMAKE_BUILD_TYPE=Release` for an optimised build; the default is `Debug`.

### Building with CMake 4.x

The bundled SFML 2.5.1 declares `cmake_minimum_required(VERSION 3.0.2)`, which CMake 4 refuses.
`CMakeLists.txt` requests the compatibility minimum on your behalf, but if a future CMake removes that
escape hatch, configure with:

```
cmake -S . -B build -DCMAKE_POLICY_VERSION_MINIMUM=3.5
```

## Special Instruction for MacOS

Execution fails on MacOS due to the app being "unverified" [Visit this link to resolve](https://github.com/hashicorp/terraform/issues/23033)

## Credits

Missile artwork is derived from **World War 2 Vectors by Vecteezy** (asset `114951`), used under the
[Vecteezy Free License](https://www.vecteezy.com/licensing-agreement):
<https://www.vecteezy.com/free-vector/world-war-2>

See [`Assets/ATTRIBUTION.md`](Assets/ATTRIBUTION.md) for what was changed and the full credit.

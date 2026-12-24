Submission date: 12.01.27 (23:59)
# Prerequisites
make sure argos3 is installed:
```sh
argos3 -q all
```
the expected output is a printout of all available plugins (there are a lot).
- if argos isn't installed - refer to https://github.com/OmriPer/pipuck_sim/blob/main/docs/installation.md

# Exercise Instructions
You work in **teams of 2 students**.

**Capture the flag.** Write the controller of a team of **six Pi-pucks**. In every match your team plays another team: each team must **defend its own flag** and **bring the other team's flag to its own nest**. The first team to do so wins.

At the end of the semester all the teams meet in a **tournament**, and every team **presents** its strategy (see below).

Every robot of your team runs its own copy of your controller. The robots share nothing but what they tell each other by radio, and what they can see.

## The rules of the game
- **The arena** is split by the midline: the **blue half** (left) and the **red half** (right). Each team has a **nest** (a disc of radius 25 cm) on its half, and its flag starts at the centre of its nest.
- **Picking up a flag:** call `PickUp()` while the flag is within **6 cm** of the robot's centre. A robot carries at most one flag.
- **Carrying a flag is slow:** a robot that carries a flag moves at most **0.09 m/s** (a free robot: 0.154 m/s). This holds even when other robots push it.
- **Your own flag** may be moved (to hide it, for example), but only on **your half**: a robot that carries its own flag across the midline drops it there. `Drop()` puts a flag down where the robot stands.
- **Bringing your own flag back:** if your flag lies on the **enemy's half** (you stunned the robot that carried it, for example), `PickUp()` within 6 cm sends it straight back to the centre of your nest. Your robot doesn't carry it. The stunned robot stands on the flag, so you have to push against it. If both flags are within reach, `PickUp()` takes the enemy's flag.
- **Capturing:** a robot carrying the other team's flag with its centre **in its own nest**. Your team wins, and the match ends.
- **Duels:** when a blue and a red robot touch (their centres are less than 8.2 cm apart) for **0.3 s** in a row, the referee flips a coin:
  - the robot **on whose half the contact is** wins with probability **0.7** (on the midline itself: 0.5);
  - the loser is **stunned for 10 s**: it cannot move, its LEDs turn white, and it **drops the flag** it carries where it stands; either team may pick it up;
  - the winner is **immune for 3 s** (no duel can start), and so is the loser once its stun ends;
  - if a robot touches several enemies, each pair is decided on its own, the pair that touched first first.
- **A match lasts 5 minutes** (simulated time). No capture by then: a draw. A win is worth 3 points, a draw 1, a loss 0.

All the numbers are in `loop_functions/ctf_referee.hpp`.

## What a robot knows
Your team is one class derived from `CCtfRobot` (`ctf/ctf_robot.hpp`, read it). In `Step()`:

| | | |
|---|---|---|
| **Where am I** | `Position()`, `Heading()` | meters; heading counter-clockwise from +x |
| **The map** | `Map()` | the arena, the boxes and both nests (`ctf/ctf_map.hpp`) |
| **What I see** | `Blobs()` | every LED the camera sees: `Color`, `Distance` (m), `Bearing` |
| **What I hear** | `Messages()` | one per teammate in radio range: `Distance` (m), `Bearing`, `Data` |
| **What I touch** | `Rangefinders()[i]` | 8 distances, in meters, up to 0.3 |
| **My status** | `Stunned()`, `StunLeft()`, `Immune()`, `Carrying()`, `Time()` | |

Bearings are relative to the robot's front, counter-clockwise positive (left is positive), in $[-\pi, \pi]$.

**The camera** sees LEDs up to about **0.95 m** away in x and in y (a square around the robot, aligned with the arena). Walls, boxes and other robots hide what is behind them. It sees:
- **robots**: each has a ring of 8 LEDs, 4 cm from its centre, in its team's color: `RobotColor(BLUE)` is blue, `RobotColor(RED)` is red. A robot hides the LEDs on its far side, so you usually see 3 to 5 LEDs of each robot you see. A stunned robot's LEDs are white (`STUNNED_COLOR`).
- **flags**: `FlagColor(BLUE)` is cyan, `FlagColor(RED)` is magenta. A carried flag rides on top of its carrier.

The camera's distances have a little noise (about 2% of the distance).

**The radio** (range-and-bearing): `Send(bytes)` broadcasts at most **32 bytes**. Every teammate within **1.5 m**, with no wall or box in between, receives it in the next step, with the sender's distance and bearing. Every teammate in range is heard every step, even if it sent nothing (its `Data` is then all 0). The other team cannot hear you.

**The rangefinders**, seen from above, with the robot's front up:
```
            7   0
         6         1
        5           2
           4     3
```

**Actions:** `SetWheels(left, right)` in m/s (clamped to `MaxWheelSpeed()`: 0.154, 0.09 while carrying, 0 while stunned), `Send(bytes)`, `PickUp()`, `Drop()`. The LEDs belong to the referee.

**A grid** (`ctf/ctf_grid.hpp`), if you want it: free cells, Dijkstra distance fields over the map, and a downhill step along them. The staff teams use it.

**Robots share only through the radio.** All six robots of your team are objects of your one class, in one program: a `static` member or a global variable would be one copy shared by all six, a telepathic link that skips the radio, its range and its walls. So: **no `static` or global variables that carry information between robots** (constants, like `static constexpr Real GUARD_DISTANCE = 0.3;`, are fine). Every robot knows only what it senses and what it hears. This is checked by hand when grading.

Don't add sensors or actuators, don't read the arena files, and don't access the simulator (`CSimulator`, the space, or the loop functions) from your controller.

**`ctf_link()` is forbidden.** It is how the referee talks to the robots, and it reaches the other team's robots too. Code that uses it, or `CSimulator`, doesn't compile (`attempt to use poisoned ...`). Getting around this is also forbidden, and is checked by hand.

# The arenas
An arena is a text file (`.map`), one item per line, all in meters. `#` starts a comment.
```
arena  x0 y0 width height     the free area: (x0, y0) is its lower-left corner; walls are added around it
nest   blue|red x y           a team's nest (its flag starts here)
spawn  blue|red x y           where the team's robots start: a 2 x 3 block around (x, y)
box    cx cy width height     an obstacle: its centre and its size (boxes are not rotated)
```
The midline is the middle of the arena (`Map().MidX()`). Boxes are 20 cm tall: taller than the camera, so they hide what is behind them. `arenas/` has two arenas; write your own to test with. The tournament arenas follow the same format, and are point-symmetric (turn one 180° around its centre and blue and red swap), like ours.

# Work Space Structure
The `ex4_ws` Repository - https://github.com/OmriPer/ex4_ws
- **`teams/my_team/`**: your team. All the `.cpp` files in this folder are built into your team.
- **`teams/rushers/`, `teams/guards/`**: two simple teams to play against (read them, copy from them).
- **`teams/blockers/`, `all_attack/`, `nest_raiders/`, `carrier_chasers/`, `three_guards/`, `flag_runner/`, `search_party/`**: the seven teams of Tutorial 10. Part of your grade is to beat them.
- **`teams/common/`**: the helpers of Tutorials 9 and 10 (`DriveTo()`, `GoTo()`, `SeeRobots()`, ...). To use them, `#include "base_robot.hpp"` and derive your class from `CBaseRobot`. To change one, copy the file into `teams/my_team/` and change it there.
- **`ctf/`**: the robot's interface, the map and the grid.
- **`loop_functions/`**: the referee.
- **`arenas/`**: the arenas.
- **`check.sh`**: plays matches.

Every folder in `teams/` (except `common/`) is a team: to try a new idea against your current team, copy `teams/my_team` to `teams/my_team_v2`, and play one against the other. \
You only need to write code under `teams/my_team/`. **Don't modify** `ctf/`, `loop_functions/`, `teams/common/` or `check.sh`. The tournament uses its own copies.

# Self Test
Compile:
```sh
./compile_ws.sh
```
Play my_team against every other team in `teams/`, on every arena, 3 seeds, from both sides, and print a table:
```sh
./check.sh
SEEDS=10 ./check.sh
```
Watch one match in the ARGoS window, or play it without the window and print what happened:
```sh
./check.sh watch my_team rushers arenas/two_rooms.map 4
./check.sh match guards my_team arenas/open_field.map 2
```
The first team is blue, the second red. The last argument is the seed: the same seed replays the same match exactly. `TRACE=1 ./check.sh match ...` also writes every robot's position at every step into a `.csv` file next to the result.

The window draws every robot on a disc of its team's color (white while stunned, with a ring while immune), the nests, the midline, and the reach of every flag on the ground.

# The tournament
Every team plays every other team, on different arenas, with different seeds, and from both sides (once as blue, once as red). A win is worth 3 points, a draw 1, a loss 0. The points of all the matches add up to your place.

So don't tune your team to one arena or to one seed: play on arenas of your own, and with many seeds.

# The presentation
The presentations are in the last tutorial, on **13.01.27**. Every team presents for **5 minutes**, in the order of the team IDs. Show two things:
- **Your idea:** what your team does, and why it should win.
- **Your process:** how you got there, step by step. For every step: what you saw go wrong, what you changed, and how many matches you won before and after. Changes that didn't help count too.

# Grading
| Part | Weight |
|---|---|
| Tidy, documented and correct code | 20% |
| Presentation: your idea | 20% |
| Presentation: your process | 20% |
| Tournament score | 20% |
| Beats the teams of Tutorial 10 | 20% |

**Beats the teams of Tutorial 10:** your team plays each of its seven teams (they are in `teams/`), from both sides, on arenas you have not seen. You beat a team if you win at least 6 of every 10 matches against it; a draw is not a win. The grade is the part of the seven that you beat. You may build on the code of the tutorial, but a tutorial team that you hand in unchanged gets 0 in this part.

# Rules
1. Make sure your code is tidy and well-documented.
2. Make sure your team ID and the IDs of both students are written at the top of any file you modify.
3. Name any source you used in a README file.

# Files to submit
One `.zip` file per team, with:
1. Your `teams/my_team` folder.
2. Your presentation, as a PDF or PowerPoint file (if you made it in Google Slides, download it as one of these).
3. A README file with your team ID and the IDs of both students, and a list of any external source you used.

**Do not submit any executable files, or any files that can be regenerated** (for example the `build/` directory).

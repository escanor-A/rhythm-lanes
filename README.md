# Rhythm Lanes

A 2D rhythm game written in C++ with OpenGL and freeglut. Notes fall down four lanes and you hit them with the keyboard as they cross the hit line. It was built as a course project for Computer Graphics.

## Features

- 4 lanes, played with the D, F, J and K keys
- Hit judgement: PERFECT, GOOD or MISS
- Combo multiplier (up to x4)
- Groove bar (health) that drops on misses and bombs; the song fails if it reaches zero
- Three patterns (EASY, MEDIUM, HARD) with rising fall speed
- Note types: tap, hold, double (two lanes at once) and bomb (avoid it)
- Results screen with accuracy, max combo and a rank (S, A, B or C)
- Best score per pattern, saved to a file

## Controls

| Key | Action |
| --- | --- |
| D F J K | Hit notes in lanes 1 to 4 |
| 1 / 2 / 3 | Pick a pattern in the menu |
| ENTER / SPACE | Start |
| P | Pause |
| R | Restart |
| M | Back to menu (on the results screen) |
| ESC | Quit |

## Build and run

You need a C++ compiler and freeglut with OpenGL headers.

Linux (Debian/Ubuntu):

```
sudo apt install g++ freeglut3-dev mesa-common-dev libglu1-mesa-dev
g++ rhythm_lanes.cpp -o rhythm -lglut -lGL -lGLU
./rhythm
```

macOS:

```
g++ rhythm_lanes.cpp -framework GLUT -framework OpenGL -Wno-deprecated -o rhythm
./rhythm
```

Windows: use MinGW or Visual Studio with freeglut, and link freeglut, opengl32 and glu32.

Best scores are written to `rhythm_best.txt` next to the program.

## Files

- `rhythm_lanes.cpp`: the whole game in one file, split into 10 numbered sections (constants, data structures, pattern data, game state, drawing helpers, game logic, update timer, rendering, input, init and main). Code comments are mostly in Egyptian Arabic.
- `rhythm_lanes_HOWTO.md`: short install, compile and pattern-editing notes.

## How timing and scoring work

The game runs on a fixed 16 ms timer step. When you press a lane key, the difference between the press time and the note time decides the result:

- within 50 ms: PERFECT, 100 base points
- within 100 ms: GOOD, 50 base points
- otherwise the note is a MISS

Points are multiplied by `min(4, 1 + combo / 10)`, so the multiplier goes up every 10 hits in a row. A miss or a bomb resets the combo. Hold notes give points for every millisecond held, plus a bonus for finishing. Releasing within 150 ms of the end still counts as complete.

The groove bar starts at 50 out of 100. PERFECT adds 3, GOOD adds 1.5, a miss removes 8, and a bomb removes 15 and 50 points.

Rank is based on accuracy: 95% or more is S, 85% or more is A, 70% or more is B, and anything lower is C. A failed song is always C.

## Editing patterns

Patterns are arrays in Section 3 of the source. Each note is one line: `T(time_ms, lane)`, `H(time_ms, lane, length_ms)`, `B(time_ms, lane)` or `DBL(time_ms, lane1, lane2)`. Lanes are 0 to 3 for D, F, J, K. Keep each array sorted by time. The fall speed of each pattern is the second field in `PATTERNS[]`. The timing windows and point values are constants at the top of the file.

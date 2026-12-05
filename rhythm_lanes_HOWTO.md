# Rhythm Lanes: how to run

## Install (Linux, Debian/Ubuntu)
    sudo apt install g++ freeglut3-dev mesa-common-dev libglu1-mesa-dev

## Compile and run
    g++ rhythm_lanes.cpp -o rhythm -lglut -lGL -lGLU
    ./rhythm

Windows: use MinGW or Visual Studio with freeglut, link freeglut + opengl32 + glu32.
macOS: `g++ rhythm_lanes.cpp -framework GLUT -framework OpenGL -Wno-deprecated`.

## Controls
D F J K = lanes, P = pause, R = restart, 1/2/3 = pick pattern in menu,
ENTER/SPACE = start, M = menu (end screen), ESC = quit.
Best scores are saved in `rhythm_best.txt` next to the program.

## Change the patterns
Open Section 3. Each note is one line: T(time_ms, lane), H(time_ms, lane, length_ms),
B(time_ms, lane), DBL(time_ms, lane1, lane2). Lanes: 0=D 1=F 2=J 3=K.
Keep each array sorted by time. Fall speed is the second field of PATTERNS[] (pixels per ms).

## Tune the rules (Section 1)
PERFECT_WINDOW (50 ms) and GOOD_WINDOW (100 ms), points, and health changes are constants at the top.

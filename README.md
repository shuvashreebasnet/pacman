# Pacman
A recreation of the original pacman game in C.


We chose to recreate Pacman for our Systems Programming final project because it is a nostalgic and iconic game. The visuals are simple to create and sprites would only be able to go in 4 directions: Up, Down, Left, Right. With simple visuals, clear limitations in movement, and score and life counters, we hope to recreate the game in C.

We expect the following challenges:
- collision detection with Pacman and ghosts
- randomness of ghost directions
- proximity detection when a ghost recognizes that Pacman is nearby
- creating a maze with restrictive walls
- track defeats for respawn logic

## How to Run

### Requirements
- Linux
- Macos
- `gcc` compiler
- [raylib](https://www.raylib.com/) graphics library

### 1. Install raylib (one time only)
Try the package manager first:
```bash
sudo apt update
sudo apt install build-essential libraylib-dev
```

If that says `Unable to locate package`, build raylib from source:
```bash
sudo apt install build-essential git libasound2-dev libx11-dev libxrandr-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev libxcursor-dev libxinerama-dev
git clone --depth 1 https://github.com/raysan5/raylib.git
cd raylib/src
make PLATFORM=PLATFORM_DESKTOP
sudo make install
```

### 2. Compile the game
From inside the project folder:
```bash
gcc pacman_raylib.c -o pacman -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
```

### 3. Run
```bash
./pacman
```

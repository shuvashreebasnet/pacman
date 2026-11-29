#include "raylib.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAP_HEIGHT 15
#define MAP_WIDTH 29
#define TILE_SIZE 24
#define HUD_HEIGHT 50
#define GHOST_COUNT 4
#define STARTING_LIVES 3
#define POWER_DURATION 7.0f
#define GHOST_EAT_POINTS 200
#define CHASE_HEAD_START 12
#define CHASE_SLOWDOWN 2
#define SHY_DISTANCE 8
#define SHY_CORNER_ROW 13
#define SHY_CORNER_COLUMN 1

typedef struct {
    int row;
    int column;
} Position;

typedef struct {
    Position position;
    Color color;
    int previousRow;
    int previousColumn;
} Ghost;

typedef enum {
    SCREEN_START,
    SCREEN_PLAYING,
    SCREEN_WIN,
    SCREEN_GAME_OVER,
    SCREEN_QUIT
} GameState;

static const char map[MAP_HEIGHT][MAP_WIDTH + 1] = {
    "#############################",
    "#o......#...........#......o#",
    "#.#####.#####.#.#####.#####.#",
    "#.#.....#.....#.....#.....#.#",
    "#.#####.#####.#.#####.#####.#",
    "#.#.......................#.#",
    "#.#.######.##.####....#...#.#",
    "#......#...#.....#....#.....#",
    "#.#....#...#######.######.#.#",
    "#.#.......................#.#",
    "#.#####.#####.#.#####.#####.#",
    "#.#.....#.....#...........#.#",
    "#.#####.#####.#.#####.#####.#",
    "#o............#.....#......o#",
    "#############################"
};

static char board[MAP_HEIGHT][MAP_WIDTH + 1];
static int score;
static int pelletsLeft;
static int lives;
static float powerTimer;
static const Position ghostStarts[GHOST_COUNT] = {
    {5, 17},
    {3, 13},
    {5, 1},
    {7, 10}
};



static int isWalkable(int row, int column)
{
    return row >= 0 && row < MAP_HEIGHT &&
           column >= 0 && column < MAP_WIDTH &&
           map[row][column] != '#';
}

static Vector2 tileCenter(Position position)
{
    return (Vector2){
        position.column * TILE_SIZE + TILE_SIZE / 2.0f,
        HUD_HEIGHT + position.row * TILE_SIZE + TILE_SIZE / 2.0f
    };
}

static void resetGame(Position *pacman, Ghost ghosts[])
{
    for (int row = 0; row < MAP_HEIGHT; row++) {
        strcpy(board[row], map[row]);
    }

    score = 0;
    pelletsLeft = 0;
    lives = STARTING_LIVES;
    powerTimer = 0.0f;

    for (int row = 0; row < MAP_HEIGHT; row++) {
        for (int column = 0; column < MAP_WIDTH; column++) {
            if (board[row][column] == '.' ||
                board[row][column] == 'o') {
                pelletsLeft++;
            }
        }
    }

    pacman->row = 7;
    pacman->column = 14;

    for (int i = 0; i < GHOST_COUNT; i++) {
        ghosts[i].position = ghostStarts[i];
        ghosts[i].previousRow = -1;
        ghosts[i].previousColumn = -1;
    }
}

static void eatPellet(Position pacman)
{
    if (board[pacman.row][pacman.column] == '.') {
        board[pacman.row][pacman.column] = ' ';
        score += 10;
        pelletsLeft--;
    } else if (board[pacman.row][pacman.column] == 'o') {
        board[pacman.row][pacman.column] = ' ';
        score += 30;
        pelletsLeft--;
        powerTimer = POWER_DURATION;
    }
}

static int ghostCollision(Position pacman, Ghost ghosts[])
{
    for (int i = 0; i < GHOST_COUNT; i++) {
        if (pacman.row == ghosts[i].position.row &&
            pacman.column == ghosts[i].position.column) {
            return i;
        }
    }

    return -1;
}

static void drawPacman(Vector2 center, int direction, int moving)
{
    float mouthAngle = moving
        ? 5.0f + 40.0f * fabsf(sinf((float)GetTime() * 5.0f))
        : 35.0f;

    float angle = (float)direction;

    DrawCircleV(center, TILE_SIZE * 0.42f, YELLOW);

    Vector2 tip = {
        center.x + cosf(angle * DEG2RAD) *
                    TILE_SIZE * 0.48f,
        center.y + sinf(angle * DEG2RAD) *
                    TILE_SIZE * 0.48f
    };

    Vector2 upper = {
        center.x + cosf((angle - mouthAngle) * DEG2RAD) *
                    TILE_SIZE * 0.65f,
        center.y + sinf((angle - mouthAngle) * DEG2RAD) *
                    TILE_SIZE * 0.65f
    };

    Vector2 lower = {
        center.x + cosf((angle + mouthAngle) * DEG2RAD) *
                    TILE_SIZE * 0.65f,
        center.y + sinf((angle + mouthAngle) * DEG2RAD) *
                    TILE_SIZE * 0.5f
    };

    DrawTriangle(center, lower, upper, BLACK);
}

static void drawGhost(Ghost ghost)
{
    Vector2 center = tileCenter(ghost.position);
    float radius = TILE_SIZE * 0.38f;

    DrawCircle(center.x, center.y - 2, radius, ghost.color);

    DrawRectangle((int)(center.x - radius),
                  (int)(center.y - 2),
                  (int)(radius * 2),
                  (int)(radius + 3),
                  ghost.color);

    DrawCircle(center.x - 5, center.y - 4, 4, WHITE);
    DrawCircle(center.x + 5, center.y - 4, 4, WHITE);

    DrawCircle(center.x - 5, center.y - 4, 2, BLUE);
    DrawCircle(center.x + 5, center.y - 4, 2, BLUE);

    DrawCircle(center.x - 7, center.y + 9, 3, ghost.color);
    DrawCircle(center.x, center.y + 9, 3, ghost.color);
    DrawCircle(center.x + 7, center.y + 9, 3, ghost.color);
}

static void drawMaze(Ghost ghosts[])
{
    ClearBackground(BLACK);

    for (int row = 0; row < MAP_HEIGHT; row++) {
        for (int column = 0; column < MAP_WIDTH; column++) {
            Rectangle tile = {
                column * TILE_SIZE,
                HUD_HEIGHT + row * TILE_SIZE,
                TILE_SIZE,
                TILE_SIZE
            };

            if (board[row][column] == '#') {
                DrawRectangleLinesEx(tile, 2, BLUE);
            } else if (board[row][column] == '.' ||
                       board[row][column] == 'o') {
                Vector2 pellet = {
                    tile.x + TILE_SIZE / 2.0f,
                    tile.y + TILE_SIZE / 2.0f
                };

                float size = board[row][column] == 'o' ? 5.0f : 2.0f;
                Color color = board[row][column] == 'o'
                                  ? WHITE
                                  : LIGHTGRAY;

                DrawCircleV(pellet, size, color);
            }
        }
    }

    for (int i = 0; i < GHOST_COUNT; i++) {
        Ghost ghost = ghosts[i];
        if (powerTimer > 0.0f) {
            ghost.color = DARKBLUE;
        }
        drawGhost(ghost);
    }
}

static void moveGhost(Ghost *ghost)
{
    int directions[4][2] = {
        {-1, 0},
        {1, 0},
        {0, -1},
        {0, 1}
    };

    int choice = GetRandomValue(0, 3);

    int newRow =
        ghost->position.row + directions[choice][0];

    int newColumn =
        ghost->position.column + directions[choice][1];

    if (isWalkable(newRow, newColumn)) {
        ghost->previousRow = ghost->position.row;
        ghost->previousColumn = ghost->position.column;
        ghost->position.row = newRow;
        ghost->position.column = newColumn;
    }
}

static int distance(int row1, int column1, int row2, int column2)
{
    return abs(row1 - row2) + abs(column1 - column2);
}

static void moveGhostToward(Ghost *ghost, Position target)
{
    int rowChange[4] = {-1, 1, 0, 0};
    int columnChange[4] = {0, 0, -1, 1};
    int bestRows[4];
    int bestColumns[4];
    int bestCount = 0;
    int bestDistance = 0;
    int nextRow;
    int nextColumn;
    int i;

    for (i = 0; i < 4; i++)
    {
        int newRow = ghost->position.row + rowChange[i];
        int newColumn = ghost->position.column + columnChange[i];

        if (!isWalkable(newRow, newColumn))
        {
            continue;
        }

        if (newRow == ghost->previousRow && newColumn == ghost->previousColumn)
        {
            continue;
        }

        int d = distance(newRow, newColumn, target.row, target.column);

        if (bestCount == 0 || d < bestDistance)
        {
            bestDistance = d;
            bestCount = 0;
            bestRows[bestCount] = newRow;
            bestColumns[bestCount] = newColumn;
            bestCount++;
        }
        else if (d == bestDistance)
        {
            bestRows[bestCount] = newRow;
            bestColumns[bestCount] = newColumn;
            bestCount++;
        }
    }

    if (bestCount == 0)
    {
        if (!isWalkable(ghost->previousRow, ghost->previousColumn))
        {
            return;
        }
        nextRow = ghost->previousRow;
        nextColumn = ghost->previousColumn;
    }
    else
    {
        int choice = GetRandomValue(0, bestCount - 1);
        nextRow = bestRows[choice];
        nextColumn = bestColumns[choice];
    }

    ghost->previousRow = ghost->position.row;
    ghost->previousColumn = ghost->position.column;
    ghost->position.row = nextRow;
    ghost->position.column = nextColumn;
}

int main(void)
{
    Position pacman;
    Position target;

    Ghost ghosts[GHOST_COUNT] = {
        {{5, 17}, RED, -1, -1},
        {{3, 13}, PINK, -1, -1},
        {{5, 1}, SKYBLUE, -1, -1},
        {{7, 10}, ORANGE, -1, -1}
    };

    GameState state = SCREEN_START;

    int pacmanDirection = 0;
    int requestedDirection = 0;
    int moveRequested = 0;
    int pacmanMoving = 0;

    Vector2 pacmanPixel;
    float ghostTimer = 0.0f;
    int tick = 0;

    InitWindow(MAP_WIDTH * TILE_SIZE,
               HUD_HEIGHT + MAP_HEIGHT * TILE_SIZE,
               "Pac-Man");

    SetTargetFPS(60);
    SetRandomSeed((unsigned int)time(NULL));

    resetGame(&pacman, ghosts);
    target = pacman;
    pacmanPixel = tileCenter(pacman);

    while (!WindowShouldClose()) {
        float frameTime = GetFrameTime();

        if (state == SCREEN_START) {
            if (IsKeyPressed(KEY_P)) {
                resetGame(&pacman, ghosts);
                target = pacman;
                pacmanPixel = tileCenter(pacman);
                pacmanMoving = 0;
                moveRequested = 0;
                tick = 0;
                state = SCREEN_PLAYING;
            }

            if (IsKeyPressed(KEY_Q)) {
                state = SCREEN_QUIT;

            }

            if (state == SCREEN_START) {

                BeginDrawing();
                ClearBackground(BLACK);

                DrawText("PAC-MAN", (GetScreenWidth() - MeasureText("PAC-MAN", 42)) / 2, 90, 42, YELLOW);
                DrawText("*** collect all the pellets to win *** ", (GetScreenWidth() - MeasureText("*** collect all the pellets to win ***", 24)) / 2, 150, 24, BLUE);
                DrawText("W/A/S/D or arrow keys to move", (GetScreenWidth() - MeasureText("W/A/S/D or arrow keys to move", 18)) / 2, 200, 18, WHITE);
                DrawText("P - Play", (GetScreenWidth() - MeasureText("P - Play", 24)) / 2, 240, 24, GREEN);
                DrawText("Q - Quit", (GetScreenWidth() - MeasureText("Q - Quit", 24)) / 2, 280, 24, RED);

                EndDrawing();
                continue;
            }

        }
        if (state == SCREEN_QUIT && IsKeyPressed(KEY_ENTER)) {
            break;
        }

        if (state == SCREEN_PLAYING) {
            ghostTimer += frameTime;

            if (powerTimer > 0.0f) {
                powerTimer -= frameTime;
                if (powerTimer < 0.0f) {
                    powerTimer = 0.0f;
                }
            }

            if (IsKeyPressed(KEY_W) ||
                IsKeyPressed(KEY_UP)) {
                requestedDirection = 1;
                moveRequested = 1;
            }

            if (IsKeyPressed(KEY_S) ||
                IsKeyPressed(KEY_DOWN)) {
                requestedDirection = 2;
                moveRequested = 1;
            }

            if (IsKeyPressed(KEY_A) ||
                IsKeyPressed(KEY_LEFT)) {
                requestedDirection = 3;
                moveRequested = 1;
            }

            if (IsKeyPressed(KEY_D) ||
                IsKeyPressed(KEY_RIGHT)) {
                requestedDirection = 0;
                moveRequested = 1;
            }

            if (IsKeyPressed(KEY_Q)) {
                state = SCREEN_QUIT;
            }

            if (!pacmanMoving && moveRequested) {
                int rowChange[4] = {0, -1, 1, 0};
                int columnChange[4] = {1, 0, 0, -1};

                int newRow =
                    pacman.row +
                    rowChange[requestedDirection];

                int newColumn =
                    pacman.column +
                    columnChange[requestedDirection];

                if (isWalkable(newRow, newColumn)) {
                    target = (Position){newRow, newColumn};
                    pacmanMoving = 1;
                    moveRequested = 0;

                    pacmanDirection =
                        requestedDirection == 0 ? 0 :
                        requestedDirection == 1 ? 270 :
                        requestedDirection == 2 ? 90 : 180;
                } else {
                    moveRequested = 0;
                }
            }

            if (pacmanMoving) {
                Vector2 targetPixel = tileCenter(target);

                Vector2 difference = {
                    targetPixel.x - pacmanPixel.x,
                    targetPixel.y - pacmanPixel.y
                };

                float distance = sqrtf(
                    difference.x * difference.x +
                    difference.y * difference.y
                );

                float step = 120.0f * frameTime;

                if (distance <= step) {
                    pacmanPixel = targetPixel;
                    pacman = target;
                    eatPellet(pacman);
                    pacmanMoving = 0;
                } else {
                    pacmanPixel.x +=
                        difference.x / distance * step;

                    pacmanPixel.y +=
                        difference.y / distance * step;
                }
            }

            if (ghostTimer >= 0.25f) {
                ghostTimer = 0.0f;
                tick++;

                for (int i = 0; i < GHOST_COUNT; i++) {
                    if (i == 0 && powerTimer == 0.0f) {
                        if (tick > CHASE_HEAD_START && tick % CHASE_SLOWDOWN == 0) {
                            moveGhostToward(&ghosts[i], pacman);
                        }
                    } else if (i == 3 && powerTimer == 0.0f) {
                        if (tick > CHASE_HEAD_START && tick % CHASE_SLOWDOWN == 0) {
                            Position shyTarget = pacman;

                            if (distance(ghosts[i].position.row, ghosts[i].position.column, pacman.row, pacman.column) <= SHY_DISTANCE) {
                                shyTarget.row = SHY_CORNER_ROW;
                                shyTarget.column = SHY_CORNER_COLUMN;
                            }
                            moveGhostToward(&ghosts[i], shyTarget);
                        }
                    } else {
                        moveGhost(&ghosts[i]);
                    }
                }
            }

            int hit = ghostCollision(pacman, ghosts);
            if (hit >= 0 && powerTimer > 0.0f) {
                score += GHOST_EAT_POINTS;
                ghosts[hit].position = ghostStarts[hit];
                ghosts[hit].previousRow = -1;
                ghosts[hit].previousColumn = -1;
            } else if (hit >= 0) {
                lives--;

                if (lives > 0) {
                    pacman = (Position){7, 14};
                    target = pacman;
                    pacmanPixel = tileCenter(pacman);
                    pacmanMoving = 0;
                    moveRequested = 0;

                    for (int i = 0; i < GHOST_COUNT; i++) {
                        ghosts[i].position = ghostStarts[i];
                        ghosts[i].previousRow = -1;
                        ghosts[i].previousColumn = -1;
                    }
                    tick = 0;
                } else {
                    state = SCREEN_GAME_OVER;
                }
            }

            if (pelletsLeft == 0) {
                state = SCREEN_WIN;
            }
        }

        BeginDrawing();

        if (state == SCREEN_PLAYING) {
            drawMaze(ghosts);
            drawPacman(pacmanPixel,
                       pacmanDirection,
                       pacmanMoving);
            if (powerTimer > 0.0f) {
                DrawText(TextFormat("POWER: %.0f", powerTimer), 300, 16, 24, SKYBLUE);
            }

            DrawText(TextFormat("Score: %d   Lives: %d",
                               score, lives),
                     10, 12, 24, YELLOW);

            DrawText("P: Play  Q: Quit",
                     500, 16, 24, YELLOW);
        }
        else if (state == SCREEN_QUIT) {
            ClearBackground(BLACK);

            DrawText("THANKS FOR PLAYING!",
                (GetScreenWidth() - MeasureText("THANKS FOR PLAYING!", 42)) / 2, 150, 42, YELLOW);

            DrawText(TextFormat("Final Score: %d", score),
                (GetScreenWidth() - MeasureText(TextFormat("Final Score: %d", score), 26)) / 2, 220, 26, WHITE);

            DrawText("Press ENTER to exit", (GetScreenWidth() - MeasureText("Press ENTER to exit", 20)) / 2, 270, 20, RED);
        }
        else {
            ClearBackground(BLACK);

            DrawText(state == SCREEN_WIN
                         ? "YOU WIN!"
                         : "GAME OVER",
                     (GetScreenWidth() - MeasureText(state == SCREEN_WIN ? "YOU WIN!" : "GAME OVER", 42)) / 2, 100, 42,
                     state == SCREEN_WIN ? GREEN : RED);

            DrawText(TextFormat("Final score: %d",
                               score),
                     (GetScreenWidth() - MeasureText(TextFormat("Final score: %d", score), 24)) / 2, 180, 24, WHITE);

            DrawText("P - Play again", (GetScreenWidth() - MeasureText("P - Play again", 22)) / 2, 250, 22, GREEN);
            DrawText("Q - Quit", (GetScreenWidth() - MeasureText("Q - Quit", 22)) / 2, 290, 22, RED);

            if (IsKeyPressed(KEY_P)) {
                resetGame(&pacman, ghosts);
                target = pacman;
                pacmanPixel = tileCenter(pacman);
                pacmanMoving = 0;
                moveRequested = 0;
                tick = 0;
                state = SCREEN_PLAYING;
            }

            if (IsKeyPressed(KEY_Q)) {
                state = SCREEN_QUIT;
            }
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}

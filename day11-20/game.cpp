// Muhammad Noor ul Hassan | 260201063 | CS07-B
// CS07 Rush Hour - Phase 1 (20x20 Grid & Taxi Movement)

#include "util.h"
#include "rush_hour_board.h"
#include <iostream>
#include <string>
#include <cmath>

using namespace std;

// Definitions for shared board and taxi state declared in rush_hour_board.h
int board[GRID_SIZE][GRID_SIZE];
int taxiRow = GRID_SIZE - 1;
int taxiCol = 0;
int score   = 0;
int taxiColorIndex = YELLOW; // Allows yellow/red taxi selection

int colToX(int col) {
    return BOARD_OFFSET_X + col * TILE_SIZE;
}

int rowToY(int row) {
    return BOARD_OFFSET_Y + row * TILE_SIZE;
}

bool inBounds(int row, int col) {
    return row >= 0 && row < GRID_SIZE && col >= 0 && col < GRID_SIZE;
}

bool canDrive(int row, int col) {
    return inBounds(row, col) && board[row][col] == ROAD;
}

void addBuilding(int topRow, int leftCol, int height, int width) {
    for (int r = 0; r < height; ++r) {
        for (int c = 0; c < width; ++c) {
            int glRow = (GRID_SIZE - 1) - (topRow + r);
            int glCol = leftCol + c;
            if (inBounds(glRow, glCol)) {
                board[glRow][glCol] = BUILDING;
            }
        }
    }
}

void initBoard() {
    for (int r = 0; r < GRID_SIZE; ++r) {
        for (int c = 0; c < GRID_SIZE; ++c) {
            board[r][c] = ROAD;
        }
    }

    // Sample building blocks matching the 20x20 layout
    addBuilding(2, 2, 1, 5);
    addBuilding(2, 10, 1, 10);
    addBuilding(3, 6, 4, 2);
    addBuilding(4, 12, 5, 2);
    addBuilding(4, 18, 5, 1);
    addBuilding(6, 1, 1, 3);
    addBuilding(6, 14, 1, 4);
    addBuilding(7, 3, 2, 1);
    addBuilding(8, 5, 1, 3);
    addBuilding(9, 9, 1, 2);
    addBuilding(10, 7, 1, 3);
    addBuilding(11, 5, 5, 1);
    addBuilding(12, 12, 3, 1);
    addBuilding(13, 1, 2, 3);
    addBuilding(14, 8, 1, 5);
    addBuilding(14, 15, 4, 1);
    addBuilding(15, 16, 1, 4);
    addBuilding(17, 11, 3, 1);
    addBuilding(18, 17, 1, 2);

    // Keep the top-left taxi spawn cell drivable
    board[GRID_SIZE - 1][0] = ROAD;
}

void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
// ---------- PHASE 2: SIMPLE STRUCTS & DYNAMIC ARRAYS ----------
const int OBS_TREE = 0;                 // 0 represents a tree obstacle
const int OBS_BOX = 1;                  // 1 represents a box obstacle

const int HIT_NONE = 0;                 // Free road tile
const int HIT_BUILDING = 1;             // Black building or out-of-bounds
const int HIT_OBSTACLE = 2;             // Tree or box collision
const int HIT_PERSON = 3;               // Waiting passenger collision
const int HIT_CAR = 4;                  // Other car collision

const int MIN_PASSENGERS = 3;           // PDF minimum waiting passengers
const int MAX_PASSENGERS = 5;           // PDF maximum waiting passengers

struct Obstacle {
    int row;                            // Grid row (0 to GRID_SIZE - 1)
    int col;                            // Grid column (0 to GRID_SIZE - 1)
    int type;                           // OBS_TREE or OBS_BOX
};

struct Passenger {
    int row;                            // Pickup row
    int col;                            // Pickup column
    int destRow;                        // Destination row
    int destCol;                        // Destination column
    bool pickedUp;                      // True when inside the taxi
    bool active;                        // True while still on the board
};

struct NpcCar {
    int row;                            // Car row
    int col;                            // Car column
    int dirRow;                         // Vertical step (-1, 0, or 1)
    int dirCol;                         // Horizontal step (-1, 0, or 1)
    int colorIndex;                     // Index into colors[] (not taxi colors)
    bool passedByTaxi;                  // Prevents double overtake points
};

Obstacle* obstacles = nullptr;          // Dynamic obstacle array
int obstacleCount = 0;                  // Number of obstacles

Passenger* passengers = nullptr;        // Dynamic passenger array (size MAX_PASSENGERS)
int passengerCount = 0;                 // Active passengers (kept between 3 and 5)

NpcCar* npcCars = nullptr;              // Dynamic NPC car array
int npcCarCount = 0;                    // Current NPC car count
int npcCarCapacity = 20;                // Max NPC slots allocated

bool isRoadCell(int r, int c) {
    if (r < 0 || r >= GRID_SIZE || c < 0 || c >= GRID_SIZE) return false; // Stay inside 20x20 board
    return board[r][c] != BUILDING;     // Roads are non-building cells
}

bool isCellOccupied(int r, int c, int ignoreNpcIdx) {
    if (r == taxiRow && c == taxiCol) return true; // Keep taxi spawn/position free

    for (int i = 0; i < obstacleCount; ++i) {
        if (obstacles[i].row == r && obstacles[i].col == c) return true; // Avoid obstacles
    }
    for (int i = 0; i < passengerCount; ++i) {
        if (!passengers[i].active) continue;
        if (passengers[i].row == r && passengers[i].col == c) return true; // Avoid pickup cells
        if (passengers[i].pickedUp && passengers[i].destRow == r && passengers[i].destCol == c) return true; // Avoid active drop-off
    }
    for (int i = 0; i < npcCarCount; ++i) {
        if (i == ignoreNpcIdx) continue;
        if (npcCars[i].row == r && npcCars[i].col == c) return true; // Avoid other cars
    }
    return false;
}

void pickFreeRoadCell(int* outRow, int* outCol) {
    for (int tries = 0; tries < 500; ++tries) {
        int r = rand() % GRID_SIZE;     // Random row
        int c = rand() % GRID_SIZE;     // Random col
        if (isRoadCell(r, c) && !isCellOccupied(r, c, -1)) {
            *outRow = r;
            *outCol = c;
            return;
        }
    }
    for (int r = 0; r < GRID_SIZE; ++r) { // Guaranteed fallback scan
        for (int c = 0; c < GRID_SIZE; ++c) {
            if (isRoadCell(r, c) && !isCellOccupied(r, c, -1)) {
                *outRow = r;
                *outCol = c;
                return;
            }
        }
    }
}

void cleanupEntities() {
    delete[] obstacles;  obstacles = nullptr;  obstacleCount = 0;  // Free obstacle memory
    delete[] passengers; passengers = nullptr; passengerCount = 0; // Free passenger memory
    delete[] npcCars;    npcCars = nullptr;    npcCarCount = 0;    // Free NPC car memory
}

int pickNpcColorIndex() {
    for (int tries = 0; tries < 100; ++tries) {
        int idx = rand() % 16;
        if (idx != BLACK && idx != WHITE && idx != RED && idx != YELLOW) {
            return idx;
        }
    }
    return 1;
}

void initEntities(int startNpcCars) {
    cleanupEntities();                  // Safe re-init on restart

    if (startNpcCars < 0) startNpcCars = 0;
    if (startNpcCars > npcCarCapacity) startNpcCars = npcCarCapacity;

    obstacleCount = 6;                  // Initial trees/boxes on roads
    obstacles = new Obstacle[obstacleCount];
    for (int i = 0; i < obstacleCount; ++i) {
        pickFreeRoadCell(&obstacles[i].row, &obstacles[i].col);
        obstacles[i].type = (i % 2 == 0) ? OBS_TREE : OBS_BOX;
    }

    passengerCount = 4;                 // Strictly inside [3, 5]
    passengers = new Passenger[MAX_PASSENGERS];
    for (int i = 0; i < passengerCount; ++i) {
        pickFreeRoadCell(&passengers[i].row, &passengers[i].col);
        do {
            pickFreeRoadCell(&passengers[i].destRow, &passengers[i].destCol);
        } while (passengers[i].destRow == passengers[i].row && passengers[i].destCol == passengers[i].col);
        passengers[i].pickedUp = false;
        passengers[i].active = true;
    }

    npcCarCount = startNpcCars;
    npcCars = new NpcCar[npcCarCapacity];
    for (int i = 0; i < npcCarCount; ++i) {
        pickFreeRoadCell(&npcCars[i].row, &npcCars[i].col);
        npcCars[i].dirRow = (i % 2 == 0) ? 1 : 0;
        npcCars[i].dirCol = (i % 2 == 0) ? 0 : 1;
        npcCars[i].colorIndex = pickNpcColorIndex();
        npcCars[i].passedByTaxi = false;
    }
}

int checkCellHit(int r, int c) {
    if (!isRoadCell(r, c)) return HIT_BUILDING; // Building or edge

    for (int i = 0; i < obstacleCount; ++i) {
        if (obstacles[i].row == r && obstacles[i].col == c) return HIT_OBSTACLE;
    }
    for (int i = 0; i < passengerCount; ++i) {
        if (passengers[i].active && !passengers[i].pickedUp &&
            passengers[i].row == r && passengers[i].col == c) return HIT_PERSON;
    }
    for (int i = 0; i < npcCarCount; ++i) {
        if (npcCars[i].row == r && npcCars[i].col == c) return HIT_CAR;
    }
    return HIT_NONE;
}
void drawBoard() {
    // Draw a black outer border frame 4px wider than the board on all sides.
    DrawRectangle(BOARD_OFFSET_X - 4, BOARD_OFFSET_Y - 4,
                  BOARD_WIDTH + 8, BOARD_HEIGHT + 8, colors[BLACK]);

    // Fill the entire 20x20 board area with white so roads start clean.
    DrawRectangle(BOARD_OFFSET_X, BOARD_OFFSET_Y,
                  BOARD_WIDTH, BOARD_HEIGHT, colors[WHITE]);

    // Loop through every row from top/bottom index 0 to GRID_SIZE - 1.
    for (int r = 0; r < GRID_SIZE; ++r) {
        // Start scanning columns from the left edge of row r.
        int c = 0;
        // Scan across the row until we reach the last column.
        while (c < GRID_SIZE) {
            // Skip road tiles because they are already white.
            if (board[r][c] != BUILDING) {
                // Move to the next column.
                ++c;
                // Continue the while loop.
                continue;
            }
            // Save where this continuous horizontal building run begins.
            int startCol = c;
            // Keep extending while neighboring tiles in the same row are buildings.
            while (c < GRID_SIZE && board[r][c] == BUILDING) {
                // Advance column index.
                ++c;
            }
            // Compute total pixel width of this horizontal building strip.
            int runWidth = (c - startCol) * TILE_SIZE;
            // Draw the entire horizontal building run as one solid black rectangle.
            DrawRectangle(colToX(startCol), rowToY(r),
                          runWidth, TILE_SIZE, colors[BLACK]);
        }
    }

    // Loop through every column so tall vertical blocks are also solid.
    for (int c = 0; c < GRID_SIZE; ++c) {
        // Start scanning rows from index 0 in column c.
        int r = 0;
        // Scan down the column until the end of the grid.
        while (r < GRID_SIZE) {
            // Skip non-building cells.
            if (board[r][c] != BUILDING) {
                // Move to the next row.
                ++r;
                // Continue the while loop.
                continue;
            }
            // Record the starting row of this vertical building run.
            int startRow = r;
            // Extend while consecutive cells below are buildings.
            while (r < GRID_SIZE && board[r][c] == BUILDING) {
                // Advance row index.
                ++r;
            }
            // Compute total pixel height of this vertical building pillar.
            int runHeight = (r - startRow) * TILE_SIZE;
            // Draw the vertical building run as one solid black rectangle.
            DrawRectangle(colToX(c), rowToY(startRow),
                          TILE_SIZE, runHeight, colors[BLACK]);
        }
    }

    // Draw long vertical lines from the bottom to the top of the board (no cubes).
    for (int c = 0; c <= GRID_SIZE; ++c) {
        // Convert column index c into its X coordinate in pixels.
        int x = colToX(c);
        // Draw one continuous vertical line across the full board height.
        DrawLine(x, BOARD_OFFSET_Y, x, BOARD_OFFSET_Y + BOARD_HEIGHT,
                 1, colors[DIM_GRAY]);
    }

    // Draw the bottom horizontal edge of the board.
    DrawLine(BOARD_OFFSET_X, BOARD_OFFSET_Y,
             BOARD_OFFSET_X + BOARD_WIDTH, BOARD_OFFSET_Y, 1, colors[DIM_GRAY]);
    // Draw the top horizontal edge of the board.
    DrawLine(BOARD_OFFSET_X, BOARD_OFFSET_Y + BOARD_HEIGHT,
             BOARD_OFFSET_X + BOARD_WIDTH, BOARD_OFFSET_Y + BOARD_HEIGHT, 1, colors[DIM_GRAY]);
}

void drawTaxi() {
    int x = colToX(taxiCol);
    int y = rowToY(taxiRow);
    DrawRectangle(x + 5, y + 8, TILE_SIZE - 10, TILE_SIZE - 16, colors[taxiColorIndex]);
    DrawCircle(x + 11, y + 6, 4, colors[BLACK]);
    DrawCircle(x + TILE_SIZE - 11, y + 6, 4, colors[BLACK]);
}
void drawEntities() {
    // Highlight the picked-up passenger's destination in green on the grid
    for (int i = 0; i < passengerCount; ++i) {
        if (passengers[i].active && passengers[i].pickedUp) {
            int gx = colToX(passengers[i].destCol);                  // Destination column in pixels
            int gy = rowToY(passengers[i].destRow);                  // Destination row in pixels
            DrawRectangle(gx + 2, gy + 2, TILE_SIZE - 4, TILE_SIZE - 4, colors[GREEN]); // Green drop-off tile
        }
    }

    // Draw road obstacles (boxes and trees)
    for (int i = 0; i < obstacleCount; ++i) {
        int x = colToX(obstacles[i].col);                            // Obstacle X coordinate
        int y = rowToY(obstacles[i].row);                            // Obstacle Y coordinate
        if (obstacles[i].type == OBS_BOX) {
            DrawRectangle(x + 6, y + 6, TILE_SIZE - 12, TILE_SIZE - 12, colors[BLACK]); // Box silhouette
        } else {
            DrawCircle(x + TILE_SIZE / 2, y + TILE_SIZE / 2, 6, colors[GREEN]); // Tree canopy
        }
    }

    // Draw waiting passengers as stick figures
    for (int i = 0; i < passengerCount; ++i) {
        if (!passengers[i].active || passengers[i].pickedUp) continue; // Skip passengers already in the taxi
        int cx = colToX(passengers[i].col) + TILE_SIZE / 2;          // Horizontal center of cell
        int by = rowToY(passengers[i].row) + 6;                      // Base Y inside cell
        DrawCircle(cx, by + 14, 3, colors[BLACK]);                     // Head
        DrawLine(cx, by + 11, cx, by + 4, 2, colors[BLACK]);            // Torso
        DrawLine(cx - 4, by + 9, cx + 4, by + 9, 2, colors[BLACK]);      // Arms
        DrawLine(cx, by + 4, cx - 3, by, 2, colors[BLACK]);             // Left leg
        DrawLine(cx, by + 4, cx + 3, by, 2, colors[BLACK]);             // Right leg
    }

    // Draw NPC cars (rectangle body with two wheels)
    for (int i = 0; i < npcCarCount; ++i) {
        int x = colToX(npcCars[i].col);                              // Car X coordinate
        int y = rowToY(npcCars[i].row);                              // Car Y coordinate
        DrawRectangle(x + 5, y + 8, TILE_SIZE - 10, TILE_SIZE - 16, colors[npcCars[i].colorIndex]); // Car body
        DrawCircle(x + 11, y + 6, 4, colors[BLACK]);                     // Left wheel
        DrawCircle(x + TILE_SIZE - 11, y + 6, 4, colors[BLACK]);        // Right wheel
    }
}
void GameDisplay() {
    glClearColor(0.92f, 0.92f, 0.92f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    drawBoard();
    drawEntities();                                                  // Render green destination, obstacles, people, NPCs
    drawTaxi();

    glutSwapBuffers();
}

void NonPrintableKeys(int key, int x, int y) {
    int nextRow = taxiRow;
    int nextCol = taxiCol;

    if (key == GLUT_KEY_LEFT)  nextCol--;
    if (key == GLUT_KEY_RIGHT) nextCol++;
    if (key == GLUT_KEY_UP)    nextRow++;
    if (key == GLUT_KEY_DOWN)  nextRow--;

    int hit = checkCellHit(nextRow, nextCol);

    if (hit == HIT_NONE) {
        taxiRow = nextRow;
        taxiCol = nextCol;
    } else if (hit == HIT_BUILDING) {
        cout << "Blocked by building or edge." << endl;
    } else if (hit == HIT_OBSTACLE) {
      int penalty = 2; if (taxiColorIndex == YELLOW) penalty = 4; score -= penalty;
        cout << "Hit obstacle! Score: " << score << endl;
    } else if (hit == HIT_PERSON) {
        score -= 5;
        cout << "Hit pedestrian! Score: " << score << endl;
    } else if (hit == HIT_CAR) {
        int penalty = 3; if (taxiColorIndex == YELLOW) penalty = 2; score -= penalty;
        cout << "Hit NPC car! Score: " << score << endl;
    }

    glutPostRedisplay();
}
void handlePassengerAction() {
    int activeIdx = -1;
    for (int i = 0; i < passengerCount; ++i) {
        if (passengers[i].active && passengers[i].pickedUp) {
            activeIdx = i;
            break;
        }
    }

    if (activeIdx != -1) {
        if (taxiRow == passengers[activeIdx].destRow &&
            taxiCol == passengers[activeIdx].destCol) {
            passengers[activeIdx].active = false;
            passengers[activeIdx].pickedUp = false;
            score += 10;
            cout << "Passenger dropped! (+10) Score: " << score << endl;
        } else {
            cout << "Can't drop here. Head to the green destination." << endl;
        }
        return;
    }

    for (int i = 0; i < passengerCount; ++i) {
        if (!passengers[i].active || passengers[i].pickedUp) continue;
        int dist = abs(taxiRow - passengers[i].row) + abs(taxiCol - passengers[i].col);
        if (dist <= 1) {
            passengers[i].pickedUp = true;
            cout << "Passenger picked up! Drive to the green tile." << endl;
            return;
        }
    }

    cout << "No passenger nearby to pick up." << endl;
}
void PrintableKeys(unsigned char key, int x, int y) {
    if (key == KEY_ESC) {
        cleanupEntities();
        exit(0);
    }
    if (key == 'r' || key == 'R') {
        taxiRow = GRID_SIZE - 1;
        taxiCol = 0;
        score   = 0;
        initBoard();
        initEntities(4);
    }
    if (key == ' ') {
        handlePassengerAction();
    }
    glutPostRedisplay();
}

void Timer(int unused) {
    glutTimerFunc(100, Timer, 0);
    glutPostRedisplay();
}

void MouseMoved(int x, int y) { glutPostRedisplay(); }
void MousePressedAndMoved(int x, int y) { glutPostRedisplay(); }

void MouseClicked(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        int glY = WINDOW_HEIGHT - y;
        int col = (x - BOARD_OFFSET_X) / TILE_SIZE;
        int row = (glY - BOARD_OFFSET_Y) / TILE_SIZE;
        if (inBounds(row, col)) {
            cout << "Cell (" << row << ", " << col << ") -> "
                 << (board[row][col] == ROAD ? "ROAD" : "BUILDING") << endl;
        }
    }
    glutPostRedisplay();
}

int main(int argc, char* argv[]) {
    InitRandomizer();
    initBoard();
    initEntities(4);
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("Rush Hour - 20x20");
    SetCanvasSize(WINDOW_WIDTH, WINDOW_HEIGHT);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutPassiveMotionFunc(MouseMoved);
    glutMotionFunc(MousePressedAndMoved);
    glutTimerFunc(100, Timer, 0);

    glutMainLoop();
    return 0;
}

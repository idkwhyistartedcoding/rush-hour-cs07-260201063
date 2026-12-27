// Muhammad Noor ul Hassan | 260201063 | CS07-B
// CS07 Rush Hour - Board constants, shared state, and helper declarations

#ifndef RUSH_HOUR_BOARD_H
#define RUSH_HOUR_BOARD_H

// Window dimensions matching the starter FreeGLUT template
const int WINDOW_WIDTH  = 1020;
const int WINDOW_HEIGHT = 840;

// 20x20 grid layout and pixel size per tile
const int GRID_SIZE = 20;
const int TILE_SIZE = 36;

// Centered board metrics with top margin reserved for the HUD
const int BOARD_WIDTH    = GRID_SIZE * TILE_SIZE;
const int BOARD_HEIGHT   = GRID_SIZE * TILE_SIZE;
const int BOARD_OFFSET_X = (WINDOW_WIDTH - BOARD_WIDTH) / 2;
const int BOARD_OFFSET_Y = 30;

// Tile occupancy values stored in board[row][col]
const int ROAD     = 0;
const int BUILDING = 1;

// Shared board and taxi state (defined in game.cpp)
extern int board[GRID_SIZE][GRID_SIZE];
extern int taxiRow;
extern int taxiCol;
extern int score;

// Coordinate conversion and collision helpers
int  colToX(int col);
int  rowToY(int row);
bool inBounds(int row, int col);
bool canDrive(int row, int col);
void addBuilding(int topRow, int leftCol, int height, int width);
void initBoard();

#endif

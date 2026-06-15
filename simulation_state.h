#ifndef SIMULATION_STATE_H
#define SIMULATION_STATE_H

#include <string>

// ============================================================================
#define MAX_ROWS 100
#define MAX_COLS 100
#define EMPTY_CELL '.'
#define MAX_TRAINS 200
#define MAX_SWITCHES 26
#define MAX_SPAWN_POINTS 50
#define MAX_DESTINATION_POINTS 50

#define NORMAL_WEATHER "NORMAL"
#define RAINY_WEATHER "RAIN"
#define FOGY_WEATHER "FOG"

// ----------------------------------------------------------------------------
// GLOBALS
// ----------------------------------------------------------------------------
extern std::string currentLevelWeather;

extern char grid[MAX_ROWS][MAX_COLS];
extern int gridRows;
extern int gridCols;

extern int trainCount;
extern int trains[MAX_TRAINS][5];       // tick, row, col, direction, colour
extern int trainStates[MAX_TRAINS][6];  // x, y, direction, dest_x, dest_y , onScreen

extern int ticks;
extern int switchCount;
extern int switches[MAX_SWITCHES][9];   // mode ,row, col, up right down left state0 state1
extern int switchStates[MAX_SWITCHES][2]; // moveCount(init), direction

extern int spawnPointCount;
extern int spawnPoints[MAX_SPAWN_POINTS][2];

extern int destinationPointCount;
extern int destinationPoints[MAX_DESTINATION_POINTS][2];

extern int seed;

extern bool emergencyHalt_State;

// ----------------------------------------------------------------------------
// INITIALIZATION
// ----------------------------------------------------------------------------
void initializeSimulationState();

#endif

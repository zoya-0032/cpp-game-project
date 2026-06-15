#include "simulation_state.h"
#include <iostream>

using namespace std;

// ============================================================================
// SIMULATION_STATE.CPP - Global state definitions
// ============================================================================

int ticks = 0;
// ----------------------------------------------------------------------------
// GRID
// ----------------------------------------------------------------------------
char grid[MAX_ROWS][MAX_COLS];
int gridRows = 0;
int gridCols = 0;

// ----------------------------------------------------------------------------
// TRAINS
// ----------------------------------------------------------------------------
int trainCount = 0;
int trains[MAX_TRAINS][5];
int trainStates[MAX_TRAINS][6];

// ----------------------------------------------------------------------------
// SWITCHES
// ----------------------------------------------------------------------------
int switchCount = 0;
int switches[MAX_SWITCHES][9];
int switchStates[MAX_SWITCHES][2];

std::string currentLevelWeather = "";

// ----------------------------------------------------------------------------
// SPAWN AND DESTINATION POINTS
// ----------------------------------------------------------------------------
int spawnPointCount = 0;
int spawnPoints[MAX_SPAWN_POINTS][2];

int destinationPointCount = 0;
int destinationPoints[MAX_DESTINATION_POINTS][2];


int seed = 0;

// ----------------------------------------------------------------------------
// EMERGENCY HALT
// ----------------------------------------------------------------------------
bool emergencyHalt_State = false;

// ============================================================================
// INITIALIZE SIMULATION STATE
// ============================================================================
void initializeSimulationState() {

    // Reset grid
    for (int r = 0; r < MAX_ROWS; r++)
        for (int c = 0; c < MAX_COLS; c++)
            grid[r][c] = EMPTY_CELL;

    gridRows = 0;
    gridCols = 0;

    // Reset trains
    trainCount = 0;
    for (int i = 0; i < MAX_TRAINS; i++) {
        for (int j = 0; j < 6; j++) {
            trains[i][j] = 0;
            trainStates[i][j] = 0;
        }
    }

    // Reset switches
    switchCount = 0;
    for (int i = 0; i < MAX_SWITCHES; i++) {
        for (int j = 0; j < 9; j++)
            switches[i][j] = 0;

        switchStates[i][0] = 0;
        switchStates[i][1] = 0;
    }

    // Reset spawn points
    spawnPointCount = 0;
    for (int i = 0; i < MAX_SPAWN_POINTS; i++) {
        spawnPoints[i][0] = 0;
        spawnPoints[i][1] = 0;
    }

    // Reset destination points
    destinationPointCount = 0;
    for (int i = 0; i < MAX_DESTINATION_POINTS; i++) {
        destinationPoints[i][0] = 0;
        destinationPoints[i][1] = 0;
    }

    // Reset weather
    currentLevelWeather = NORMAL_WEATHER;

    // Reset emergency halt
    emergencyHalt_State = false;

    cout << "Simulation state initialized.\n";
}

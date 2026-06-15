#include "trains.h"
#include "simulation_state.h"
#include "grid.h"
#include "switches.h"
#include <cstdlib>
#include <iostream>

using namespace std;

#define MAX_TRAINS 100
#define MAX_GRID 100

// Temporary arrays for planned moves (collision system)
int plannedNextX[MAX_TRAINS];
int plannedNextY[MAX_TRAINS];
int plannedCurrX[MAX_TRAINS];
int plannedCurrY[MAX_TRAINS];
int plannedDistance[MAX_TRAINS];
int plannedWillMove[MAX_TRAINS];
int plannedCrash[MAX_TRAINS];

int emergencyHaltTimer = 0;   // 0 = off, >0 = active cooldown

// ----------------------------------------------------------------------------
// HELPER: FIND NEXT STEP USING SIMPLE BFS (ARRAYS, NO STL)
// ----------------------------------------------------------------------------
bool findNextStep(int sx, int sy, int destX, int destY, int* nextX, int* nextY) {
    if (sx == destX && sy == destY) {
        *nextX = sx;
        *nextY = sy;
        return false; // already at destination
    }

    int queueX[MAX_GRID * MAX_GRID];
    int queueY[MAX_GRID * MAX_GRID];
    bool visited[MAX_GRID][MAX_GRID] = {false};
    int parentX[MAX_GRID][MAX_GRID];
    int parentY[MAX_GRID][MAX_GRID];

    int front = 0, back = 0;

    queueX[back] = sx;
    queueY[back] = sy;
    back++;
    visited[sx][sy] = true;
    parentX[sx][sy] = -1;
    parentY[sx][sy] = -1;

    int dx[4] = {0, 0, -1, 1};
    int dy[4] = {-1, 1, 0, 0};

    bool found = false;

    while (front < back) {
        int x = queueX[front];
        int y = queueY[front];
        front++;

        if (x == destX && y == destY) {
            found = true;
            break;
        }

        for (int dir = 0; dir < 4; dir++) {
            int nx = x + dx[dir];
            int ny = y + dy[dir];

            if (nx < 0 || nx >= gridRows || ny < 0 || ny >= gridCols)
                continue;

            char tile = grid[nx][ny];
            if (tile == ' ' || tile == '.') continue;

            // Respect switches
            bool skip = false;
            for (int s = 0; s < switchCount; s++) {
                if (x == switches[s][1] && y == switches[s][2]) {
                    int swDir = switches[s][0]; // 0=up,1=down,2=left,3=right
                    if (!((dx[dir] == -1 && swDir == 0) || (dx[dir] == 1 && swDir == 1) ||
                          (dy[dir] == -1 && swDir == 2) || (dy[dir] == 1 && swDir == 3)))
                        skip = true;
                }
            }
            if (skip) continue;

            if (!visited[nx][ny]) {
                visited[nx][ny] = true;
                parentX[nx][ny] = x;
                parentY[nx][ny] = y;
                queueX[back] = nx;
                queueY[back] = ny;
                back++;
            }
        }
    }

    if (!found) {
        *nextX = sx;
        *nextY = sy;
        return false; // no path
    }

    // Backtrack to find first step
    int cx = destX, cy = destY;
    while (parentX[cx][cy] != sx || parentY[cx][cy] != sy) {
        int px = parentX[cx][cy];
        int py = parentY[cx][cy];
        cx = px;
        cy = py;
    }

    *nextX = cx;
    *nextY = cy;
    return true;
}

// ----------------------------------------------------------------------------
// SPAWN TRAINS FOR CURRENT TICK
// ----------------------------------------------------------------------------
void spawnTrainsForTick() {
    for (int i = 0; i < trainCount; i++) {
        // Only spawn inactive trains (status 0), never respawn arrived (-2)
        if (trainStates[i][5] != 0) continue;

        if (ticks >= trains[i][0]) {
            if (spawnPointCount > 0) {
                int sp = rand() % spawnPointCount;
                trainStates[i][0] = spawnPoints[sp][0];
                trainStates[i][1] = spawnPoints[sp][1];
            }
            trainStates[i][5] = 1; // active
            //cout << "Train " << i << " spawned at (" << trainStates[i][0] << "," << trainStates[i][1] << ") on tick " << ticks << "\n";
        }
    }
}

// ----------------------------------------------------------------------------
// DETERMINE NEXT POSITION for a train
// ----------------------------------------------------------------------------
bool determineNextPosition(int i, int* nextX, int* nextY) {
    if (trainStates[i][5] <= 0 || trainStates[i][5] == -2) return false; // skip inactive, crashed, arrived
    return findNextStep(trainStates[i][0], trainStates[i][1], trainStates[i][3], trainStates[i][4], nextX, nextY);
}

// ----------------------------------------------------------------------------
// DETERMINE ALL ROUTES
// ----------------------------------------------------------------------------
void determineAllRoutes() {
    for (int i = 0; i < trainCount; i++) {
        if (trainStates[i][5] <= 0 || trainStates[i][5] == -2) {
            plannedWillMove[i] = 0;
            continue;
        }

        determineNextPosition(i, &plannedNextX[i], &plannedNextY[i]);
        plannedCurrX[i] = trainStates[i][0];
        plannedCurrY[i] = trainStates[i][1];
        plannedDistance[i] = abs(trainStates[i][0] - trainStates[i][3]) + abs(trainStates[i][1] - trainStates[i][4]);
        plannedWillMove[i] = 1;
        plannedCrash[i] = 0;
    }
}

// ----------------------------------------------------------------------------
// DETECT COLLISIONS
// ----------------------------------------------------------------------------
void detectCollisions() {
    for (int i = 0; i < trainCount; i++) {
        if (plannedWillMove[i] == 0) continue;
        for (int j = i + 1; j < trainCount; j++) {
            if (plannedWillMove[j] == 0) continue;

            // same tile collision
            if (plannedNextX[i] == plannedNextX[j] && plannedNextY[i] == plannedNextY[j]) {
                if (plannedDistance[i] > plannedDistance[j]) plannedWillMove[j] = 0;
                else if (plannedDistance[i] < plannedDistance[j]) plannedWillMove[i] = 0;
                else plannedCrash[i] = plannedCrash[j] = 1;
            }

            // swap collision
            if (plannedNextX[i] == plannedCurrX[j] && plannedNextY[i] == plannedCurrY[j] &&
                plannedNextX[j] == plannedCurrX[i] && plannedNextY[j] == plannedCurrY[i]) {
                if (plannedDistance[i] > plannedDistance[j]) plannedWillMove[j] = 0;
                else if (plannedDistance[i] < plannedDistance[j]) plannedWillMove[i] = 0;
                else plannedCrash[i] = plannedCrash[j] = 1;
            }
        }
    }
}

// ----------------------------------------------------------------------------
// MOVE ALL TRAINS
// ----------------------------------------------------------------------------
void moveAllTrains() {
    determineAllRoutes();
    detectCollisions();

    for (int i = 0; i < trainCount; i++) {
        if (trainStates[i][5] == -2) continue; // skip arrived trains

        if (plannedCrash[i]) {
            trainStates[i][5] = -1; // crashed
            cout << "Train " << i << " crashed at (" << plannedNextX[i] << "," << plannedNextY[i] << ")\n";
            continue;
        }

        if (plannedWillMove[i] == 1) {
            char nextTile = grid[plannedNextX[i]][plannedNextY[i]];
            if (nextTile != ' ' && nextTile != '.') {
                trainStates[i][0] = plannedNextX[i];
                trainStates[i][1] = plannedNextY[i];
            } else {
                plannedWillMove[i] = 0; // block invalid move
            }
        }
    }
}

// ----------------------------------------------------------------------------
// CHECK ARRIVALS
// ----------------------------------------------------------------------------
void checkArrivals() {
    for (int i = 0; i < trainCount; i++) {
        if (trainStates[i][5] <= 0 || trainStates[i][5] == -2) continue;

        if (trainStates[i][0] == trainStates[i][3] && trainStates[i][1] == trainStates[i][4]) {
            trainStates[i][5] = -2; // mark as arrived permanently
            cout << "Train " << i << " reached destination at tick " << ticks << "\n";
        }
    }
}

// ----------------------------------------------------------------------------
// APPLY EMERGENCY HALT (3x3 around switches)
// ----------------------------------------------------------------------------
void applyEmergencyHalt() {
    emergencyHaltTimer = 3;

    for (int i = 0; i < trainCount; i++) {
        if (trainStates[i][5] <= 0 || trainStates[i][5] == -2) continue;

        int tx = trainStates[i][0];
        int ty = trainStates[i][1];
        int stopTrain = 0;

        for (int s = 0; s < switchCount; s++) {
            int sx = switches[s][1];
            int sy = switches[s][2];

            if (tx >= sx - 1 && tx <= sx + 1 && ty >= sy - 1 && ty <= sy + 1) {
                stopTrain = 1;
                break;
            }
        }

        if (stopTrain) trainStates[i][5] = 0;
    }
}

// ----------------------------------------------------------------------------
// UPDATE EMERGENCY HALT
// ----------------------------------------------------------------------------
void updateEmergencyHalt() {
    if (emergencyHaltTimer > 0) {
        emergencyHaltTimer--;
        if (emergencyHaltTimer == 0) {
            for (int i = 0; i < trainCount; i++) {
                if (trainStates[i][5] == 0) trainStates[i][5] = 1;
            }
        }
    }
}

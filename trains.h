#ifndef TRAINS_H
#define TRAINS_H

// ============================================================================
// TRAINS.H - Train logic
// ============================================================================

#define MAX_TRAINS 200

// ----------------------------------------------------------------------------
// TRAIN SPAWNING
// ----------------------------------------------------------------------------
// Spawn trains for current tick (only if inactive & enough ticks passed).
void spawnTrainsForTick();

// ----------------------------------------------------------------------------
// TRAIN ROUTING
// ----------------------------------------------------------------------------
// Compute all routes for active trains.
void determineAllRoutes();

// Compute next position for train i.
bool determineNextPosition(int i, int* nextX, int* nextY);

// Get next direction toward destination.
int getNextDirection(int i);

// Choose best direction at a crossing.
int getSmartDirectionAtCrossing(int i);

// ----------------------------------------------------------------------------
// TRAIN MOVEMENT
// ----------------------------------------------------------------------------
// Move trains and apply planned movement.
void moveAllTrains();

// ----------------------------------------------------------------------------
// COLLISION DETECTION
// ----------------------------------------------------------------------------
// Detect collisions (same tile, swap, crossing).
void detectCollisions();

// ----------------------------------------------------------------------------
// ARRIVALS
// ----------------------------------------------------------------------------
// Detection of trains that reached destination.
void checkArrivals();

// ----------------------------------------------------------------------------
// EMERGENCY HALT
// ----------------------------------------------------------------------------
// Stop only trains that are inside the 3×3 area around ANY switch.
void applyEmergencyHalt();

// Optional halt update.
void updateEmergencyHalt();

#endif

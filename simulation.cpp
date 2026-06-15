#include "simulation.h"
#include "simulation_state.h"
#include "trains.h"
#include "switches.h"
#include "io.h"
#include <cstdlib>
#include <ctime>
#include <iostream>

using namespace std;

// ============================================================================
// SIMULATION.CPP - Implementation of main simulation logic
// ============================================================================

// ----------------------------------------------------------------------------
// INITIALIZE SIMULATION
// ----------------------------------------------------------------------------

void initializeSimulation() {
    cout << "Reset Function already called" << endl;
}

// ----------------------------------------------------------------------------
// SIMULATE ONE TICK
// ----------------------------------------------------------------------------

void simulateOneTick() {

    // 1. Spawn trains scheduled for this tick
    spawnTrainsForTick();

    // 2. Determine / recompute routes for all trains
    determineAllRoutes();

    // 3. Update automatic / smart switches
    updateSwitchCounters();

    // 4. Detect collisions BEFORE moving
    detectCollisions();

    // 5. Move all trains one tile
    moveAllTrains();

    // 6. Handle arrivals
    checkArrivals();

    // 7. Emergency halt logic (after movement)
    //applyEmergencyHalt();
    //updateEmergencyHalt();   // counts down 3 ticks

}


// ----------------------------------------------------------------------------
// CHECK IF SIMULATION IS COMPLETE
// ----------------------------------------------------------------------------

bool isSimulationComplete() {
    for (int i = 0; i < trainCount; i++) {
        if (trainStates[i][3] != trainStates[i][1] || trainStates[i][4] != trainStates[i][2]) {
            return false; // At least one train has not reached its destination
        }
    }

    return true;
}

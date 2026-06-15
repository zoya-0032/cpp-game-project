#include "switches.h"
#include "simulation_state.h"
#include "grid.h"
#include "io.h"
#include <iostream>

using namespace std;

// ============================================================================
// SWITCHES.CPP - Switch management
// ============================================================================

int queuedFlips[MAX_SWITCHES];   // 1 means flip queued
int switchFlipThreshold = 26;     // example 

// ----------------------------------------------------------------------------
// UPDATE SWITCH COUNTERS
// ----------------------------------------------------------------------------
void updateSwitchCounters() {
    //cout << "Updating switch counters...\n";
    for (int s = 0; s < switchCount; s++) {

        int sw_r = switches[s][1];
        int sw_c = switches[s][2];

        if (sw_r == -1 || sw_c == -1) continue; // ignore invalid switches (like S/D)

        // check all trains
        for (int t = 0; t < trainCount; t++) {
            if (trainStates[t][5] == 0) continue; // not active

            int tr = trainStates[t][0];
            int tc = trainStates[t][1];

            char tile = grid[tr][tc];
            if (tile == 'S' || tile == 'D') continue; // ignore spawn/destination

            // train is on the switch tile
            if (tr == sw_r && tc == sw_c) {
                switchStates[s][0]++;  // increment counter
                //cout << "Train " << t << " on switch " << s << " at (" << sw_r << "," << sw_c << "), counter = "<< switchStates[s][0] << "\n";

                if (switchStates[s][0] >= switchFlipThreshold) {
                    queuedFlips[s] = 1;
                    //cout << "Switch " << s << " queued for flip (threshold reached)\n";
                }
            }
        }
    }
}

// ----------------------------------------------------------------------------
// QUEUE SWITCH FLIPS
// ----------------------------------------------------------------------------
void queueSwitchFlips() {
    for (int s = 0; s < switchCount; s++) {
        if (switchStates[s][0] >= switchFlipThreshold) {
            queuedFlips[s] = 1;
            //cout << "Switch " << s << " queued for flip (via queueSwitchFlips)\n";
        }
    }
}

// ----------------------------------------------------------------------------
// APPLY DEFERRED FLIPS
// ----------------------------------------------------------------------------
void applyDeferredFlips() {
    for (int s = 0; s < switchCount; s++) {

        if (queuedFlips[s] == 1) {

            // toggle direction: 0 -> 1 or 1 -> 0
            int oldState = switchStates[s][1];
            if (switchStates[s][1] == 0)
                switchStates[s][1] = 1;
            else
                switchStates[s][1] = 0;

            cout << "Switch " << s << " flipped from state " << oldState
                 << " to " << switchStates[s][1] << "\n";

            // reset counter
            switchStates[s][0] = 0;

            // clear queued flip
            queuedFlips[s] = 0;
        }
    }
}

// ----------------------------------------------------------------------------
// UPDATE SIGNAL LIGHTS
// ----------------------------------------------------------------------------
void updateSignalLights() {
    for (int s = 0; s < switchCount; s++) {
        int state = switchStates[s][1];
        cout << "Switch " << s << " signal light updated to state " << state << "\n";
    }
}

// ----------------------------------------------------------------------------
// TOGGLE SWITCH STATE (Manual)
// ----------------------------------------------------------------------------
void toggleSwitchState() {
    for (int s = 0; s < switchCount; s++) {
        int oldState = switchStates[s][1];
        if (oldState == 0)
            switchStates[s][1] = 1;
        else
            switchStates[s][1] = 0;
        cout << "Switch " << s << " manually toggled from " << oldState
             << " to " << switchStates[s][1] << "\n";
    }
}

// ----------------------------------------------------------------------------
// GET SWITCH STATE FOR DIRECTION
// ----------------------------------------------------------------------------
int getSwitchStateForDirection(int s, int incomingDirection) {

    int dirState = switchStates[s][1]; // 0 or 1
    int outDir;

    if (dirState == 0) {
        outDir = switches[s][7];
    } else {
        outDir = switches[s][8];
    }

    // cout << "Switch " << s << " current state = " << dirState
    //      << ", incoming direction = " << incomingDirection
    //      << ", outgoing direction = " << outDir << "\n";

    return outDir;
}

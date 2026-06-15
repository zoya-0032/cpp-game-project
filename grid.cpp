#include "grid.h"
#include "simulation_state.h"

// ----------------------------------------------------------------------------
// Check if a position is inside the grid.
// ----------------------------------------------------------------------------
bool isInBounds(int x, int y) {
    return x >= 0 && x < gridRows && y >= 0 && y < gridCols;
}

// ----------------------------------------------------------------------------
// Check if a tile is a track tile.
// ----------------------------------------------------------------------------
bool isTrackTile(int x, int y) {
    if (!isInBounds(x, y)) return false;
    char tile = grid[x][y];
    return tile == '.' || tile == 'S' || tile == 'D'; // tracks, spawn, destination
}

// ----------------------------------------------------------------------------
// Check if a tile is a switch.
// ----------------------------------------------------------------------------
bool isSwitchTile(int x, int y) {
    if (!isInBounds(x, y)) return false;
    char tile = grid[x][y];
    return tile >= 'A' && tile <= 'Z';
}

// ----------------------------------------------------------------------------
// Get switch index from character.
// ----------------------------------------------------------------------------
int getSwitchIndex(char switchChar) {
    if (switchChar >= 'A' && switchChar <= 'Z')
        return switchChar - 'A';
    return -1;
}

// ----------------------------------------------------------------------------
// Check if a position is a spawn point.
// ----------------------------------------------------------------------------
bool isSpawnPoint(int x, int y) {
    if (!isInBounds(x, y)) return false;
    return grid[x][y] == 'S';
}

// ----------------------------------------------------------------------------
// Check if a position is a destination.
// ----------------------------------------------------------------------------
bool isDestinationPoint(int x, int y) {
    if (!isInBounds(x, y)) return false;
    return grid[x][y] == 'D';
}

// ----------------------------------------------------------------------------
// Toggle a safety tile.
// ----------------------------------------------------------------------------
bool toggleSafetyTile(int x, int y) {
    if (!isInBounds(x, y)) return false;

    if (grid[x][y] == 'X') {
        grid[x][y] = '.'; // remove safety
    } else if (grid[x][y] == '.') {
        grid[x][y] = 'X'; // add safety
    } else {
        return false; // cannot toggle non-track tiles
    }

    return true;
}

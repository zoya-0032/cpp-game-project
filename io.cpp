#include "io.h"
#include "simulation_state.h"
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

// ---------------------------------------------------------------------------
// LOAD LEVEL FILE
// ---------------------------------------------------------------------------
// manually parse integer (no stoi)
int toInt(const string &s) {
    int val = 0;
    int sign = 1;
    int i = 0;
    if (s[0] == '-') { sign = -1; i = 1; }
    for (; i < s.length(); i++) {
        if (s[i] >= '0' && s[i] <= '9') {
            val = val * 10 + (s[i] - '0');
        }
    }
    return val * sign;
}

// Helper function to trim whitespace from a string
string trim(const string &str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

void readInputFile(
    ifstream &file,
    string &name,
    int &rows,
    int &cols,
    int &seed,
    string &weather,
    string mapGrid[],
    string switchLines[],
    int &switchCount,
    string trainLines[],
    int &trainCount
) {
    string line;

    // Reset counters
    switchCount = 0;
    trainCount = 0;

    // Read until we find NAME:
    while (getline(file, line)) {
        line = trim(line);
        if (line == "NAME:") break;
    }
    
    // NAME:
    getline(file, name);
    name = trim(name);
    cout << "Level name: " << name << "\n";

    // ROWS:
    while (getline(file, line)) {
        line = trim(line);
        if (line == "ROWS:") break;
    }
    getline(file, line);
    rows = toInt(trim(line));
    cout << "Grid rows: " << rows << "\n";

    // COLS:
    while (getline(file, line)) {
        line = trim(line);
        if (line == "COLS:") break;
    }
    getline(file, line);
    cols = toInt(trim(line));
    cout << "Grid cols: " << cols << "\n";

    // SEED:
    while (getline(file, line)) {
        line = trim(line);
        if (line == "SEED:") break;
    }
    getline(file, line);
    seed = toInt(trim(line));
    cout << "Seed value: " << seed << "\n";

    // WEATHER:
    while (getline(file, line)) {
        line = trim(line);
        if (line == "WEATHER:") break;
    }
    getline(file, weather);
    weather = trim(weather);
    cout << "Weather: " << weather << "\n";

    // MAP:
    while (getline(file, line)) {
        line = trim(line);
        if (line == "MAP:") break;
    }
    
    cout << "Loading map...\n";
    for (int i = 0; i < rows; i++) {
        getline(file, line);
        // Check if we reached the next section
        if (trim(line) == "SWITCHES:") {
            // Adjust rows if map ended early
            break;
        }
        mapGrid[i] = line;
        cout << "Map[" << i << "]: " << line << "\n";
    }

    // SWITCHES:
    cout << "Loading switches...\n";
    while (getline(file, line)) {
        line = trim(line);
        if (line == "TRAINS:") break;
        if (line.empty()) continue;

        switchLines[switchCount] = line;
        cout << "Switch[" << switchCount << "]: " << line << "\n";
        switchCount++;
        if (switchCount >= MAX_SWITCHES) break;
    }
    cout << "Total switches loaded: " << switchCount << "\n";

    // TRAINS:
    cout << "Loading trains...\n";
    while (getline(file, line)) {
        line = trim(line);
        if (line.empty()) continue;

        trainLines[trainCount] = line;
        cout << "Train[" << trainCount << "]: " << line << "\n";
        trainCount++;
        if (trainCount >= MAX_TRAINS) break;
    }

    cout << "Total trains loaded: " << trainCount << "\n";

    cout << "Input file read successfully.\n";
}

// Find switch position in grid
void findSwitchPosition(char switchLetter, int &row, int &col) {
    for (int r = 0; r < gridRows; r++) {
        for (int c = 0; c < gridCols; c++) {
            if (grid[r][c] == switchLetter) {
                row = r;
                col = c;
                return;
            }
        }
    }
    row = -1;
    col = -1;
}

// Parse a switch line and store in global switches array
void parseSwitchLine(const string &line, int switchIndex) {
    int partIndex = 0;
    int start = 0;
    char switchLetter = ' ';
    
    // Initialize switch array to -1
    for (int i = 0; i < 9; i++) {
        switches[switchIndex][i] = -1;
    }
    
    for (int i = 0; i <= line.length(); i++) {
        if (i == line.length() || line[i] == ' ') {
            if (start < i) { // Found a non-empty part
                string part = line.substr(start, i - start);
                
                switch (partIndex) {
                    case 0: // Switch letter (A-Z)
                        switchLetter = part[0];
                        break;
                    case 1: // Mode (PER_DIR=0, GLOBAL=1)
                        switches[switchIndex][0] = (part == "PER_DIR") ? 0 : 1;
                        break;
                    case 2: // Initial state
                        switches[switchIndex][1] = toInt(part);
                        break;
                    case 3: // K_UP
                        switches[switchIndex][2] = toInt(part);
                        break;
                    case 4: // K_RIGHT
                        switches[switchIndex][3] = toInt(part);
                        break;
                    case 5: // K_DOWN
                        switches[switchIndex][4] = toInt(part);
                        break;
                    case 6: // K_LEFT
                        switches[switchIndex][5] = toInt(part);
                        break;
                    case 7: // State0 name
                        switches[switchIndex][6] = 0; // Store as 0 for STRAIGHT
                        break;
                    case 8: // State1 name
                        switches[switchIndex][7] = 1; // Store as 1 for TURN
                        break;
                }
                partIndex++;
            }
            start = i + 1;
        }
    }
    
    // Find switch position in grid and store it
    int row, col;
    findSwitchPosition(switchLetter, row, col);
    if (row != -1 && col != -1) {
        switches[switchIndex][8] = row * 100 + col; // Encode position as row*100 + col
    }
}

// Parse a train line and store in global trains array
void parseTrainLine(const string &line, int trainIndex) {
    int partIndex = 0;
    int start = 0;
    
    // Initialize train array
    for (int i = 0; i < 6; i++) {
        trains[trainIndex][i] = 0;
    }
    
    for (int i = 0; i <= line.length(); i++) {
        if (i == line.length() || line[i] == ' ') {
            if (start < i) { // Found a non-empty part
                string part = line.substr(start, i - start);
                trains[trainIndex][partIndex] = toInt(part);
                partIndex++;
                if (partIndex >= 5) break; // Only 5 fields per train
            }
            start = i + 1;
        }
    }
}

// Initialize train states with destination points
void initializeTrainStates() {
    srand(seed);
    for (int i = 0; i < trainCount; i++) {
        // Pick a random spawn point
        if (spawnPointCount > 0) {
            int idx = rand() % spawnPointCount; 
            trainStates[i][0] = spawnPoints[idx][0]; // x (row)
            trainStates[i][1] = spawnPoints[idx][1]; // y (col)
        } else {
            // Fallback if no spawn points exist
            trainStates[i][0] = 0;
            trainStates[i][1] = 0;
        }

        // Random initial direction (0=up, 1=right, 2=down, 3=left)
        trainStates[i][2] = rand() % 4; 

        // Assign a destination point randomly
        if (destinationPointCount > 0) {
            int point = rand() % destinationPointCount;
            trainStates[i][3] = destinationPoints[point][0]; // dest_x
            trainStates[i][4] = destinationPoints[point][1]; // dest_y
        } else {
            trainStates[i][3] = gridCols - 1; // default
            trainStates[i][4] = trainStates[i][1];
        }

        trainStates[i][5] = 0; // onScreen = false
    }
}

// Initialize switch states
void initializeSwitchStates() {
    for (int i = 0; i < switchCount; i++) {
        // moveCount initialized to 0, direction from switches[][1] (initial state)
        switchStates[i][0] = 0; // moveCount
        switchStates[i][1] = switches[i][1]; // initial direction
    }
}

// Extract spawn and destination points from the grid
void extractSpecialPoints() {
    spawnPointCount = 0;
    destinationPointCount = 0;
    
    for (int r = 0; r < gridRows; r++) {
        for (int c = 0; c < gridCols; c++) {
            if (grid[r][c] == 'S') {
                // Found spawn point
                if (spawnPointCount < MAX_SPAWN_POINTS) {
                    spawnPoints[spawnPointCount][0] = r;
                    spawnPoints[spawnPointCount][1] = c;
                    spawnPointCount++;
                }
            } else if (grid[r][c] == 'D') {
                // Found destination point
                if (destinationPointCount < MAX_DESTINATION_POINTS) {
                    destinationPoints[destinationPointCount][0] = r;
                    destinationPoints[destinationPointCount][1] = c;
                    destinationPointCount++;
                }
            }
        }
    }
    
    cout << "Extracted " << spawnPointCount << " spawn points and " 
         << destinationPointCount << " destination points from grid.\n";
}

bool loadLevelFile() {
    const string filename = "data/levels/complex_network.lvl";
    cout << "Loading level file: " << filename << "\n";

    ifstream file(filename);
    if (!file.is_open()) {
        cout << "Error: Could not open level file: " << filename << "\n";
        return false;
    }

    // Temporary variables for readInputFile
    string name, weather;
    int rows, cols ;
    string mapGrid[MAX_ROWS];
    string switchLines[MAX_SWITCHES];
    string trainLines[MAX_TRAINS];
    int tempSwitchCount, tempTrainCount;

    // Read file into temporary arrays
    readInputFile(file, name, rows, cols, seed, weather,
                  mapGrid, switchLines, tempSwitchCount,
                  trainLines, tempTrainCount);
    file.close();

    // Initialize global simulation state first
    initializeSimulationState();

    // Copy to global variables
    gridRows = rows;
    gridCols = cols;
    currentLevelWeather = weather;
    
    cout << "Level name: " << name << "\n";
    cout << "Grid size: " << gridRows << "x" << gridCols << "\n";
    cout << "Weather: " << currentLevelWeather << "\n";

    // Load map into global grid
    cout << "Loading map into global grid...\n";
    for (int r = 0; r < gridRows; r++) {
        for (int c = 0; c < gridCols; c++) {
            if (c < mapGrid[r].length())
                grid[r][c] = mapGrid[r][c];
            else
                grid[r][c] = EMPTY_CELL;
        }
    }

    // Extract spawn and destination points from grid
    extractSpecialPoints();

    // Parse and load switches
    cout << "Loading switches into global array...\n";
    for (int i = 0; i < tempSwitchCount; i++) {
        if (i < MAX_SWITCHES) {
            parseSwitchLine(switchLines[i], i);
            char switchLetter = switchLines[i][0];
            cout << "Loaded switch " << switchLetter << " at index " << i 
                 << " (mode=" << switches[i][0] << ", init=" << switches[i][1] 
                 << ", K_values=" << switches[i][2] << "," << switches[i][3] 
                 << "," << switches[i][4] << "," << switches[i][5] << ")\n";
        }
    }
    switchCount = tempSwitchCount; // Update global switch count

    // Parse and load trains
    cout << "Loading trains into global array...\n";
    for (int i = 0; i < tempTrainCount; i++) {
        if (i < MAX_TRAINS) {
            parseTrainLine(trainLines[i], i);
            cout << "Loaded train " << i << ": tick=" << trains[i][0] 
                 << " pos=(" << trains[i][1] << "," << trains[i][2] 
                 << ") dir=" << trains[i][3] << " color=" << trains[i][4] << "\n";
        }
    }
    trainCount = tempTrainCount; // Update global train count

    // Initialize train states and switch states
    initializeTrainStates();
    initializeSwitchStates();

    cout << "Level file loaded successfully.\n";
    cout << "Total switches: " << switchCount << "\n";
    cout << "Total trains: " << trainCount << "\n";
    
    return true;
}

// ---------------------------------------------------------------------------
// LOGGING PLACEHOLDERS
// ---------------------------------------------------------------------------
void initializeLogFiles() {}
void logTrainTrace() {}
void logSwitchState() {}
void logSignalState() {}
void writeMetrics() {}
// ============================================================================
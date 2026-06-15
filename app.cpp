#include "app.h"
#include "../core/simulation_state.h"
#include "../core/simulation.h"
#include "../core/grid.h"
#include "../core/switches.h"
#include "../core/io.h"
#include "../core/trains.h"
#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <fstream>
using namespace std;
using namespace sf;

// ============================================================================
// APP.CPP - Implementation of SFML application (NO CLASSES)
// ============================================================================

// ----------------------------------------------------------------------------
// GLOBAL VARIABLES FOR APP STATE
// ----------------------------------------------------------------------------
static RenderWindow* g_window = nullptr;
static Font g_font;

const float WindowWidth = 1000.0f;
const float WindowHeight = 650.0f;

// View for camera (panning/zoom)
static View g_camera;

// Simulation state
static bool g_isPaused = false;
static bool g_isStepMode = false;

// Grid rendering parameters
static float g_cellSize = 25.0f;
static float g_gridOffsetX = 0.0f;
static float g_gridOffsetY = 30.0f;

// ----------------------------------------------------------------------------
// INITIALIZATION
// ----------------------------------------------------------------------------
bool initializeApp() {
    g_window = new RenderWindow(VideoMode(WindowWidth, WindowHeight), "Switchback Rails");
    if (!g_window) return false;

    g_window->setFramerateLimit(60);

    if (!g_font.loadFromFile("fonts/arial.ttf")) {
        cout << "Failed to load font.\n";
        return false;
    }

    g_camera = g_window->getView();

    cout << "Everything initialized successfully.\n";
    return true;
}

// ----------------------------------------------------------------------------
// DRAW STRING HELPER
// ----------------------------------------------------------------------------
void drawString(RenderWindow &window, const std::string &text,
                const Vector2f &position, const Font &font,
                unsigned int charSize = 20, Color color = Color(255, 0, 255))
{
    Text sfText;
    sfText.setFont(font);
    sfText.setString(text);
    sfText.setCharacterSize(charSize);
    sfText.setFillColor(color);
    sfText.setPosition(position);

    window.draw(sfText);
}

// ----------------------------------------------------------------------------
// MAIN RUN LOOP
// ----------------------------------------------------------------------------

void runApp() {
    ticks = 0;

    //------------------------------------------------------
    // TEXTURES
    //------------------------------------------------------
    Texture texHorizontal, texVertical, texCross;
    Texture texSource, texDestination, texTrain, texSwitch;
    
    //------------------------------------------------------
    // SPRITES
    //------------------------------------------------------
    Sprite sprHorizontal, sprVertical, sprCross;
    Sprite sprSource, sprDestination, sprTrain, sprSwitch;

    //------------------------------------------------------
    // LOAD TEXTURES
    //------------------------------------------------------
    cout << "Loading textures...\n";

    bool okH = texHorizontal.loadFromFile("sfml/sprites/horizontal.png");
    bool okV = texVertical.loadFromFile("sfml/sprites/vertical.png");
    bool okC = texCross.loadFromFile("sfml/sprites/cross.png");
    bool okS = texSource.loadFromFile("sfml/sprites/source.png");
    bool okD = texDestination.loadFromFile("sfml/sprites/destination.png");
    bool okT = texTrain.loadFromFile("sfml/sprites/train.png");
    bool okSw = texSwitch.loadFromFile("sfml/sprites/switch.png"); // Switch texture

    if (!okH) cout << "ERROR: Could not load horizontal.png\n";
    if (!okV) cout << "ERROR: Could not load vertical.png\n";
    if (!okC) cout << "ERROR: Could not load cross.png\n";
    if (!okS) cout << "ERROR: Could not load source.png\n";
    if (!okD) cout << "ERROR: Could not load destination.png\n";
    if (!okT) cout << "ERROR: Could not load train.png\n";
    if (!okSw) cout << "ERROR: Could not load switch.png\n";

    // Setup sprites with textures
    if (okH) sprHorizontal.setTexture(texHorizontal);
    if (okV) sprVertical.setTexture(texVertical);
    if (okC) sprCross.setTexture(texCross);
    if (okS) sprSource.setTexture(texSource);
    if (okD) sprDestination.setTexture(texDestination);
    if (okT) sprTrain.setTexture(texTrain);
    if (okSw) sprSwitch.setTexture(texSwitch);

    // Adjust max column width
    int newCols = gridCols;
    for (int r = 0; r < gridRows; r++) {
        for (int c = gridCols - 1; c > 0; c--) {
            if (grid[r][c] != '.' && gridCols > newCols) {
                newCols = c + 1;
            }
        }
    }
    gridCols = newCols;

    Clock tickClock;

    while (g_window->isOpen()) {
        Event event;
        while (g_window->pollEvent(event)) {
            if (event.type == Event::Closed)
                g_window->close();

            if (event.type == Event::KeyPressed) {
                if (event.key.code == Keyboard::Escape)
                    g_window->close();
                if (event.key.code == Keyboard::Space)
                    g_isPaused = !g_isPaused;
                if (event.key.code == Keyboard::Period)
                    g_isStepMode = true;
            }

            if (event.type == Event::MouseWheelScrolled) {
                Vector2i pixelPos = Mouse::getPosition(*g_window);
                Vector2f worldPos = g_window->mapPixelToCoords(pixelPos, g_camera);

                float zoomFactor = (event.mouseWheelScroll.delta > 0) ? 0.9f : 1.1f;
                g_camera.zoom(zoomFactor);

                Vector2f newCenter = worldPos + (g_camera.getCenter() - worldPos) * zoomFactor;
                g_camera.setCenter(newCenter);

                g_window->setView(g_camera);
            }
        }

        if ((!g_isPaused && tickClock.getElapsedTime().asSeconds() >= 1.0f) || g_isStepMode) {
            ticks++;
            tickClock.restart();
            g_isStepMode = false;

            cout << "----- Tick " << ticks << " -----\n";

            bool endPrinting = false;
            for (int i = 0 ; i < gridRows && endPrinting == false ; i++) {
                for (int j = 0 ; j < gridCols ; j++) {
                    bool trainHere = false;
                    for (int t = 0; t < trainCount; t++) {
                        if (trainStates[t][0] == i && trainStates[t][1] == j && trainStates[t][5] == 1) {
                            cout << "T";
                            trainHere = true;
                            break;
                        }
                    }
                    if (trainHere) continue;
                    
                    if (grid[i][j] == '.') {
                        endPrinting = true;
                        break;
                    }
                    cout << grid[i][j];
                }
                cout << "\n";
            }

            moveAllTrains();
            spawnTrainsForTick();
            determineAllRoutes();
            detectCollisions();
            updateSwitchCounters();
            applyDeferredFlips();
            checkArrivals();
            updateEmergencyHalt();
        }

        // RENDERING
        if (currentLevelWeather == RAINY_WEATHER)
            g_window->clear(Color(100, 100, 255));
        else if (currentLevelWeather == FOGY_WEATHER)
            g_window->clear(Color(200, 200, 200));
        else
            g_window->clear(Color::White);

        drawString(*g_window, "Tick: " + std::to_string(ticks), Vector2f(10, 10), g_font, 18);
        drawString(*g_window, "Weather: " + currentLevelWeather, Vector2f(10, 30), g_font, 18, Color::Cyan);

        // DRAW TRACK GRID
        for (int r = 0; r < gridRows; r++) {
            for (int c = 0; c < gridCols; c++) {
                char cellType = grid[r][c];
                
                // Check which sprite to use
                if (cellType == '-' || cellType == '=') {
                    if (texHorizontal.getSize().x > 0) {
                        sprHorizontal.setScale(
                            g_cellSize / sprHorizontal.getTexture()->getSize().x,
                            g_cellSize / sprHorizontal.getTexture()->getSize().y
                        );
                        sprHorizontal.setPosition(
                            g_gridOffsetX + c * g_cellSize,
                            g_gridOffsetY + r * g_cellSize
                        );
                        g_window->draw(sprHorizontal);
                    } else {
                        // Fallback rectangle
                        RectangleShape cellShape(Vector2f(g_cellSize, g_cellSize));
                        cellShape.setPosition(g_gridOffsetX + c * g_cellSize, g_gridOffsetY + r * g_cellSize);
                        cellShape.setFillColor(Color::Black);
                        g_window->draw(cellShape);
                    }
                }
                else if (cellType == '|') {
                    if (texVertical.getSize().x > 0) {
                        sprVertical.setScale(
                            g_cellSize / sprVertical.getTexture()->getSize().x,
                            g_cellSize / sprVertical.getTexture()->getSize().y
                        );
                        sprVertical.setPosition(
                            g_gridOffsetX + c * g_cellSize,
                            g_gridOffsetY + r * g_cellSize
                        );
                        g_window->draw(sprVertical);
                    } else {
                        RectangleShape cellShape(Vector2f(g_cellSize, g_cellSize));
                        cellShape.setPosition(g_gridOffsetX + c * g_cellSize, g_gridOffsetY + r * g_cellSize);
                        cellShape.setFillColor(Color::Black);
                        g_window->draw(cellShape);
                    }
                }
                else if (cellType == '+') {
                    if (texCross.getSize().x > 0) {
                        sprCross.setScale(
                            g_cellSize / sprCross.getTexture()->getSize().x,
                            g_cellSize / sprCross.getTexture()->getSize().y
                        );
                        sprCross.setPosition(
                            g_gridOffsetX + c * g_cellSize,
                            g_gridOffsetY + r * g_cellSize
                        );
                        g_window->draw(sprCross);
                    } else {
                        RectangleShape cellShape(Vector2f(g_cellSize, g_cellSize));
                        cellShape.setPosition(g_gridOffsetX + c * g_cellSize, g_gridOffsetY + r * g_cellSize);
                        cellShape.setFillColor(Color::Black);
                        g_window->draw(cellShape);
                    }
                }
                else if (cellType == 'S') {
                    if (texSource.getSize().x > 0) {
                        sprSource.setScale(
                            g_cellSize / sprSource.getTexture()->getSize().x,
                            g_cellSize / sprSource.getTexture()->getSize().y
                        );
                        sprSource.setPosition(
                            g_gridOffsetX + c * g_cellSize,
                            g_gridOffsetY + r * g_cellSize
                        );
                        g_window->draw(sprSource);
                    } else {
                        RectangleShape cellShape(Vector2f(g_cellSize, g_cellSize));
                        cellShape.setPosition(g_gridOffsetX + c * g_cellSize, g_gridOffsetY + r * g_cellSize);
                        cellShape.setFillColor(Color::Green);
                        g_window->draw(cellShape);
                    }
                }
                else if (cellType == 'D') {
                    if (texDestination.getSize().x > 0) {
                        sprDestination.setScale(
                            g_cellSize / sprDestination.getTexture()->getSize().x,
                            g_cellSize / sprDestination.getTexture()->getSize().y
                        );
                        sprDestination.setPosition(
                            g_gridOffsetX + c * g_cellSize,
                            g_gridOffsetY + r * g_cellSize
                        );
                        g_window->draw(sprDestination);
                    } else {
                        RectangleShape cellShape(Vector2f(g_cellSize, g_cellSize));
                        cellShape.setPosition(g_gridOffsetX + c * g_cellSize, g_gridOffsetY + r * g_cellSize);
                        cellShape.setFillColor(Color::Blue);
                        g_window->draw(cellShape);
                    }
                }
                // SWITCHES: Alphabets A-Z excluding S and D
                else if ((cellType >= 'A' && cellType <= 'Z') && cellType != 'S' && cellType != 'D') {
                    if (texSwitch.getSize().x > 0) {
                        sprSwitch.setScale(
                            g_cellSize / sprSwitch.getTexture()->getSize().x,
                            g_cellSize / sprSwitch.getTexture()->getSize().y
                        );
                        sprSwitch.setPosition(
                            g_gridOffsetX + c * g_cellSize,
                            g_gridOffsetY + r * g_cellSize
                        );
                        g_window->draw(sprSwitch);
                    } else {
                        // Fallback for switch - yellow rectangle
                        RectangleShape cellShape(Vector2f(g_cellSize, g_cellSize));
                        cellShape.setPosition(g_gridOffsetX + c * g_cellSize, g_gridOffsetY + r * g_cellSize);
                        cellShape.setFillColor(Color::Yellow);
                        g_window->draw(cellShape);
                    }
                }
            }
        }

        // DRAW TRAINS
        for (int i = 0; i < trainCount; i++) {
            if (trainStates[i][5] == 1) {
                int tr = trainStates[i][0];
                int tc = trainStates[i][1];

                if (texTrain.getSize().x > 0) {
                    sprTrain.setScale(
                        g_cellSize / sprTrain.getTexture()->getSize().x,
                        g_cellSize / sprTrain.getTexture()->getSize().y
                    );
                    sprTrain.setPosition(
                        g_gridOffsetX + tc * g_cellSize,
                        g_gridOffsetY + tr * g_cellSize
                    );
                    g_window->draw(sprTrain);
                } else {
                    CircleShape trainShape(g_cellSize / 3);
                    trainShape.setFillColor(Color::Red);
                    trainShape.setPosition(
                        g_gridOffsetX + tc * g_cellSize + g_cellSize / 6,
                        g_gridOffsetY + tr * g_cellSize + g_cellSize / 6
                    );
                    g_window->draw(trainShape);
                }
            }
        }

        g_window->display();
    }
}
// ----------------------------------------------------------------------------
// CLEANUP
// ----------------------------------------------------------------------------
void cleanupApp() {
    if (g_window) {
        g_window->close();
        delete g_window;
        g_window = nullptr;
    }
}

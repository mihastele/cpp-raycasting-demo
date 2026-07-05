#include <iostream>
#include <vector>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <thread>

#ifdef _WIN32
    // Windows-specific headers for terminal manipulation
    #define NOMINMAX
    #include <Windows.h>
#else
    // Linux/Unix-specific headers for non-blocking terminal input
    #include <unistd.h>
    #include <termios.h>
    #include <fcntl.h>
#endif

/**
 * Game Configuration and Global Variables
 */
int nScreenWidth = 80;      // Terminal width in characters
int nScreenHeight = 30;     // Terminal height in characters

float fPlayerX = 8.0f;      // Player X position in world space
float fPlayerY = 8.0f;      // Player Y position in world space
float fPlayerA = 0.0f;      // Player viewing angle (rotation)

int nMapHeight = 16;        // World map height (grid cells)
int nMapWidth = 16;         // World map width (grid cells)

float fFOV = 3.14159f / 4.0f; // Field of View (45 degrees)
float fDepth = 16.0f;         // Maximum rendering distance

#ifndef _WIN32
/**
 * kbhit() - Checks if a key has been pressed without blocking execution.
 * Implementation for POSIX systems (Linux/macOS).
 */
int kbhit() {
    struct termios oldt, newt;
    int ch;
    int oldf;

    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

    ch = getchar();

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);

    if(ch != EOF) {
        ungetc(ch, stdin);
        return 1;
    }

    return 0;
}

/**
 * getch() - Reads a single character from the keyboard without echoing it.
 */
char getch() {
    char buf = 0;
    struct termios old = {0};
    if (tcgetattr(0, &old) < 0) perror("tcsetattr()");
    old.c_lflag &= ~ICANON;
    old.c_lflag &= ~ECHO;
    old.c_cc[VMIN] = 1;
    old.c_cc[VTIME] = 0;
    if (tcsetattr(0, TCSANOW, &old) < 0) perror("tcsetattr ICANON");
    if (read(0, &buf, 1) < 0) perror ("read()");
    old.c_lflag |= ICANON;
    old.c_lflag |= ECHO;
    if (tcsetattr(0, TCSADRAIN, &old) < 0) perror ("tcsetattr ~ICANON");
    return (buf);
}
#endif

int main() {
    /**
     * Define the Game World Map
     * # = Wall, . = Empty space
     * The map is stored as a flat string, accessed using (y * width + x)
     */
    std::string map;
    map += "################";
    map += "#..............#";
    map += "#..###....###..#";
    map += "#..#........#..#";
    map += "#..#........#..#";
    map += "#..............#";
    map += "#......##......#";
    map += "#......##......#";
    map += "#..............#";
    map += "#..#........#..#";
    map += "#..#........#..#";
    map += "#..###....###..#";
    map += "#.......########";
    map += "#..............#";
    map += "#..............#";
    map += "################";

    // Timing variables for frame rate independence
    auto tp1 = std::chrono::system_clock::now();
    auto tp2 = std::chrono::system_clock::now();

    /**
     * Main Game Loop
     */
    while (true) {
        // Calculate Delta Time
        tp2 = std::chrono::system_clock::now();
        std::chrono::duration<float> elapsedTime = tp2 - tp1;
        tp1 = tp2;
        float fElapsedTime = elapsedTime.count();

        /**
         * 1. Handle Input
         * Movement is scaled by fElapsedTime to ensure consistent speed
         */
        #ifndef _WIN32
        if (kbhit()) {
            char key = getch();
            // Rotation
            if (key == 'a') fPlayerA -= (1.5f) * fElapsedTime;
            if (key == 'd') fPlayerA += (1.5f) * fElapsedTime;
            
            // Forward Movement with basic collision detection
            if (key == 'w') {
                fPlayerX += sinf(fPlayerA) * 5.0f * fElapsedTime;
                fPlayerY += cosf(fPlayerA) * 5.0f * fElapsedTime;
                if (map[(int)fPlayerY * nMapWidth + (int)fPlayerX] == '#') {
                    fPlayerX -= sinf(fPlayerA) * 5.0f * fElapsedTime;
                    fPlayerY -= cosf(fPlayerA) * 5.0f * fElapsedTime;
                }
            }
            
            // Backward Movement
            if (key == 's') {
                fPlayerX -= sinf(fPlayerA) * 5.0f * fElapsedTime;
                fPlayerY -= cosf(fPlayerA) * 5.0f * fElapsedTime;
                if (map[(int)fPlayerY * nMapWidth + (int)fPlayerX] == '#') {
                    fPlayerX += sinf(fPlayerA) * 5.0f * fElapsedTime;
                    fPlayerY += cosf(fPlayerA) * 5.0f * fElapsedTime;
                }
            }
            
            // Strafe Left
            if (key == 'z') {
                fPlayerX -= cosf(fPlayerA) * 5.0f * fElapsedTime;
                fPlayerY += sinf(fPlayerA) * 5.0f * fElapsedTime;
                if (map[(int)fPlayerY * nMapWidth + (int)fPlayerX] == '#') {
                    fPlayerX += cosf(fPlayerA) * 5.0f * fElapsedTime;
                    fPlayerY -= sinf(fPlayerA) * 5.0f * fElapsedTime;
                }
            }
            
            // Strafe Right
            if (key == 'x') {
                fPlayerX += cosf(fPlayerA) * 5.0f * fElapsedTime;
                fPlayerY -= sinf(fPlayerA) * 5.0f * fElapsedTime;
                if (map[(int)fPlayerY * nMapWidth + (int)fPlayerX] == '#') {
                    fPlayerX -= cosf(fPlayerA) * 5.0f * fElapsedTime;
                    fPlayerY += sinf(fPlayerA) * 5.0f * fElapsedTime;
                }
            }
            
            // Quit Game
            if (key == 'q') break;
        }
        #endif

        /**
         * 2. Rendering Logic
         * We render the scene column by column using Raycasting
         */
        char screen[nScreenWidth * nScreenHeight + 1];
        screen[nScreenWidth * nScreenHeight] = '\0';

        for (int x = 0; x < nScreenWidth; x++) {
            // Calculate the angle of the ray for this specific screen column
            float fRayAngle = (fPlayerA - fFOV / 2.0f) + ((float)x / (float)nScreenWidth) * fFOV;

            float fDistanceToWall = 0.0f;
            bool bHitWall = false;
            bool bBoundary = false; // Flag to highlight cell boundaries (corners)

            float fEyeX = sinf(fRayAngle); // Unit vector direction of ray (X)
            float fEyeY = cosf(fRayAngle); // Unit vector direction of ray (Y)

            /**
             * DDA (Digital Differential Analyzer) Algorithm
             * Used to find the intersection of the ray with the grid walls efficiently.
             */
            float fRayStartX = fPlayerX;
            float fRayStartY = fPlayerY;

            float fRayDirX = fEyeX;
            float fRayDirY = fEyeY;

            // Prevent division by zero
            if (fRayDirX == 0) fRayDirX = 1e-30;
            if (fRayDirY == 0) fRayDirY = 1e-30;

            // Calculate how far the ray travels to cross one grid unit in X or Y
            float fRayUnitStepSizeX = sqrt(1 + (fRayDirY / fRayDirX) * (fRayDirY / fRayDirX));
            float fRayUnitStepSizeY = sqrt(1 + (fRayDirX / fRayDirY) * (fRayDirX / fRayDirY));

            int nMapCheckX = (int)fRayStartX;
            int nMapCheckY = (int)fRayStartY;

            float fRayLength1DX; // Cumulative distance to next X boundary
            float fRayLength1DY; // Cumulative distance to next Y boundary

            int nStepX; // Direction to step in X (+1 or -1)
            int nStepY; // Direction to step in Y (+1 or -1)

            // Initialize DDA starting conditions
            if (fRayDirX < 0) {
                nStepX = -1;
                fRayLength1DX = (fRayStartX - (float)nMapCheckX) * fRayUnitStepSizeX;
            } else {
                nStepX = 1;
                fRayLength1DX = ((float)nMapCheckX + 1.0f - fRayStartX) * fRayUnitStepSizeX;
            }

            if (fRayDirY < 0) {
                nStepY = -1;
                fRayLength1DY = (fRayStartY - (float)nMapCheckY) * fRayUnitStepSizeY;
            } else {
                nStepY = 1;
                fRayLength1DY = ((float)nMapCheckY + 1.0f - fRayStartY) * fRayUnitStepSizeY;
            }

            // Perform DDA - step through the grid until a wall is hit or depth is reached
            while (!bHitWall && fDistanceToWall < fDepth) {
                if (fRayLength1DX < fRayLength1DY) {
                    nMapCheckX += nStepX;
                    fDistanceToWall = fRayLength1DX;
                    fRayLength1DX += fRayUnitStepSizeX;
                } else {
                    nMapCheckY += nStepY;
                    fDistanceToWall = fRayLength1DY;
                    fRayLength1DY += fRayUnitStepSizeY;
                }

                // Check if current grid cell is a wall
                if (nMapCheckX >= 0 && nMapCheckX < nMapWidth && nMapCheckY >= 0 && nMapCheckY < nMapHeight) {
                    if (map[nMapCheckY * nMapWidth + nMapCheckX] == '#') {
                        bHitWall = true;
                    }
                } else {
                    // Ray is out of bounds
                    bHitWall = true;
                    fDistanceToWall = fDepth;
                }
            }

            /**
             * Boundary Detection
             * To make the 3D effect more readable, we highlight the edges of the blocks.
             */
            if (bHitWall) {
                float fBound = 0.01;
                std::vector<std::pair<float, float>> p;
                // Check the four corners of the hit block
                for (int tx = 0; tx < 2; tx++)
                    for (int ty = 0; ty < 2; ty++) {
                        float vy = (float)nMapCheckY + ty - fPlayerY;
                        float vx = (float)nMapCheckX + tx - fPlayerX;
                        float d = sqrt(vx * vx + vy * vy);
                        float dot = (fEyeX * vx / d) + (fEyeY * vy / d);
                        p.push_back(std::make_pair(d, dot));
                    }
                // Sort corners by distance to player
                sort(p.begin(), p.end(), [](const std::pair<float, float>& left, const std::pair<float, float>& right) {return left.first < right.first; });
                
                // If the ray angle is very close to the angle of a corner, mark as boundary
                if (acos(p[0].second) < fBound) bBoundary = true;
                if (acos(p[1].second) < fBound) bBoundary = true;
            }

            /**
             * Column Rendering
             * Calculate the height of the wall based on distance (perspective)
             */
            int nCeiling = (float)(nScreenHeight / 2.0) - nScreenHeight / ((float)fDistanceToWall);
            int nFloor = nScreenHeight - nCeiling;

            for (int y = 0; y < nScreenHeight; y++) {
                if (y < nCeiling) {
                    // Rendering Ceiling (Sky)
                    screen[y * nScreenWidth + x] = ' ';
                } else if (y >= nCeiling && y <= nFloor) {
                    // Rendering Wall with distance-based shading
                    char nShade = ' ';
                    if (fDistanceToWall <= fDepth / 4.0f)			nShade = '#'; // Very close
                    else if (fDistanceToWall < fDepth / 3.0f)		nShade = 'x';
                    else if (fDistanceToWall < fDepth / 2.0f)		nShade = '.';
                    else if (fDistanceToWall < fDepth)				nShade = '-';
                    else											nShade = ' '; // Too far

                    if (bBoundary) nShade = '|'; // Highlight corners
                    screen[y * nScreenWidth + x] = nShade;
                } else {
                    // Rendering Floor with distance-based shading
                    float b = 1.0f - (((float)y - nScreenHeight / 2.0f) / ((float)nScreenHeight / 2.0f));
                    if (b < 0.25)		screen[y * nScreenWidth + x] = '#';
                    else if (b < 0.5)	screen[y * nScreenWidth + x] = 'x';
                    else if (b < 0.75)	screen[y * nScreenWidth + x] = '.';
                    else if (b < 0.9)	screen[y * nScreenWidth + x] = '-';
                    else				screen[y * nScreenWidth + x] = ' ';
                }
            }
        }

        /**
         * 3. HUD and UI Elements
         */
        
        // Render Mini-Map in the top-left corner
        for (int nx = 0; nx < nMapWidth; nx++)
            for (int ny = 0; ny < nMapHeight; ny++)
            {
                screen[(ny + 1) * nScreenWidth + nx + 1] = map[ny * nMapWidth + nx];
            }
        // Mark Player position on the mini-map
        screen[((int)fPlayerY + 1) * nScreenWidth + (int)fPlayerX + 1] = 'P';

        // Render Weapon (ASCII Sprite) at the bottom center
        int nWeaponX = nScreenWidth / 2 - 5;
        int nWeaponY = nScreenHeight - 10;
        if (nWeaponY < 0) nWeaponY = 0; 
        const char* weapon[] = {
            "  /====\\  ",
            "  |    |  ",
            "  | [] |  ",
            "  |    |  ",
            "  |____|  ",
            " /      \\ ",
            "/        \\",
            "|        |",
            "|________|"
        };
        for (int i = 0; i < 9; i++) {
            for (int j = 0; j < 10; j++) {
                if (weapon[i][j] != ' ') {
                    screen[(nWeaponY + i) * nScreenWidth + nWeaponX + j] = weapon[i][j];
                }
            }
        }

        /**
         * 4. Display Output
         */
        printf("\x1b[H"); // ANSI Escape sequence to move cursor to (0,0)
        for (int i = 0; i < nScreenWidth * nScreenHeight; i++) {
            putchar(screen[i]);
            if ((i + 1) % nScreenWidth == 0) putchar('\n');
        }
        
        // Print Player Stats and Instructions below the frame
        printf("X=%3.2f, Y=%3.2f, A=%3.2f FPS=%3.2f\n", fPlayerX, fPlayerY, fPlayerA, 1.0f / fElapsedTime);
        printf("Controls: W/S - Move, A/D - Rotate, Z/X - Strafe, Q - Quit\n");
        printf("JUNIE DOOM - Raycasting Engine v1.0\n");
        
        // Frame rate limiter (approx 100 FPS max)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return 0;
}
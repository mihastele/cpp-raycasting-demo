### Junie Doom - Technical Guide

Welcome to the technical guide for the **Junie Doom Raycasting Engine**. This document provides an in-depth explanation of how the engine works, from the mathematical principles of raycasting to the final rendering pipeline.

---

#### 1. Introduction to Raycasting
Raycasting is a technique used to create a 3D perspective from a 2D map. It was famously used in games like *Wolfenstein 3D* and *Doom*. Unlike true 3D engines that render polygons, raycasting "casts" rays from the player's viewpoint to determine the distance to the nearest wall for every vertical column of the screen.

#### 2. The Game Map
The world is defined as a 2D grid of cells. 
- `#` represents a wall.
- `.` represents empty space.
In the code, this map is stored as a flat string for efficiency and accessed via `(y * width + x)` coordinates.

#### 3. Core Logic: The DDA Algorithm
The heart of the engine is the **DDA (Digital Differential Analyzer)** algorithm.
- **Problem**: How do we efficiently find which grid cell a ray hits without checking every single pixel?
- **Solution**: DDA "jumps" from one grid boundary to the next (either X or Y) based on the ray's slope.
- **Implementation**:
  - We calculate `fRayUnitStepSizeX/Y`, which is the distance the ray must travel to move 1 unit in X or Y.
  - We maintain `fRayLength1DX/Y`, the cumulative distance to the next boundary.
  - In each step, we move the ray in the direction of the *shortest* cumulative distance until we hit a wall marked `#`.

#### 4. Perspective and Rendering
Once we have the distance to a wall (`fDistanceToWall`), we can calculate how tall that wall should appear on the screen:
- **Perspective**: `WallHeight = ScreenHeight / Distance`. The further away a wall is, the smaller it appears.
- **Column Rendering**: For each column of the screen:
  1. Calculate the `nCeiling` and `nFloor` boundaries.
  2. Draw the ceiling (empty space).
  3. Draw the wall (shaded based on distance).
  4. Draw the floor (shaded based on distance).

#### 5. Shading and Visual Effects
To add depth and clarity, the engine uses several techniques:
- **Distance Shading**: Characters are chosen based on distance (`#`, `x`, `.`, `-`) to simulate light fall-off.
- **Boundary Detection**: To prevent walls from looking like a flat blob, the engine detects when a ray is close to a cell's corner and draws a vertical line (`|`). This makes individual blocks clearly visible.
- **Floor Gradient**: The floor uses a calculation based on the Y-coordinate to create a pseudo-shading effect, making the ground near the player appear darker or more detailed.

#### 6. Input Handling
The engine uses a non-blocking input system (on Linux via `termios.h` and `fcntl.h`):
- **Movement**: Scaled by `fElapsedTime` to ensure the player moves at the same speed regardless of the frame rate.
- **Collision Detection**: Before moving the player, the engine checks if the target coordinates in the map are a wall. If so, the movement is blocked.

#### 7. Controls Summary
- **W / S**: Move Forward / Backward
- **A / D**: Rotate Left / Right
- **Z / X**: Strafe Left / Right
- **Q**: Quit Game

---
*Developed by Junie for the Sleek Raycasting Engine Project.*

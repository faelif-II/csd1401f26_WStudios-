#pragma once
#include "cprocessing.h"
#include <math.h>
#include <list>

// Variable declaration
// Cube coordinates
typedef struct Hex {
	int q, r, s;
};

typedef struct FractionalHex {
	float q, r, s;
};

const Hex hexDirections[6] = {
	{1, 0, -1}, {1, -1, 0}, {0, -1, 1},
	{-1, 0, 1}, {-1, 1, 0}, {0, 1, -1}
};

// Layout
typedef struct Orientation {
	const double f0, f1, f2, f3;
	const double b0, b1, b2, b3;
	const double start_angle;
};

// Define Hexagon Orientation
const Orientation Layout_Pointy = {
	sqrt(3.0), sqrt(3.0) / 2.0, 0.0, 3.0 / 2.0,
	sqrt(3.0) / 3.0, -1.0 / 3.0, 0.0, 2.0 / 3.0,
	0.5
};

const Orientation Layout_Flat = {
	3.0 / 2.0, 0.0, sqrt(3.0) / 2.0, sqrt(3.0),
	2.0 / 3.0, 0.0, -1.0 / 3.0, sqrt(3.0) / 3.0,
	0.0
};

typedef struct Layout {
	Orientation orientation;
	CP_Vector size;
	CP_Vector origin;
	int isIsometric;
};

int Hex_IsEqual(Hex a, Hex b);
Hex Hex_Add(Hex a, Hex b);
Hex Hex_Subtract(Hex a, Hex b);
int Hex_Length(Hex hex);
int Hex_Distance(Hex a, Hex b);
Hex Hex_Direction(int direction /* Between 0 to 5 */);
Hex Hex_Neighbour(Hex hex, int direction);
CP_Vector Hex_To_Pixel(Layout layout, Hex hex);
CP_Vector Hex_Corner_Offset(Layout layout, int corner);
FractionalHex Pixel_To_Hex_Fractional(Layout layout, CP_Vector p);
Hex Hex_Round(FractionalHex h);
Hex Pixel_To_Hex(Layout layout, CP_Vector point);

std::list<Hex> Hex_RectangleMap(int orientation /* 0 for flat or 1 for pointy*/, int height, int width);
std::list<Hex> Hex_HexagonMap(int radius);

void Draw_Hexagon(Layout layout, Hex hex, int isFill = 0, CP_Color color = CP_Color_Create(128, 128, 128, 255));
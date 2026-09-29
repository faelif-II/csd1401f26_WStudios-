#include "cprocessing.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "hexagons.h"

#include <list>

#define PI 3.14159265358979323846

double deg30 = PI / 180 * 30;

CP_Vector Point_To_Isometric(CP_Vector point)
{
	return CP_Vector_Set((point.x - point.y) * cos(deg30), (point.x + point.y) * sin(deg30));
}

CP_Vector Isometric_To_Point(CP_Vector isoPoint)
{
	return CP_Vector_Set(0.5 * ((isoPoint.x / cos(deg30)) + (isoPoint.y / sin(deg30))),
						 0.5 * ((isoPoint.y / sin(deg30)) - (isoPoint.x / cos(deg30))));
}

// Defining all utils functions for Hexagons
// ===========================================================
// Equality
int Hex_IsEqual(Hex a, Hex b)
{
	return a.q == b.q && a.r == b.r && a.s == b.s;
}

// Arithmetic
Hex Hex_Add(Hex a, Hex b)
{
	Hex value = { a.q + b.q, a.r + b.r, a.s + b.s };
	return value;
}

Hex Hex_Subtract(Hex a, Hex b)
{
	Hex value = { a.q - b.q, a.r - b.r, a.s - b.s };
	return value;
}

// Distance
int Hex_Length(Hex hex)
{
	return ((abs(hex.q) + abs(hex.r) + abs(hex.s)) / 2);
}

int Hex_Distance(Hex a, Hex b)
{
	return Hex_Length(Hex_Subtract(a, b));
}

// Neighbours

Hex Hex_Direction(int direction /* Between 0 to 5 */)
{
	assert(direction >= 0 && direction <= 5);
	return hexDirections[direction];
}

Hex Hex_Neighbour(Hex hex, int direction) 
{
	return Hex_Add(hex, Hex_Direction(direction));
}


// ==============================================================================

 
// Translate Unit Space to Screen Space
CP_Vector Hex_To_Pixel(Layout layout, Hex hex)
{
	Orientation orient = layout.orientation;
	float x = (orient.f0 * hex.q + orient.f1 * hex.r) * layout.size.x;
	float y = (orient.f2 * hex.q + orient.f3 * hex.r) * layout.size.y;
	
	return CP_Vector_Set(x + layout.origin.x, y + layout.origin.y);
}

CP_Vector Hex_Corner_Offset(Layout layout, int corner)
{
	CP_Vector size = layout.size;
	double angle = 2.0 * PI * (layout.orientation.start_angle + corner) / 6.0;

	return CP_Vector_Set(size.x * cos(angle), size.y * sin(angle));
}

// Reverse function from Pixel To Hex
FractionalHex Pixel_To_Hex_Fractional(Layout layout, CP_Vector p)
{
	Orientation orient = layout.orientation;
	CP_Vector point = CP_Vector_Set((p.x - layout.origin.x) / layout.size.x,
									(p.y - layout.origin.y) / layout.size.y);
	float q = orient.b0 * point.x + orient.b1 * point.y;
	float r = orient.b2 * point.x + orient.b3 * point.y;

	return { q, r,  - q - r };
}

// Round the FractionalHex to an int
Hex Hex_Round(FractionalHex h)
{
	int q = int(round(h.q));
	int r = int(round(h.r));
	int s = int(round(h.s));

	float q_diff = abs(q - h.q);
	float r_diff = abs(r - h.r);
	float s_diff = abs(s - h.s);
	if (q_diff > r_diff && q_diff > s_diff) {
		q = -r - s;
	}
	else if (r_diff > s_diff) {
		r = -q - s;
	}
	else {
		s = -q - r;
	}

	return { q, r, s };
}

Hex Pixel_To_Hex(Layout layout, CP_Vector point)
{
	CP_Vector isoPoint = Isometric_To_Point(point);
	CP_Vector isoOrigin = CP_Vector_Subtract(layout.origin, Isometric_To_Point(layout.origin));

	return Hex_Round(Pixel_To_Hex_Fractional(layout, layout.isIsometric ? CP_Vector_Add(isoPoint, isoOrigin) : point));
}

// Create Grids =================================================================
std::list<Hex> Hex_RectangleMap(int orientation, int height, int width)
{
	std::list<Hex> HexMap;
	int bottom = height / 2 ;
	int top = -(height - bottom);
	int right = width / 2;
	int left = -(width - right);

	if (orientation)
	{
		for (int r = top; r < bottom; r++)// pointy top
		{
			int r_offset = floor(r / 2.0);
			for (int q = left - r_offset; q < right - r_offset; q++)
			{
				HexMap.emplace_back(q, r, -q - r);
			}
		}
	}
	else
	{
		for (int q = left; q < right; q++) { // flat top

			int q_offset = floor(q / 2.0); // or q>>1
			for (int r = top - q_offset; r < bottom - q_offset; r++)
			{
				HexMap.emplace_back(q, r, -q - r);
			}
		}
	}

	return HexMap;
}

std::list<Hex> Hex_HexagonMap(int radius)
{
	std::list<Hex> HexMap;

	for (int q = -radius; q <= radius; q++) 
	{
		int r1 = max(-radius, -q - radius);
		int r2 = min(radius, -q + radius);
		for (int r = r1; r <= r2; r++) 
		{
			HexMap.emplace_back(q, r, -q - r);
		}
	}

	return HexMap;
}
// =============================================================================



void Draw_Hexagon(Layout layout, Hex hex, int isFill, CP_Color color)
{
	isFill ? CP_Settings_Fill(color) : CP_Settings_NoFill();

	CP_Vector center = Hex_To_Pixel(layout, hex);
	CP_Vector origin = Point_To_Isometric(layout.origin);
	origin = CP_Vector_Subtract(layout.origin, origin);

	CP_Graphics_BeginShape();

	for (int i = 0; i <= 6; i++)
	{
		CP_Vector offset = Hex_Corner_Offset(layout, i);
		CP_Vector point = CP_Vector_Set(center.x + offset.x, center.y + offset.y);
		point = layout.isIsometric ? CP_Vector_Add(Point_To_Isometric(point),origin) : point;
		CP_Graphics_AddVertex(point.x, point.y);
	}

	CP_Graphics_EndShape();
}

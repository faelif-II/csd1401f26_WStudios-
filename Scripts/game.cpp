#include "cprocessing.h"
#include "hexagons.h"
#include <stdio.h>

// Might be illegal idc
#include <list>

Layout gameMapLayout = {
	Layout_Flat,
	CP_Vector_Set(50.0,50.0), // Set Size
	CP_Vector_Set(0.0,0.0), // Set Origin
	1 /* Set Isometric */
};

CP_Vector screenSize;
std::list<Hex> Map;


void Game_Init(void)
{
	screenSize = CP_Vector_Set(CP_System_GetWindowWidth(), CP_System_GetWindowHeight());
	gameMapLayout.origin = CP_Vector_Set(screenSize.x / 2.0, screenSize.y / 2.0);

	//Map = Hex_RectangleMap(0, 5, 7);
	Map = Hex_HexagonMap(8);
}

void Game_Update(void)
{
	CP_Graphics_ClearBackground(CP_Color_Create(255, 255, 255, 255));

	for (Hex hex : Map)
	{
		if (Hex_IsEqual(Pixel_To_Hex(gameMapLayout, CP_Vector_Set(CP_Input_GetMouseX(), CP_Input_GetMouseY())), hex))
		{
			Draw_Hexagon(gameMapLayout, hex, CP_Color_Create(50, 20, 20, 255));
		}
		else
		{
			Draw_Hexagon(gameMapLayout, hex, CP_Color_Create(200, 20, 20, 255));
		}
		
	}
}

void Game_End(void)
{

}
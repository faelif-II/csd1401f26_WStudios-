#include <stdio.h>
#include <math.h>
#include "cprocessing.h"
#include "cardlogic.h"

CP_Image draw_rook = NULL;
CP_Vector userhand;
int width = CP_System_GetWindowWidth();
int height = CP_System_GetWindowHeight();

void card_logic_init(void)
{
	draw_rook = CP_Image_Load("./Assets/Cards/rook.png");
	userhand = CP_Vector_Set(width / 2, height);
	CP_Settings_RectMode(CP_POSITION_CENTER);
}

void card_logic_update(void)
{
	CP_Image_Draw(draw_rook, width / 2, height / 2, width / 2, width / 2, 255);
}

void card_logic_exit(void)
{
	CP_Image_Free(draw_rook);
}
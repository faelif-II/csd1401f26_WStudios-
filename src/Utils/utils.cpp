#include "cprocessing.h"
#include "utils.h"
#include <stdio.h>

float frameTimeElapsed = 0;

int settings_is_mouse_over(float mouse_x, float mouse_y, button button)
{
    float half_w = button.width / 2.0f;
    float half_h = button.height / 2.0f;
    return (mouse_x >= button.x - half_w && mouse_x <= button.x + half_w && mouse_y >= button.y - half_h && mouse_y <= button.y + half_h);
}

int IsMouseOverButton(float mouseX, float mouseY, button btn)
{
    float halfW = btn.width / 2.0f;
    float halfH = btn.height / 2.0f;
    return (mouseX >= btn.x - halfW && mouseX <= btn.x + halfW && mouseY >= btn.y - halfH && mouseY <= btn.y + halfH);
}

int DrawButton(float mouseX, float mouseY, button btn)
{
	int isMouseOver = IsMouseOverButton(mouseX, mouseY, btn);
	isMouseOver ? CP_Settings_Fill(btn.hoverColor) : CP_Settings_Fill(btn.baseColor);
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Graphics_DrawRect(btn.x, btn.y, btn.width, btn.height);

	CP_Settings_TextSize(btn.height - 10.0f);
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
	CP_Font_DrawText(btn.label, btn.x, btn.y);

	return (CP_Input_MouseReleased(MOUSE_BUTTON_1) && isMouseOver) ? 1 : 0;
}

void DrawHeart(float size, float posX, float posY)
{
	CP_Graphics_BeginShape();
	CP_Graphics_AddVertex((0 * size) + posX, (0 * size) + posY);
	CP_Graphics_AddVertex((-1 * size) + posX, (-1 * size) + posY);
	CP_Graphics_AddVertex((-2 * size) + posX, (-2 * size) + posY);
	CP_Graphics_AddVertex((-3 * size) + posX, (-3 * size) + posY);
	CP_Graphics_AddVertex((-3 * size) + posX, (-4 * size) + posY);
	CP_Graphics_AddVertex((-2 * size) + posX, (-5 * size) + posY);
	CP_Graphics_AddVertex((-1 * size) + posX, (-5 * size) + posY);
	CP_Graphics_AddVertex((0 * size) + posX, (-4 * size) + posY);
	CP_Graphics_AddVertex((1 * size) + posX, (-5 * size) + posY);
	CP_Graphics_AddVertex((2 * size) + posX, (-5 * size) + posY);
	CP_Graphics_AddVertex((3 * size) + posX, (-4 * size) + posY);
	CP_Graphics_AddVertex((3 * size) + posX, (-3 * size) + posY);
	CP_Graphics_AddVertex((2 * size) + posX, (-2 * size) + posY);
	CP_Graphics_AddVertex((1 * size) + posX, (-1 * size) + posY);
	CP_Graphics_AddVertex((0 * size) + posX, (0 * size) + posY);
	CP_Graphics_EndShape();
}

void DrawHealth(int health, int posX, int posY)
{
	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	for (int i = 0; i < 3; i++)
	{
		i < health ? CP_Settings_Fill(CP_Color_Create(255, 0, 0, 255)) : CP_Settings_NoFill();
		DrawHeart(15.0f, posX + (i * 100.0f), posY);
	}
}



void basicFrameRateCounter()
{
	if (frameTimeElapsed <= 1)
	{
		frameTimeElapsed += CP_System_GetDt();
	}
	else
	{
		char buffer[256] = { 0 };
		float currentFrameRate = CP_System_GetFrameRate();
		sprintf_s(buffer, 256, "%.1f FPS", currentFrameRate);
		CP_System_SetWindowTitle(buffer);
		frameTimeElapsed = 0;
	}
}

int hand_hover(float hand_x, float hand_y, float hand_w, float hand_h, float mouse_x, float mouse_y)
{
	if ((mouse_x >= hand_x - hand_w / 2.0f) && (mouse_x <= hand_x + hand_w / 2.0f) && (mouse_y >= hand_y - hand_h / 2.0f)) {
		return 1;
	}
	return 0;
}

int card_selection(float card_x, float card_y, float card_w, float card_h, float mouse_x, float mouse_y)
{
	if ((mouse_x >= card_x - card_w / 2.0f) && (mouse_x <= card_x + card_w / 2.0f) && (mouse_y >= card_y - card_h / 2.0f) && (mouse_y <= card_y + card_h / 2.0f)) {
		return 1;
	}
	return 0;
}
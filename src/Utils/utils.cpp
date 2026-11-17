#include "cprocessing.h"
#include "../VFX/vfx.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

float frameTimeElapsed = 0;


const char* bgHealRBorderPath = "Assets/Background/Background_Health_Border.png";
const char* bgHealRFillPath = "Assets/Background/Background_Health_Fill.png";
const char* bgHealLBorderPath = "Assets/Background/Background_Health_LBorder.png";
const char* bgHealLFillPath = "Assets/Background/Background_Health_LFill.png";

CP_Image bgHealRBorder;
CP_Image bgHealRFill;
CP_Image bgHealLBorder;
CP_Image bgHealLFill;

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

void initUtilsBackground(int isSecondPlayerExist = 0)
{
	bgHealRBorder = CP_Image_Load(bgHealRBorderPath);
	bgHealRFill = CP_Image_Load(bgHealRFillPath);

	if (!isSecondPlayerExist) return;

	bgHealLBorder = CP_Image_Load(bgHealLBorderPath);
	bgHealLFill = CP_Image_Load(bgHealLFillPath);

}

void UnloadUtilsBackground(int isSecondPlayerExist = 0)
{
	CP_Image_Free(bgHealRBorder);
	CP_Image_Free(bgHealRFill);

	if (!isSecondPlayerExist) return;

	CP_Image_Free(bgHealLBorder);
	CP_Image_Free(bgHealLFill);

}

int hasUpdatedBefore = 3; // Number depending on what state of health

void ResetHealth()
{
	hasUpdatedBefore = 3;
}

void DrawHealth(int health, int posX, int posY, int isSecondPlayer = 0)
{
	//CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	//for (int i = 0; i < 3; i++)
	//{
	//	i < health ? CP_Settings_Fill(CP_Color_Create(255, 0, 0, 255)) : CP_Settings_NoFill();
	//	DrawHeart(15.0f, posX + (i * 100.0f), posY);
	//}

	int width = CP_Image_GetWidth(bgHealRFill);
	int height = CP_Image_GetHeight(bgHealRFill);
	int arraySize = width * height;

	int jump = 3; // Change angle offset of delete line
	int offsetfromRight = 0;
	static float timer = 0;
	
	const float maxTimer = 3.0f;

	// Manually set offset cus I messed up making the assets
	switch (health)
	{
		case 3:
			break;
		case 2:
			offsetfromRight = (width / 3) - 40;
			if (timer <= 0 && hasUpdatedBefore == 3)
			{
				timer = maxTimer;
				hasUpdatedBefore = 2;
			}
			break;
		case 1:
			offsetfromRight = (width / 3) + 41;
			if (timer <= 0 && hasUpdatedBefore == 2) 
			{
				timer = maxTimer;
				hasUpdatedBefore = 1;
			}
			break;
		case 0:
			offsetfromRight = width / 3 * 2;
			if (timer <= 0 && hasUpdatedBefore == 1)
			{
				timer = maxTimer;
				hasUpdatedBefore = 0;
			}
	}


	float time = 0;
	float offsetX = 0;
	float offsetY = 0;
	if (timer > 0)
	{
		time = CP_System_GetSeconds();
		offsetX = CP_Math_LerpFloat((timer / maxTimer) * -10,
			(timer / maxTimer) * 10,
			fabsf(sinf(time * CP_Random_RangeFloat(0, timer))));
		offsetY = CP_Math_LerpFloat((timer / maxTimer) * -10,
			(timer / maxTimer) * 10,
			fabsf(cosf(time * CP_Random_RangeFloat(0, timer))));
	}

	CP_Color* colorArray = (CP_Color*)malloc(arraySize * sizeof(CP_Color));
	
	if (!isSecondPlayer)
	{
		CP_Image_GetPixelData(bgHealRFill, colorArray);
		
		for (int i = 1, count = 0, step = 1; i * width < arraySize; i++, count++)
		{
			if (count >= jump)
			{
				step++;
				count = 0;
			}

			for (int j = 1; j < step + offsetfromRight; j++)
			{
				if (colorArray[i * width - j].a > 10 && timer > 0)
				{
					if (j > CP_Math_LerpInt(0, step + offsetfromRight,1 - (timer / maxTimer)))
					{
						colorArray[i * width - j] = CP_Color_Create(255, 255, 255, 255);
					}
					else
					{
						colorArray[i * width - j] = CP_Color_Create(0, 0, 0, 0);
					}
					
				}
				else
				{
					colorArray[i * width - j] = CP_Color_Create(0, 0, 0, 0);
				}
				
			}
			
		}

		CP_Image_UpdatePixelData(bgHealRFill, colorArray);

		if (health < 2)
		{
			Draw_Glow(posX + offsetX, posY + offsetY, BG_UTILS_HLTH_WIDTH + BG_PADDING, BG_UTILS_HLTH_HEIGHT, 8.0f, RED);
		}

		CP_Image_Draw(bgHealRFill, posX + offsetX, posY + offsetY, BG_UTILS_HLTH_WIDTH, BG_UTILS_HLTH_HEIGHT, 255);
		CP_Image_Draw(bgHealRBorder, posX + offsetX, posY + offsetY, BG_UTILS_HLTH_WIDTH, BG_UTILS_HLTH_HEIGHT, 255);
		CP_Settings_Fill(CP_Color_Create(179, 127, 123, 255));
		CP_Settings_TextSize(80.0f);
		CP_Font_DrawText("BLACK", posX - 110.0f, posY + 110.0f);
	}
	else
	{
		CP_Image_GetPixelData(bgHealLFill, colorArray);

		for (int i = 1, count = 0, step = 1; i * width < arraySize; i++, count++)
		{
			if (count >= jump)
			{
				step++;
				count = 0;
			}

			for (int j = 1; (j < step + offsetfromRight) && (i * width + j < arraySize); j++)
			{
				if (colorArray[i * width + j].a > 10 && timer > 0)
				{
					if (j > CP_Math_LerpInt(0, step + offsetfromRight,1 - (timer / maxTimer)))
					{
						colorArray[i * width + j] = CP_Color_Create(255, 255, 255, 255);
					}
					else
					{
						colorArray[i * width + j] = CP_Color_Create(0, 0, 0, 0);
					}

				}
				else
				{
					colorArray[i * width + j] = CP_Color_Create(0, 0, 0, 0);
				}
				//colorArray[i * width + j] = CP_Color_Create(0, 0, 0, 0);
			}

		}

		CP_Image_UpdatePixelData(bgHealLFill, colorArray);


		if (health < 2)
		{
			Draw_Glow(posX + offsetX, posY + offsetY, BG_UTILS_HLTH_WIDTH + BG_PADDING, BG_UTILS_HLTH_HEIGHT, 8.0f, RED);
		}

		CP_Image_Draw(bgHealLFill, posX + offsetX, posY + offsetY, BG_UTILS_HLTH_WIDTH, CP_Image_GetHeight(bgHealLFill), 255);
		CP_Image_Draw(bgHealLBorder, posX + offsetX, posY + offsetY, BG_UTILS_HLTH_WIDTH, CP_Image_GetHeight(bgHealLBorder), 255);
		CP_Settings_Fill(CP_Color_Create(179, 127, 123, 255));
		CP_Settings_TextSize(80.0f);
		CP_Font_DrawText("WHITE", posX + 110.0f, posY + 110.0f);
	}

	if (timer > 0)
	{
		timer -= CP_System_GetDt();
	}
	
	free(colorArray);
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


// Avoids stretching sides
// REVERSE SCALING (AKA MAKING SMALLER NOT IMPLEMENTED)
void CP_Image_Draw_ScaledBy9Slice(CP_Image img, float posX, float posY, float width, float height, float opacity)
{
	float orgWidth = CP_Image_GetWidth(img);
	float orgHeight = CP_Image_GetHeight(img);

	float orgWidthSlice = orgWidth / 3.0f;			// GRID AS FOLLOWS:
	float orgHeightSlice = orgHeight / 3.0f;		//	A1	A2	A3
													//	B1	B2	B3
	float newWidthSlice = width / 3.0f;				//	C1	C2	C3
	float newHeightSlice = height / 3.0f;			

	// Draw corners (NOT SCALED)
	CP_Image_DrawSubImage(img, posX - newWidthSlice, posY - newHeightSlice, orgWidthSlice, orgHeightSlice, 0, 0, orgWidthSlice, orgHeightSlice, opacity); // A1
	CP_Image_DrawSubImage(img, posX + newWidthSlice, posY - newHeightSlice, orgWidthSlice, orgHeightSlice, orgWidthSlice * 2.0f, 0, orgWidthSlice * 3.0f, orgHeightSlice, opacity); // A3
	CP_Image_DrawSubImage(img, posX - newWidthSlice, posY + newHeightSlice, orgWidthSlice, orgHeightSlice, 0, orgHeightSlice * 2.0f, orgWidthSlice, orgHeightSlice * 3.0f, opacity); // C1
	CP_Image_DrawSubImage(img, posX + newWidthSlice, posY + newHeightSlice, orgWidthSlice, orgHeightSlice, orgWidthSlice * 2.0f, orgHeightSlice * 2.0f, orgWidthSlice * 3.0f, orgHeightSlice * 3.0f, opacity); // C3

	// Draw sides (SCALED)
	CP_Image_DrawSubImage(img, posX, posY - newHeightSlice, width - (orgWidthSlice * 2), orgHeightSlice, orgWidthSlice, 0, orgWidthSlice * 2.0f, orgHeightSlice, opacity); // A2
	CP_Image_DrawSubImage(img, posX - newWidthSlice, posY, orgWidthSlice, height - (orgHeightSlice * 2), 0, orgHeightSlice, orgWidthSlice, orgHeightSlice * 2.0f, opacity); // B1
	CP_Image_DrawSubImage(img, posX + newWidthSlice, posY, orgWidthSlice, height - (orgHeightSlice * 2), orgWidthSlice * 2.0f, orgHeightSlice, orgWidthSlice * 3.0f, orgHeightSlice * 2.0f, opacity); // B3
	CP_Image_DrawSubImage(img, posX, posY + newHeightSlice, width - (orgWidthSlice * 2), orgHeightSlice, orgWidthSlice, orgHeightSlice * 2.0f, orgWidthSlice * 2.0f, orgHeightSlice * 3.0f, opacity); // C2

	// Draw Center (SCALED)
	CP_Image_DrawSubImage(img, posX, posY, width - (orgWidthSlice * 2), height - (orgHeightSlice * 2), orgWidthSlice, orgHeightSlice, orgWidthSlice * 2.0f, orgHeightSlice * 2.0f, opacity); // B2
}
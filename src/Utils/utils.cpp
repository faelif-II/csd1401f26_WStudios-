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
//CP_Image bgHealRFillOG;
//CP_Image bgHealLFillOG;

CP_Color* colorArrayLOG;
CP_Color* colorArrayROG;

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

	//bgHealRFillOG = CP_Image_Load(bgHealRFillPath);
	//bgHealLFillOG = CP_Image_Load(bgHealLFillPath);

	colorArrayROG = (CP_Color*)malloc(CP_Image_GetWidth(bgHealRFill) * CP_Image_GetHeight(bgHealRFill) * sizeof(CP_Color));
	colorArrayLOG = (CP_Color*)malloc(CP_Image_GetWidth(bgHealLFill) * CP_Image_GetHeight(bgHealLFill) * sizeof(CP_Color));

	CP_Image_GetPixelData(bgHealRFill, colorArrayROG);
	CP_Image_GetPixelData(bgHealLFill, colorArrayLOG);

}

void UnloadUtilsBackground(int isSecondPlayerExist = 0)
{
	CP_Image_Free(bgHealRBorder);
	CP_Image_Free(bgHealRFill);

	if (!isSecondPlayerExist) return;

	CP_Image_Free(bgHealLBorder);
	CP_Image_Free(bgHealLFill);

	//CP_Image_Free(bgHealRFillOG);
	//CP_Image_Free(bgHealLFillOG);

	free(colorArrayROG);
	free(colorArrayLOG);
}

//int hasUpdatedBefore = 3; // Number depending on what state of health
//
//void ResetHealth()
//{
//	hasUpdatedBefore = 3;
//}

int offsetHelper(int state, int width)
{
	switch (state)
	{
	case 3:
		break;
	case 2:
		return (width / 3) - 40;
		break;
	case 1:
		return (width / 3) + 41;
		break;
	case 0:
		return width / 3 * 2;
	default:
		break;
	}
}

void DrawHealth(int health, int posX, int posY, int isSecondPlayer = 0)
{
	//CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	//for (int i = 0; i < 3; i++)
	//{
	//	i < health ? CP_Settings_Fill(CP_Color_Create(255, 0, 0, 255)) : CP_Settings_NoFill();
	//	DrawHeart(15.0f, posX + (i * 100.0f), posY);
	//}

	int width = CP_Image_GetWidth(!isSecondPlayer ? bgHealRFill : bgHealLFill);
	int height = CP_Image_GetHeight(!isSecondPlayer ? bgHealRFill : bgHealLFill);
	int arraySize = width * height;

	int jump = 3; // Change angle offset of delete line
	int offsetfromRight = 0;
	int offsetFromRightPrevState = 0;

	static float timer = 0;
	static float timerSecond = 0;
	static int state = 0;
	static int previousState = 0;
	static int stateSecondPlayer = 0;
	static int previousStateSecondPlayer = 0;
	
	const float maxTimer = 1.0f;

	CP_Image_UpdatePixelData(!isSecondPlayer ? bgHealRFill : bgHealLFill, !isSecondPlayer ? colorArrayROG : colorArrayLOG);

	// Manually set offset cus I messed up making the assets
	//switch (state)
	//{
	//	case 3:
	//		break;
	//	case 2:
	//		offsetfromRight = (width / 3) - 40;
	//		break;
	//	case 1:
	//		offsetfromRight = (width / 3) + 41;
	//		break;
	//	case 0:
	//		offsetfromRight = width / 3 * 2;
	//	default:
	//		break;
	//}

	//switch (previousState)
	//{
	//case 3:
	//	break;
	//case 2:
	//	offsetFromRightPrevState = (width / 3) - 40;
	//	break;
	//case 1:
	//	offsetFromRightPrevState = (width / 3) + 41;
	//	break;
	//case 0:
	//	offsetFromRightPrevState = width / 3 * 2;
	//default:
	//	break;
	//}

	//float time = 0;
	//float offsetX = 0;
	//float offsetY = 0;

	//// Shaking
	//if (timer > 0)
	//{
	//	time = CP_System_GetSeconds();
	//	offsetX = CP_Math_LerpFloat((timer / maxTimer) * -10,
	//		(timer / maxTimer) * 10,
	//		fabsf(sinf(time * CP_Random_RangeFloat(0, timer))));
	//	offsetY = CP_Math_LerpFloat((timer / maxTimer) * -10,
	//		(timer / maxTimer) * 10,
	//		fabsf(cosf(time * CP_Random_RangeFloat(0, timer))));
	//}

	CP_Color* colorArray = (CP_Color*)malloc(arraySize * sizeof(CP_Color));
	
	if (!isSecondPlayer)
	{
		if (state != health && timer <= 0)
		{
			timer = maxTimer;
			previousState = state;
			state = health;
		}

		offsetfromRight = offsetHelper(state, width);
		offsetFromRightPrevState = offsetHelper(previousState, width);

		CP_Image_GetPixelData(bgHealRFill, colorArray);
		
		for (int i = 1, count = 0, step = 1; i * width < arraySize; i++, count++)
		{
			if (count >= jump)
			{
				step++;
				count = 0;
			}

			for (int j = 1; state < previousState ? j < step + offsetfromRight : j < step + offsetFromRightPrevState; j++)
			{
				if (colorArray[i * width - j].a > 10 && timer > 0)
				{
					if (j > CP_Math_LerpInt(step + offsetFromRightPrevState, step + offsetfromRight,1 - (timer / maxTimer)))
					{
						colorArray[i * width - j] = CP_Color_Create(255, 255, 255, 255);
					}
					else
					{
						colorArray[i * width - j] = CP_Color_Create(0, 0, 0, 0);
					}
					
				}
				else if (j < step + offsetfromRight)
				{
					colorArray[i * width - j] = CP_Color_Create(0, 0, 0, 0);
				}
				
			}
			
		}

		CP_Image_UpdatePixelData(bgHealRFill, colorArray);

		//if (health < 2)
		//{
		//	Draw_Glow(posX + offsetX, posY + offsetY, BG_UTILS_HLTH_WIDTH + BG_PADDING, BG_UTILS_HLTH_HEIGHT, 8.0f, RED);
		//}

		CP_Image_Draw(bgHealRFill, posX, posY, BG_UTILS_HLTH_WIDTH, BG_UTILS_HLTH_HEIGHT, 255);
		CP_Image_Draw(bgHealRBorder, posX, posY, BG_UTILS_HLTH_WIDTH, BG_UTILS_HLTH_HEIGHT, 255);
		CP_Settings_Fill(CP_Color_Create(179, 127, 123, 255));
		CP_Settings_TextSize(80.0f);
		CP_Font_DrawText("BLACK", posX - 110.0f, posY + 110.0f);
	}
	else
	{
		if (stateSecondPlayer != health && timerSecond <= 0)
		{
			timerSecond = maxTimer;
			previousStateSecondPlayer = stateSecondPlayer;
			stateSecondPlayer = health;
		}

		offsetfromRight = offsetHelper(stateSecondPlayer, width);
		offsetFromRightPrevState = offsetHelper(previousStateSecondPlayer, width);

		CP_Image_GetPixelData(bgHealLFill, colorArray);

		for (int i = 1, count = 0, step = 1; i * width < arraySize; i++, count++)
		{
			if (count >= jump)
			{
				step++;
				count = 0;
			}

			for (int j = 1; (stateSecondPlayer < previousStateSecondPlayer ? (j < step + offsetfromRight) : (j < step + offsetFromRightPrevState)) && (i * width + j < arraySize); j++)
			{
				if (colorArray[i * width + j].a > 10 && timerSecond > 0)
				{
					if (j > CP_Math_LerpInt(step + offsetFromRightPrevState, step + offsetfromRight,1 - (timerSecond / maxTimer)))
					{
						colorArray[i * width + j] = CP_Color_Create(255, 255, 255, 255);
					}
					else
					{
						colorArray[i * width + j] = CP_Color_Create(0, 0, 0, 0);
					}

				}
				else if (j < step + offsetfromRight)
				{
					colorArray[i * width + j] = CP_Color_Create(0, 0, 0, 0);
				}
				//colorArray[i * width + j] = CP_Color_Create(0, 0, 0, 0);
			}

		}

		CP_Image_UpdatePixelData(bgHealLFill, colorArray);


		//if (health < 2)
		//{a
		//	Draw_Glow(posX + offsetX, posY + offsetY, BG_UTILS_HLTH_WIDTH + BG_PADDING, BG_UTILS_HLTH_HEIGHT, 8.0f, RED);
		//}

		CP_Image_Draw(bgHealLFill, posX, posY, BG_UTILS_HLTH_WIDTH, CP_Image_GetHeight(bgHealLFill), 255);
		CP_Image_Draw(bgHealLBorder, posX, posY, BG_UTILS_HLTH_WIDTH, CP_Image_GetHeight(bgHealLBorder), 255);
		CP_Settings_Fill(CP_Color_Create(179, 127, 123, 255));
		CP_Settings_TextSize(80.0f);
		CP_Font_DrawText("WHITE", posX + 110.0f, posY + 110.0f);
	}

	if (timer > 0)
	{
		timer -= CP_System_GetDt();
	}

	if (timerSecond > 0)
	{
		timerSecond -= CP_System_GetDt();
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

void DrawTimer(float posX, float posY, float textSize, int timeInSeconds)
{
	int minutes = timeInSeconds / 60;
	int seconds = timeInSeconds % 60;

	char buffer[10];
	sprintf_s(buffer, 10, "%d:%02d", minutes, seconds);
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	CP_Settings_TextSize(textSize);
	CP_Font_DrawText(buffer, posX, posY);
}
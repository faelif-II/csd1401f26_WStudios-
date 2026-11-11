#include "cprocessing.h"
#include <stdio.h>
#include <string.h>
#include "history.h"
#include "../Utils/utils.h"


char messageHistory[HISTORY_MAXSIZE][HISTORY_MAXMESSAGE_LENGTH] = { "", "", "", "", "", "" };
int indexPointer = 0;
int count = 0;

const char* bg1 = "Assets/Background/Background_History_1.png";
const char* bg2 = "Assets/Background/Background_History_2.png";

CP_Image bg1Image;
CP_Image bg2Image;

void InitHistoryBackground()
{
	bg1Image = CP_Image_Load(bg1);
	bg2Image = CP_Image_Load(bg2);
}

void LogHistoryMessage(const char* message)
{
	strcpy_s(messageHistory[indexPointer++], HISTORY_MAXMESSAGE_LENGTH, message);
	
	if (indexPointer >= HISTORY_MAXSIZE) indexPointer = 0;
	count++;
}

void DrawHistoryMessageBoard()
{
	float centerX = CP_System_GetWindowWidth() - 275.0f;
	float centerY = CP_System_GetWindowHeight() / 2 - 250.0f;
	float width = BG_HISTORY_WIDTH;
	float height = BG_HISTORY_HEIGHT;
	float textSize = 30.0f;
	float padding = BG_PADDING;

	float yOffset = 0.0f;

	CP_Image_Draw(bg1Image, centerX, centerY, BG_HISTORY_WIDTH, BG_HISTORY_HEIGHT, 255);
		
	// Will add fade background in the future
	for (int i = 0; i < HISTORY_MAXSIZE && (centerY + height / 2 - padding) - (i * textSize) - yOffset >= (centerY + height / 2 - padding) - ((HISTORY_MAXSIZE + 2) * textSize); i++)
	{
		int offset = indexPointer - i - 1;
		if (offset < 0) offset += HISTORY_MAXSIZE;
		if (strlen(messageHistory[offset]) > HISTORY_MAXMESSAGE_LENGTH / 2) yOffset += textSize;

		char buffer[HISTORY_MAXMESSAGE_LENGTH] = "";

		if (count - i > 0)
		{
			sprintf_s(buffer, HISTORY_MAXMESSAGE_LENGTH, "%d. ", count - i);
			
		}

		strcat_s(buffer, messageHistory[offset]);

		CP_Settings_TextSize(textSize);
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_MIDDLE);
		CP_Font_DrawTextBox(buffer, (centerX - width / 2 + padding), (centerY + height / 2 - padding) - (i * textSize) - yOffset, width - padding*1.7f);
	}
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);

	CP_Image_Draw(bg2Image, centerX, centerY - BG_HISTORY_HEIGHT / 2 + BG_HISTORY_HEIGHT_2 / 2, BG_HISTORY_WIDTH, BG_HISTORY_HEIGHT_2, 255);
}

void UnloadHistoryBackground()
{
	CP_Image_Free(bg1Image);
	CP_Image_Free(bg2Image);
}
#include "cprocessing.h"
#include <stdio.h>
#include <string.h>
#include "history.h"


char messageHistory[HISTORY_MAXSIZE][HISTORY_MAXMESSAGE_LENGTH] = { "", "", "", "", "", "",  "", "", "", "" };
int indexPointer = 0;

void LogHistoryMessage(const char* message)
{
	strcpy_s(messageHistory[indexPointer++], HISTORY_MAXMESSAGE_LENGTH, message);
	
	if (indexPointer >= HISTORY_MAXSIZE) indexPointer = 0;
}

void DrawHistoryMessageBoard()
{
	float centerX = CP_System_GetWindowWidth() - 240.0f;
	float centerY = CP_System_GetWindowHeight() / 2 - 250.0f;
	float width = 430.0f;
	float height = 400.0f;
	float textSize = 30.0f;
	float padding = 20.0f;

	float yOffset = 0.0f;

	CP_Settings_Fill(CP_Color_Create(240, 240, 211, 255));
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Graphics_DrawRect(centerX, centerY, width, height);

	// Will add fade background in the future
	for (int i = 0; i < HISTORY_MAXSIZE && (centerY + height / 2 - padding) - (i * textSize) - yOffset >= (centerY + height / 2 - padding) - ((HISTORY_MAXSIZE + 2) * textSize); i++)
	{
		int offset = indexPointer - i - 1;
		if (offset < 0) offset += HISTORY_MAXSIZE;
		if (strlen(messageHistory[offset]) > HISTORY_MAXMESSAGE_LENGTH / 2) yOffset += textSize;

		CP_Settings_TextSize(textSize);
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
		CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_MIDDLE);
		CP_Font_DrawTextBox(messageHistory[offset], (centerX - width / 2 + padding), (centerY + height / 2 - padding) - (i * textSize) - yOffset, width - padding);
	}
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
}
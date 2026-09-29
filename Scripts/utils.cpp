#include <math.h>
#include "cprocessing.h"
#include <stdio.h>

int IsAreaClicked(float area_center_x, float area_center_y, float area_width, float area_height, float click_x, float click_y)
{
	if (CP_Input_MouseClicked())
	{
		if ((area_center_x + (area_width / 2) > click_x) && (area_center_x - (area_width / 2) < click_x) && (area_center_y + (area_height / 2) > click_y) && (area_center_y - (area_height / 2) < click_y))
		{
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else
	{
		return 0;
	}

}

int IsCircleClicked(float circle_center_x, float circle_center_y, float diameter, float click_x, float click_y)
{
	if (CP_Input_MouseClicked())
	{
		if (CP_Vector_Distance(CP_Vector_Set(circle_center_x, circle_center_y), CP_Vector_Set(click_x, click_y)) < (diameter / 2))
		{
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else
	{
		return 0;
	}
}

// Check if the mouse is hovering over a certain area on the screen
int IsAreaHover(int area_center_x, int area_center_y, int area_width, int area_height)
{
	int mousePosX = CP_Input_GetMouseX();
	int mousePosY = CP_Input_GetMouseY();

	if ((area_center_x + (area_width / 2) > mousePosX) && (area_center_x - (area_width / 2) < mousePosX) && (area_center_y + (area_height / 2) > mousePosY) && (area_center_y - (area_height / 2) < mousePosY))
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

int AreCirclesIntersecting(float c1_x, float c1_y, float r1, float c2_x, float c2_y, float r2)
{
	CP_Vector circle1Position = CP_Vector_Set(c1_x, c1_y);
	CP_Vector circle2Position = CP_Vector_Set(c2_x, c2_y);

	if (CP_Vector_Distance(circle1Position, circle2Position) <= (r1 + r2))
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

// @returns 1 if the button was clicked
int CreateButton(int positionX, int positionY, CP_Color buttonColor, CP_Color textColor, float textSize, float padding, char text[])
{
	float buttonWidth = strlen(text) * textSize / 2 + padding;
	float buttonHeight = textSize + padding;

	//Draw the Background of the textbox
	// Check if the mouse is hovering over the button, grey out the button
	if (IsAreaHover(positionX, positionY, buttonWidth, buttonHeight) == 1)
	{
		CP_Settings_Fill(CP_Color_Create(buttonColor.r / 2, buttonColor.g / 2, buttonColor.b / 2, buttonColor.a));
	}
	else
	{
		CP_Settings_Fill(buttonColor);
	}

	CP_Settings_RectMode(CP_POSITION_CENTER);

	// Get length of string and set to size of box
	// Padding is added to add extra space between the words
	CP_Graphics_DrawRect(positionX, positionY, buttonWidth, buttonHeight);

	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);

	// Draw	the textbox within the game
	CP_Settings_TextSize(textSize);
	CP_Settings_Fill(textColor);
	CP_Font_DrawText(text, positionX, positionY);

	

	// Checked if button was clicked
	return IsAreaClicked(positionX, positionY, buttonWidth, buttonHeight, CP_Input_GetMouseX(), CP_Input_GetMouseY());
}
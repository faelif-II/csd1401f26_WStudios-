//---------------------------------------------------------
// file:    credits.cpp
// author:   Richard
// email:    marzanrichardpaul.p@digipen.edu
//
// brief:    Main declaration for functions and variables
//           used in credit screen.
//           Credit screen includes our team, lecturers
//           involved, and important faculty members.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#include "cprocessing.h"
#include "credits.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include <string.h>
#include <stdlib.h>

#define TITLE_SIZE 60.0f
#define SECTION_SIZE 35.0f
#define ELEMENT_SIZE 25.0f

CP_Font creditsFont;
CP_Image schoolLogo;
CP_Image creditsBackground;
static button back_button;

char team_members[][50] = {
    "HAIZAL CHEW",
    "TZE HAN LIM",
    "ALIF ASYRAAF BIN MD ALI",
    "MARZAN RICHARD PAUL P."
};
    
char intructors[][50] = {
    "GERALD WONG",
    "TOMMY TAN",
};
    
char president[50] = "CLAUDE COMAIR";
    
char executives[][50] = {
    "CHU JASON YEU TAT",
    "MICHAEL GATS",
    "TAN CHEK MING",
    "PRASANNA KUMAR GHALI",
    "MANDY WONG",
    "JOHNNY DEEK"
};

void credits_init(void)
{
    creditsFont = CP_Font_Load("Assets/Fonts/LilitaOne-Regular.ttf");
    schoolLogo = CP_Image_Load("Assets/DigiPen_Singapore_WEB_WHITE.png");
    creditsBackground = CP_Image_Load("Assets/credits/card.png");

    back_button.label = "Back to Menu";
    back_button.width = (float)strlen(back_button.label) * (35.0f * 0.55f) + 60.0f;
    back_button.height = 35.0f + 60.0f;
    back_button.x = back_button.width / 2.0f + 30.0f;
    back_button.y = 100.0f;
    back_button.baseColor = CP_Color_Create(70, 70, 75, 255);
    back_button.hoverColor = CP_Color_Create(200, 100, 100, 255);

    int width = CP_Image_GetWidth(schoolLogo);
    int arraySize = CP_Image_GetHeight(schoolLogo) * width;

    CP_Color* colorArray = (CP_Color*)malloc((size_t)arraySize * sizeof(CP_Color));

    if (colorArray != NULL)
    {
        CP_Image_GetPixelData(schoolLogo, colorArray);
        for (int i = 0; i * width < arraySize; i++)
        {
            for (int j = 0; j < width; j++)
            {
                int index = i * width + j;
                if (index >= 0 && index < arraySize)
                {
                    if (colorArray[index].r < 10)
                    {
                        colorArray[index].a = 0;
                    }

                }
            }
        }
    }

    CP_Image_UpdatePixelData(schoolLogo, colorArray);
    free(colorArray);
}

void credits_update(void)
{
    CP_Graphics_ClearBackground(CP_Color_Create(43, 23, 23, 255));
    
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_Set(creditsFont);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    
    float windowWidth = (float)CP_System_GetWindowWidth();
    float num_of_sections = 4.0f;
    
    float section_width = windowWidth / num_of_sections;
    float columnCenter = section_width / 2.0f;
    float textBoxWidth = section_width - 10.0f;
    
    CP_Image_Draw(schoolLogo, windowWidth / 2.0f, 150.0f, (float)CP_Image_GetWidth(schoolLogo) * 0.6f, (float)CP_Image_GetHeight(schoolLogo) * 0.6f, 255);
    
    CP_Settings_TextSize(TITLE_SIZE);
    CP_Font_DrawText("CREDITS", windowWidth / 2.0f, 325.0f);
    
    CP_Settings_Fill(CP_Color_Create(0,0,0, 255));
    
    // Draw team members
    CP_Image_Draw(creditsBackground, section_width / 2.0f, 625.0f, (float)CP_Image_GetWidth(creditsBackground) * 0.6f, (float)CP_Image_GetHeight(creditsBackground) * 0.6f, 255);
    CP_Settings_TextSize(SECTION_SIZE);
    CP_Font_DrawText("TEAM MEMBERS", section_width / 2.0f, 500.0f);
    CP_Settings_TextSize(ELEMENT_SIZE);
    for (int i = 0; i < 4; i++) {
        CP_Font_DrawTextBox(team_members[i], columnCenter - textBoxWidth / 2.0f, 550.0f + (float)(i * 50), textBoxWidth);
    }
    
    

    // Draw instructors
    CP_Image_Draw(creditsBackground, section_width + section_width / 2.0f, 625.0f, (float)CP_Image_GetWidth(creditsBackground) * 0.6f, (float)CP_Image_GetHeight(creditsBackground) * 0.6f, 255);
    CP_Settings_TextSize(SECTION_SIZE);
    CP_Font_DrawText("INSTRUCTORS", section_width + section_width / 2.0f, 500.0f);
    CP_Settings_TextSize(ELEMENT_SIZE);
    for (int i = 0; i < 2; i++) {
        CP_Font_DrawTextBox(intructors[i], section_width + columnCenter - textBoxWidth / 2.0f, 550.0f + (float)(i * 50), textBoxWidth);
    }
    
    float instructorX = section_width + columnCenter;
    CP_Font_DrawText("SOROOR", instructorX, 650.0f);
    CP_Font_DrawText("MALEKMOHAMMADI", instructorX, 675.0f);
    CP_Font_DrawText("FARADOUNBEH", instructorX, 700.0f);
    
    // Draw president
    CP_Image_Draw(creditsBackground, section_width * 2.0f + section_width / 2.0f, 625.0f, (float)CP_Image_GetWidth(creditsBackground) * 0.6f, (float)CP_Image_GetHeight(creditsBackground) * 0.6f, 255);
    CP_Settings_TextSize(SECTION_SIZE);
    CP_Font_DrawText("PRESIDENT", section_width * 2.0f + section_width / 2.0f, 500.0f);
    CP_Settings_TextSize(ELEMENT_SIZE);
    CP_Font_DrawTextBox(president, section_width * 2.0f + columnCenter - textBoxWidth / 2.0f, 550.0f, textBoxWidth);
    
    // Draw executives
    CP_Settings_TextSize(SECTION_SIZE);
    CP_Image_Draw(creditsBackground, section_width * 3.0f + section_width / 2.0f, 625.0f, (float)CP_Image_GetWidth(creditsBackground) * 0.6f, (float)CP_Image_GetHeight(creditsBackground) * 0.6f, 255);
    CP_Font_DrawText("EXECUTIVES", section_width * 3.0f + section_width / 2.0f, 500.0f);
    CP_Settings_TextSize(ELEMENT_SIZE);
    for (int i = 0; i < 6; i++) {
        CP_Font_DrawTextBox(executives[i], section_width * 3.0f + columnCenter - textBoxWidth / 2.0f, 550.0f + (float)(i * 50), textBoxWidth);
    }
    
    if (settings_is_mouse_over(CP_Input_GetMouseX(), CP_Input_GetMouseY(), back_button))
    {
        CP_Settings_Fill(back_button.hoverColor);
        if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) != 0)
        {
            CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
        }
    }
    else
    {
        CP_Settings_Fill(back_button.baseColor);
    }

    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Graphics_DrawRect(back_button.x, back_button.y, back_button.width, back_button.height);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_TextSize(35.0f);
    CP_Font_DrawText(back_button.label, back_button.x, back_button.y);

    if (CP_Input_KeyTriggered(KEY_ESCAPE))
    {
        CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
    }
}

void credits_exit(void)
{
    CP_Font_Free(creditsFont);
    CP_Image_Free(schoolLogo);
    CP_Image_Free(creditsBackground);
}

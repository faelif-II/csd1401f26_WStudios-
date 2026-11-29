//---------------------------------------------------------
// file:    difficulty_menu.cpp
// author:   Richard
// email:    marzanrichardpaul.p@digipen.edu
//
// brief:    Main declaration for functions and variables
//           used in difficulty menu.
//           Menu is used for the bot difficulty selection
//           in single player mode.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


#include "cprocessing.h"
#include "difficulty_menu.h"
#include "../MainMenu/mainmenu.h"
#include "../Game/game.h"
#include "../Utils/utils.h"
#include "../SFX/sfx.h"
#include "bot_ai.h"

button difficultyButtons[NUM_BUTTONS];

void difficulty_menu_init(void)
{   
    float buttonTextSize = 35.0f;
    float paddingY = 30.0f;
    float uniform_width = 300.0f;

    float startX = 52.0f + uniform_width / 2;
    float startY = (float)CP_System_GetWindowHeight() / 3.0f + 20.0f;
    float spacing = 70.0f;
    
    const char* labels[NUM_BUTTONS] = {"Easy", "Medium", "Hard", "Back"};
    CP_Color hoverColors[NUM_BUTTONS] = {
        CP_Color_Create(100, 200, 100, 255),
        CP_Color_Create(100, 150, 200, 255),
        CP_Color_Create(200, 100, 100, 255),
        CP_Color_Create(255, 0, 0, 255)
    };
    


    for (int i = 0; i < NUM_BUTTONS; ++i)
    {
        difficultyButtons[i].label = labels[i];
        difficultyButtons[i].x = startX;
        difficultyButtons[i].y = startY + ((float)i * spacing);
        
        difficultyButtons[i].width = uniform_width;
        difficultyButtons[i].height = buttonTextSize + paddingY;
        
        difficultyButtons[i].baseColor = CP_Color_Create(0, 0, 0, 255);
        difficultyButtons[i].hoverColor = hoverColors[i];
    }
}

void difficulty_menu_update(void)
{
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_BASELINE);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    
    float mx = (float)CP_Input_GetMouseX();
    float my = (float)CP_Input_GetMouseY();
    int clicked = (int)CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);

    
    
    CP_Settings_TextSize(35.0);

    for (int i = 0; i < NUM_BUTTONS; ++i)
    {
        
        if (IsMouseOverButton(mx, my, difficultyButtons[i]))
        {
            CP_Image_Draw(bgMainMenu[MAINMENU_BUTTON], difficultyButtons[i].x + 50.0f, difficultyButtons[i].y, (float)CP_Image_GetWidth(bgMainMenu[MAINMENU_BUTTON]), (float)CP_Image_GetHeight(bgMainMenu[MAINMENU_BUTTON]), 255);

            CP_Settings_TextSize(90.0f);
            CP_Settings_Fill(CP_Color_Create(236, 236, 236, 255));
            CP_Font_DrawText(difficultyButtons[i].label, difficultyButtons[i].x - difficultyButtons[i].width / 2, difficultyButtons[i].y);
            if (clicked)
            {
                Play_SFX(SFX_CLICKED);
                if (i == 0)
                {
                    bot_init(1);
                    isDifficultyTriggered = 0;
                    CP_Settings_TextSize(90.0f);
                    CP_Settings_Fill(CP_Color_Create(236, 236, 236, 255));
                    CP_Font_DrawText("NOW LOADING...", CP_System_GetWindowWidth() - 600.0f, CP_System_GetWindowHeight() - 30.0f);
                    CP_Engine_SetNextGameState(game_init, game_update, game_exit);
                }
                else if (i == 1)
                {
                    bot_init(2);
                    isDifficultyTriggered = 0;
                    CP_Settings_TextSize(90.0f);
                    CP_Settings_Fill(CP_Color_Create(236, 236, 236, 255));
                    CP_Font_DrawText("NOW LOADING...", CP_System_GetWindowWidth() - 600.0f, CP_System_GetWindowHeight() - 30.0f);
                    CP_Engine_SetNextGameState(game_init, game_update, game_exit);
                }
                else if (i == 2)
                {
                    bot_init(3);
                    isDifficultyTriggered = 0;
                    CP_Settings_TextSize(90.0f);
                    CP_Settings_Fill(CP_Color_Create(236, 236, 236, 255));
                    CP_Font_DrawText("NOW LOADING...", CP_System_GetWindowWidth() - 600.0f, CP_System_GetWindowHeight() - 30.0f);
                    CP_Engine_SetNextGameState(game_init, game_update, game_exit);
                }
                else if (i == 3)
                {
                    //CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
                    isDifficultyTriggered = 0;
                }
            }
        }
        else
        {
            CP_Settings_TextSize(60.0f);
            CP_Settings_Fill(CP_Color_Create(151, 151, 156, 255));
            CP_Font_DrawText(difficultyButtons[i].label, difficultyButtons[i].x - difficultyButtons[i].width / 2, difficultyButtons[i].y);
        }
    }
}

//void difficulty_menu_exit(void)
//{
//
//}

//---------------------------------------------------------
// file:    mainmenu.cpp
// author:  Richard
// email:   marzanrichardpaul.p@digipen.edu
//
// brief:   Draws and control functionalities for the main
//          menu screen.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


#include  "cprocessing.h"
#include "mainmenu.h"
#include "../SplashScreen/SplashScreen.h"
#include "../Settings/settings.h"
#include "../Utils/utils.h"
#include "../bot/difficulty_menu.h"
#include "../Game/vsplayergame.h"
#include "../how-to-play/how-to-play.h"
#include "../VFX/vfx.h"
#include "../Animation/animation.h"
#include "../credits/credits.h"
#include "../SFX/sfx.h"
#include <cstdio>


button menuButtons[MENU_NUM_BUTTONS];
CP_Font mainMenuFont;
static bool showExitConfirmation = false;
static button exitYesButton = {};
static button exitNoButton = {};

float titlePosX = 250.0f;
float titlePosY = 150.0f;

float splScreenTimer = 0.0f;
const float splScreenTimerMax = 3.0f;

static float fadeInTimer = 0.0f;
static const float fadeInTimerMax = 1.0f;

int isDifficultyTriggered = 0;

const char* bgMainMenuPath[MAINMENU_TOTALCOUNT] = {
    "Assets/Background/Background_MainMenu.png",
    "Assets/Background/Background_Title1.png",
    "Assets/Background/Background_Title2.png",
    "Assets/Background/Background_Mainmenu_Button.png"
};

CP_Image bgMainMenu[MAINMENU_TOTALCOUNT];

//Set the Yes and No button positions for the exit confirmation
static void setupExitConfirmationButtons(void)
{
    float centerX = (float)CP_System_GetWindowWidth() / 2.0f;
    float centerY = (float)CP_System_GetWindowHeight() / 2.0f;
    exitYesButton.label = "YES";
    exitYesButton.x = centerX - 90.0f;
    exitYesButton.y = centerY + 80.0f;
    exitYesButton.width = 140.0f;
    exitYesButton.height = 60.0f;
    exitNoButton.label = "NO";
    exitNoButton.x = centerX + 90.0f;
    exitNoButton.y = centerY + 80.0f;
    exitNoButton.width = 140.0f;
    exitNoButton.height = 60.0f;
}

//Draw the confirmation over the main menu
static void drawExitConfirmation(float mouseX, float mouseY)
{
    float width = (float)CP_System_GetWindowWidth();
    float height = (float)CP_System_GetWindowHeight();
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 180));
    CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height);

    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_Fill(CP_Color_Create(43, 23, 23, 255));
    CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, 520.0f, 300.0f);
    CP_Settings_TextSize(60.0f);
    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Font_DrawText("ARE YOU SURE?", width / 2.0f, height / 2.0f - 70.0f);

    button confirmationButtons[2] = { exitYesButton, exitNoButton };
    for (int i = 0; i < 2; i++)
    {
        CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
        if (IsMouseOverButton(mouseX, mouseY, confirmationButtons[i]) != 0)
        {
            CP_Settings_Fill(CP_Color_Create(205, 199, 167, 255));
        }
        CP_Graphics_DrawRect(confirmationButtons[i].x, confirmationButtons[i].y,
                             confirmationButtons[i].width, confirmationButtons[i].height);
        CP_Settings_TextSize(40.0f);
        CP_Settings_Fill(CP_Color_Create(35, 25, 25, 255));
        CP_Font_DrawText(confirmationButtons[i].label, confirmationButtons[i].x, confirmationButtons[i].y);
    }
}

void main_menu_init(void)
{
    for (int i = 0; i < MAINMENU_TOTALCOUNT; i++)
    {
        bgMainMenu[i] = CP_Image_Load(bgMainMenuPath[i]);
    }

    splScreenTimer = splScreenTimerMax;
    fadeInTimer = fadeInTimerMax;

    showExitConfirmation = false;
    load_settings();
    
    mainMenuFont = CP_Font_Load("Assets/Fonts/LilitaOne-Regular.ttf");
    CP_Font_Set(mainMenuFont);
    
    CP_Sound_SetGroupVolume(CP_SOUND_GROUP_MUSIC, (float)music_volume_level / 100.0f);
    CP_Sound_SetGroupVolume(CP_SOUND_GROUP_SFX, (float)sound_effects_volume_level / 100.0f);
    isFullscreen ? CP_System_Fullscreen() : CP_System_SetWindowSize(1600, 900);

    float buttonTextSize = 35.0f;
    float paddingY = 30.0f;
    float uniform_width = 300.0f;
    
    float startX = titlePosX - (CP_Image_GetWidth(bgMainMenu[MAINMENU_TITLE1]) / 2) + uniform_width / 2;
    float startY = (float)CP_System_GetWindowHeight() / 3.0f + 20.0f;
    float spacing = 70.0f;
    
    const char* labels[MENU_NUM_BUTTONS] = {"Start Game", "Vs Player", "How to Play", "Settings", "Credits", "Exit"};
    CP_Color hoverColors[MENU_NUM_BUTTONS] = {
        CP_Color_Create(100, 200, 100, 255),
        CP_Color_Create(100, 150, 200, 255),
        CP_Color_Create(200, 150, 100, 255),
        CP_Color_Create(200, 100, 100, 255),
        CP_Color_Create(200, 100, 100, 255),
        CP_Color_Create(255, 0, 0, 255)
    };
    


    for (int i = 0; i < MENU_NUM_BUTTONS; i++)
    {
        menuButtons[i].label = labels[i];
        menuButtons[i].x = startX;
        menuButtons[i].y = startY + ((float)i * spacing);
        
        menuButtons[i].width = uniform_width;
        menuButtons[i].height = buttonTextSize + paddingY;
        
        menuButtons[i].baseColor = CP_Color_Create(0, 0, 0, 255);
        menuButtons[i].hoverColor = hoverColors[i];
    }
    

    // Difficulty Menu 
    difficulty_menu_init();
}

void main_menu_update(void)
{
    if (splScreenTimer > 0)
    {
        splScreenTimer -= CP_System_GetDt();
    }

    if (fadeInTimer > 0)
    {
        fadeInTimer -= CP_System_GetDt();
    }

    setupExitConfirmationButtons();
    CP_Graphics_ClearBackground(CP_Color_Create(43, 23, 23, 255));
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_LEFT, CP_TEXT_ALIGN_V_BASELINE);
    CP_Settings_RectMode(CP_POSITION_CENTER);

    //  MAIN TITLE
    //CP_Settings_TextSize(70.0);
    //CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    //CP_Font_DrawText("HOUSE OF KINGS", (float)CP_System_GetWindowWidth() / 2.0f, 120.0f);

    // Draw "REACT DORMIO" in the title
    CP_Image_DrawSubImage(bgMainMenu[MAINMENU_TITLE1], titlePosX + CP_Math_LerpFloat(0.0f, CP_Image_GetWidth(bgMainMenu[MAINMENU_TITLE1]) / 2.0f, 1.0f - easeOutCubic(1.0f - (splScreenTimer / splScreenTimerMax))), titlePosY,
        CP_Math_LerpFloat(0.0f, (float)CP_Image_GetWidth(bgMainMenu[MAINMENU_TITLE1]), easeOutCubic(1.0f - (splScreenTimer / splScreenTimerMax))),
        (float)CP_Image_GetHeight(bgMainMenu[MAINMENU_TITLE1]),
        0,
        0,
        CP_Math_LerpFloat(0.0f, (float)CP_Image_GetWidth(bgMainMenu[MAINMENU_TITLE1]), easeOutCubic(1.0f - (splScreenTimer / splScreenTimerMax))),
        (float)CP_Image_GetHeight(bgMainMenu[MAINMENU_TITLE1]),
        255);



    // Draw "||" in the title
    CP_Image_DrawSubImage(bgMainMenu[MAINMENU_TITLE2], titlePosX + CP_Image_GetWidth(bgMainMenu[MAINMENU_TITLE1]) / 2 + 50.0f, titlePosY, 
            (float)CP_Image_GetWidth(bgMainMenu[MAINMENU_TITLE2]),
            CP_Math_LerpFloat(0.0f, (float)CP_Image_GetHeight(bgMainMenu[MAINMENU_TITLE2]), easeOutCubic(1.0f - (splScreenTimer / splScreenTimerMax))),
            0, 
            CP_Math_LerpFloat(0.0f, CP_Image_GetHeight(bgMainMenu[MAINMENU_TITLE2]) / 2.0f, 1.0f - easeOutCubic(1.0f - (splScreenTimer / splScreenTimerMax))),
            (float)CP_Image_GetWidth(bgMainMenu[MAINMENU_TITLE2]),
            CP_Math_LerpFloat((float)CP_Image_GetHeight(bgMainMenu[MAINMENU_TITLE2]), CP_Image_GetHeight(bgMainMenu[MAINMENU_TITLE2]) / 2.0f,1.0f - easeOutCubic(1.0f - (splScreenTimer / splScreenTimerMax))),
            255);



    CP_Image_Draw(bgMainMenu[MAINMENU_SPLASHSCREEN], CP_System_GetWindowWidth() / 2.0f + CP_Math_LerpFloat(0, 1000.0f, 1.0f - easeOutCubic(1.0f - (splScreenTimer / splScreenTimerMax))),
        CP_System_GetWindowHeight() / 2.0f, (float)CP_Image_GetWidth(bgMainMenu[MAINMENU_SPLASHSCREEN]), (float)CP_Image_GetHeight(bgMainMenu[MAINMENU_SPLASHSCREEN]), 255);
    
    float mx = (float)CP_Input_GetMouseX();
    float my = (float)CP_Input_GetMouseY();
    int clicked = (int)CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);
    
    
    if (!isDifficultyTriggered)
    {
        for (int i = 0; i < MENU_NUM_BUTTONS; i++)
        {
            if (IsMouseOverButton(mx, my, menuButtons[i]))
            {
                //CP_Settings_Fill(menuButtons[i].hoverColor);

                CP_Image_Draw(bgMainMenu[MAINMENU_BUTTON], menuButtons[i].x + 50.0f, menuButtons[i].y, (float)CP_Image_GetWidth(bgMainMenu[MAINMENU_BUTTON]), (float)CP_Image_GetHeight(bgMainMenu[MAINMENU_BUTTON]), 255);

                CP_Settings_TextSize(90.0f);
                CP_Settings_Fill(CP_Color_Create(236, 236, 236, 255));
                CP_Font_DrawText(menuButtons[i].label, menuButtons[i].x - menuButtons[i].width / 2, menuButtons[i].y);
                if (clicked && showExitConfirmation == false)
                {
                    Play_SFX(SFX_CLICKED);
                    if (i == 0)
                    {
                        //printf("Play Game triggered.\n");
                        //CP_Engine_SetNextGameState(difficulty_menu_init, difficulty_menu_update, difficulty_menu_exit);
                        isDifficultyTriggered = 1;
                    }
                    else if (i == 1)
                    {
                        CP_Settings_TextSize(90.0f);
                        CP_Settings_Fill(CP_Color_Create(236, 236, 236, 255));
                        CP_Font_DrawText("NOW LOADING...",CP_System_GetWindowWidth() - 600.0f, CP_System_GetWindowHeight() - 30.0f);
                        CP_Engine_SetNextGameState(vsplayergame_init, vsplayergame_update, vsplayergame_exit);
                    }
                    else if (i == 2)
                    {
                        CP_Settings_TextSize(90.0f);
                        CP_Settings_Fill(CP_Color_Create(236, 236, 236, 255));
                        CP_Font_DrawText("NOW LOADING...", CP_System_GetWindowWidth() - 600.0f, CP_System_GetWindowHeight() - 30.0f);
                        CP_Engine_SetNextGameState(how_to_play_init, how_to_play_update, how_to_play_exit);
                    }
                    else if (i == 3)
                    {
                        CP_Settings_TextSize(90.0f);
                        CP_Settings_Fill(CP_Color_Create(236, 236, 236, 255));
                        CP_Font_DrawText("NOW LOADING...", CP_System_GetWindowWidth() - 600.0f, CP_System_GetWindowHeight() - 30.0f);
                        CP_Engine_SetNextGameState(settings_init, settings_update, settings_exit);
                    }
                    else if (i == 4)
                    {
                        CP_Settings_TextSize(90.0f);
                        CP_Settings_Fill(CP_Color_Create(236, 236, 236, 255));
                        CP_Font_DrawText("NOW LOADING...", CP_System_GetWindowWidth() - 600.0f, CP_System_GetWindowHeight() - 30.0f);
                        CP_Engine_SetNextGameState(credits_init, credits_update, credits_exit);
                    }
                    else if (i == 5)
                    {
                        showExitConfirmation = true;
                    }
                    else
                    {
                        //CP_Settings_Fill(menuButtons[i].baseColor);

                    }
                }
            }
            else
            {
                CP_Settings_TextSize(60.0f);
                CP_Settings_Fill(CP_Color_Create(151, 151, 156, 255));
                CP_Font_DrawText(menuButtons[i].label, menuButtons[i].x - menuButtons[i].width / 2, menuButtons[i].y);
            }
            //CP_Graphics_DrawRect(menuButtons[i].x, menuButtons[i].y, menuButtons[i].width, menuButtons[i].height);


        }
    }
    else
    {
        difficulty_menu_update();
    }
    

    if (showExitConfirmation == true)
    {
        drawExitConfirmation(mx, my);
        if (CP_Input_KeyTriggered(KEY_ESCAPE) != 0 || CP_Input_KeyTriggered(KEY_Q) != 0)
        {
            showExitConfirmation = false;
        }
        else if (clicked && IsMouseOverButton(mx, my, exitYesButton) != 0)
        {
            Exit_SFX();
            CP_Engine_Terminate();
        }
        else if (clicked && IsMouseOverButton(mx, my, exitNoButton) != 0)
        {
            showExitConfirmation = false;
        }
    }


    // Fade in Screen
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, CP_Math_LerpInt(0, 255, fadeInTimer / fadeInTimerMax)));
    CP_Graphics_DrawRect(CP_System_GetWindowWidth() / 2.0f, CP_System_GetWindowHeight() / 2.0f, (float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
}

void main_menu_exit(void)
{
    for (int i = 0; i < MAINMENU_TOTALCOUNT; i++)
    {
        CP_Image_Free(bgMainMenu[i]);
    }
    CP_Font_Free(mainMenuFont);
}

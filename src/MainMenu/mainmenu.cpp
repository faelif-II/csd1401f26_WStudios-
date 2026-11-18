#include  "cprocessing.h"
#include "mainmenu.h"
#include "../SplashScreen/SplashScreen.h"
#include "../Settings/settings.h"
#include "../Utils/utils.h"
#include "../bot/difficulty_menu.h"
#include "../Game/vsplayergame.h"
#include "../how-to-play/how-to-play.h"
#include <cstdio>


button menuButtons[MENU_NUM_BUTTONS];

CP_Sound background_music = NULL;
CP_Font mainMenuFont;

void main_menu_init(void)
{
    load_settings();
    
    mainMenuFont = CP_Font_Load("Assets/Exo2-Regular.ttf");
    CP_Font_Set(mainMenuFont);

    if (background_music == NULL)
    {
        background_music = CP_Sound_LoadMusic("Assets/placeholder.mp3");
        CP_Sound_PlayMusic(background_music);
    }
    
    CP_Sound_SetGroupVolume(CP_SOUND_GROUP_MUSIC, (float)music_volume_level / 100.0f);
    CP_Sound_SetGroupVolume(CP_SOUND_GROUP_SFX, (float)sound_effects_volume_level / 100.0f);
    isFullscreen ? CP_System_Fullscreen() : CP_System_SetWindowSize(1920, 1080);
    
    float centerX = (float)CP_System_GetWindowWidth() / 2.0f;
    float startY = (float)CP_System_GetWindowHeight() / 3.0f;
    float spacing = 100.0f;
    
    const char* labels[MENU_NUM_BUTTONS] = {"Start Game(WIP)", "Vs Player", "How to Play", "Settings", "Exit"};
    CP_Color hoverColors[MENU_NUM_BUTTONS] = {
        CP_Color_Create(100, 200, 100, 255),
        CP_Color_Create(100, 150, 200, 255),
        CP_Color_Create(200, 150, 100, 255),
        CP_Color_Create(200, 100, 100, 255),
        CP_Color_Create(255, 0, 0, 255)
    };
    
    float buttonTextSize = 35.0f;
    float paddingY = 30.0f;
    float uniform_width = 300.0f;

    for (int i = 0; i < MENU_NUM_BUTTONS; i++)
    {
        menuButtons[i].label = labels[i];
        menuButtons[i].x = centerX;
        menuButtons[i].y = startY + ((float)i * spacing);
        
        menuButtons[i].width = uniform_width;
        menuButtons[i].height = buttonTextSize + paddingY;
        
        menuButtons[i].baseColor = CP_Color_Create(0, 0, 0, 255);
        menuButtons[i].hoverColor = hoverColors[i];
    }
}

void main_menu_update(void)
{
    CP_Graphics_ClearBackground(CP_Color_Create(40, 40, 45, 255));
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    
    CP_Settings_TextSize(70.0);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText("HOUSE OF KINGS", (float)CP_System_GetWindowWidth() / 2.0f, 120.0f);
    
    float mx = (float)CP_Input_GetMouseX();
    float my = (float)CP_Input_GetMouseY();
    int clicked = (int)CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);
    
    CP_Settings_TextSize(35.0);

    for (int i = 0; i < MENU_NUM_BUTTONS; i++)
    {
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        if (IsMouseOverButton(mx, my, menuButtons[i]))
        {
            CP_Settings_Fill(menuButtons[i].hoverColor);

            if (clicked)
            {
                if (i == 0)
                {
                    //printf("Play Game triggered.\n");
                    CP_Engine_SetNextGameState(difficulty_menu_init, difficulty_menu_update, difficulty_menu_exit);
                }
                else if (i == 1)
                {
                    //printf("Continue Game.\n");
                    CP_Engine_SetNextGameState(vsplayergame_init, vsplayergame_update, vsplayergame_exit);
                }
                else if (i == 2)
                {
                    CP_Engine_SetNextGameState(how_to_play_init, how_to_play_update, how_to_play_exit);
                }
                else if (i == 3)
                {
                    CP_Engine_SetNextGameState(settings_init, settings_update, settings_exit);
                }
                else if (i == 4)
                {
                    CP_Engine_Terminate();
                }
                else
                {
                    CP_Settings_Fill(menuButtons[i].baseColor);
                }
            }
        }
        CP_Graphics_DrawRect(menuButtons[i].x, menuButtons[i].y, menuButtons[i].width, menuButtons[i].height);
        
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
        CP_Font_DrawText(menuButtons[i].label, menuButtons[i].x, menuButtons[i].y);
    }
}

void main_menu_exit(void)
{
    CP_Font_Free(mainMenuFont);
}

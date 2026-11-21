#include  "cprocessing.h"
#include "mainmenu.h"
#include "../SplashScreen/SplashScreen.h"
#include "../Settings/settings.h"
#include "../Utils/utils.h"
#include "../bot/difficulty_menu.h"
#include "../Game/vsplayergame.h"
#include <cstdio>


button menuButtons[NUM_BUTTONS];

CP_Sound background_music = NULL;
CP_Font mainMenuFont;
static CP_Image mainMenuBackground = NULL;
static bool showExitConfirmation = false;
static button exitYesButton = {};
static button exitNoButton = {};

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
    CP_Settings_Fill(CP_Color_Create(43, 23, 23, 255));
    CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, 520.0f, 300.0f);
    CP_Settings_TextSize(45.0f);
    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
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
        CP_Settings_TextSize(28.0f);
        CP_Settings_Fill(CP_Color_Create(35, 25, 25, 255));
        CP_Font_DrawText(confirmationButtons[i].label, confirmationButtons[i].x, confirmationButtons[i].y);
    }
}

void main_menu_init(void)
{
    showExitConfirmation = false;
    load_settings();
    
    mainMenuFont = CP_Font_Load("Assets/Exo2-Regular.ttf");
    CP_Font_Set(mainMenuFont);
    mainMenuBackground = CP_Image_Load("Assets/Background/Background_mainmenu.png");

    if (background_music == NULL)
    {
        background_music = CP_Sound_LoadMusic("Assets/backgroundmusic.mp3");
        CP_Sound_PlayMusic(background_music);
    }
    
    CP_Sound_SetGroupVolume(CP_SOUND_GROUP_MUSIC, (float)music_volume_level / 100.0f);
    CP_Sound_SetGroupVolume(CP_SOUND_GROUP_SFX, (float)sound_effects_volume_level / 100.0f);
    isFullscreen ? CP_System_Fullscreen() : CP_System_SetWindowSize(1920, 1080);
    
    float centerX = (float)CP_System_GetWindowWidth() / 2.0f;
    float startY = (float)CP_System_GetWindowHeight() / 3.0f;
    float spacing = 100.0f;
    
    const char* labels[NUM_BUTTONS] = {"Start Game(WIP)", "Vs Player", "Settings", "Exit"};
    CP_Color hoverColors[NUM_BUTTONS] = {
        CP_Color_Create(100, 200, 100, 255),
        CP_Color_Create(100, 150, 200, 255),
        CP_Color_Create(200, 100, 100, 255),
        CP_Color_Create(255, 0, 0, 255)
    };
    
    float buttonTextSize = 35.0f;
    float paddingY = 30.0f;
    float uniform_width = 300.0f;

    for (int i = 0; i < NUM_BUTTONS; i++)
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
    setupExitConfirmationButtons();
    CP_Graphics_ClearBackground(CP_Color_Create(40, 40, 45, 255));
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(mainMenuBackground,
                  (float)CP_System_GetWindowWidth() / 2.0f,
                  (float)CP_System_GetWindowHeight() / 2.0f,
                  (float)CP_System_GetWindowWidth(),
                  (float)CP_System_GetWindowHeight(), 255);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    
    CP_Settings_TextSize(70.0);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText("HOUSE OF KINGS", (float)CP_System_GetWindowWidth() / 2.0f, 120.0f);
    
    float mx = (float)CP_Input_GetMouseX();
    float my = (float)CP_Input_GetMouseY();
    int clicked = (int)CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);
    
    CP_Settings_TextSize(35.0);

    for (int i = 0; i < NUM_BUTTONS; i++)
    {
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        if (IsMouseOverButton(mx, my, menuButtons[i]))
        {
            CP_Settings_Fill(menuButtons[i].hoverColor);

            if (clicked && showExitConfirmation == false)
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
                    CP_Engine_SetNextGameState(settings_init, settings_update, settings_exit);
                }
                else if (i == 3)
                {
                    showExitConfirmation = true;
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

    if (showExitConfirmation == true)
    {
        drawExitConfirmation(mx, my);
        if (CP_Input_KeyTriggered(KEY_ESCAPE) != 0)
        {
            showExitConfirmation = false;
        }
        else if (clicked && IsMouseOverButton(mx, my, exitYesButton) != 0)
        {
            CP_Engine_Terminate();
        }
        else if (clicked && IsMouseOverButton(mx, my, exitNoButton) != 0)
        {
            showExitConfirmation = false;
        }
    }
}

void main_menu_exit(void)
{
    CP_Image_Free(mainMenuBackground);
    mainMenuBackground = NULL;
    CP_Font_Free(mainMenuFont);
}

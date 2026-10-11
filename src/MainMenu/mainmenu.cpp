#include  "cprocessing.h"
#include "mainmenu.h"
#include "../Settings/settings.h"
#include <cstdio>


button menuButtons[NUM_BUTTONS];

CP_Sound background_music = NULL;

int IsMouseOverButton(float mouseX, float mouseY, button btn)
{
    float halfW = btn.width / 2.0f;
    float halfH = btn.height / 2.0f;
    return (mouseX >= btn.x - halfW && mouseX <= btn.x + halfW && mouseY >= btn.y - halfH && mouseY <= btn.y + halfH);
}

void main_menu_init(void)
{
    load_settings();
    
    CP_Font_Load("Assets/Exo2-Regular.ttf");

    if (background_music == NULL)
    {
        background_music = CP_Sound_LoadMusic("Assets/placeholder.mp3");
        CP_Sound_PlayMusic(background_music);
    }
    
    CP_Sound_SetGroupVolume(CP_SOUND_GROUP_MUSIC, (float)volume_level / 100.0f);
    
    float centerX = (float)CP_System_GetWindowWidth() / 2.0f;
    float startY = (float)CP_System_GetWindowHeight() / 3.0f;
    float spacing = 100.0f;
    
    const char* labels[NUM_BUTTONS] = {"Start Game", "Continue", "Settings", "Exit"};
    CP_Color hoverColors[NUM_BUTTONS] = {
        CP_Color_Create(100, 200, 100, 255),
        CP_Color_Create(100, 150, 200, 255),
        CP_Color_Create(200, 100, 100, 255),
        CP_Color_Create(255, 0, 0, 255)
    };
    
    float buttonTextSize = 35.0f;
    float charWidthRatio = 0.55f;
    float paddingX = 60.0f;
    float paddingY = 30.0f;

    for (int i = 0; i < NUM_BUTTONS; i++)
    {
        menuButtons[i].label = labels[i];
        menuButtons[i].x = centerX;
        menuButtons[i].y = startY + ((float)i * spacing);
        
        int charCount = (int)strlen(labels[i]);
        float estimatedTextWidth = (float)charCount * (buttonTextSize * charWidthRatio);
        
        menuButtons[i].width = estimatedTextWidth + paddingX;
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
    CP_Font_DrawText("GAME TITLE", (float)CP_System_GetWindowWidth() / 2.0f, 120.0f);
    
    float mx = CP_Input_GetMouseX();
    float my = CP_Input_GetMouseY();
    int clicked = (int)CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);
    
    CP_Settings_TextSize(35.0);

    for (int i = 0; i < NUM_BUTTONS; i++)
    {
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        if (IsMouseOverButton(mx, my, menuButtons[i]))
        {
            CP_Settings_Fill(menuButtons[i].hoverColor);

            if (clicked)
            {
                if (i == 0)
                {
                    printf("Play Game triggered.\n");
                }
                else if (i == 1)
                {
                    printf("Continue Game.\n");
                }
                else if (i == 2)
                {
                    CP_Engine_SetNextGameState(settings_init, settings_update, settings_exit);
                }
                else if (i == 3)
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
    CP_Font_Load("Assets/Exo2-Regular.ttf");
}
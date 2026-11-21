#include "cprocessing.h"
#include "difficulty_menu.h"
#include "../MainMenu/mainmenu.h"
#include "../Game/game.h"
#include "../Utils/utils.h"
#include "bot_ai.h"

button difficultyButtons[NUM_BUTTONS];
static CP_Image difficultySelectBackground = NULL;

void difficulty_menu_init(void)
{
    difficultySelectBackground = CP_Image_Load("Assets/Background/Background_mainmenu.png");
    CP_Font_Load("Assets/Exo2-Regular.ttf");
    
    float centerX = (float)CP_System_GetWindowWidth() / 2.0f;
    float startY = (float)CP_System_GetWindowHeight() / 3.0f;
    float spacing = 100.0f;
    
    const char* labels[NUM_BUTTONS] = {"Easy", "Medium", "Hard", "Back"};
    CP_Color hoverColors[NUM_BUTTONS] = {
        CP_Color_Create(100, 200, 100, 255),
        CP_Color_Create(100, 150, 200, 255),
        CP_Color_Create(200, 100, 100, 255),
        CP_Color_Create(255, 0, 0, 255)
    };
    
    float buttonTextSize = 35.0f;
    float paddingY = 30.0f;
    float uniform_width = 300.0f;

    for (int i = 0; i < NUM_BUTTONS; ++i)
    {
        difficultyButtons[i].label = labels[i];
        difficultyButtons[i].x = centerX;
        difficultyButtons[i].y = startY + ((float)i * spacing);
        
        difficultyButtons[i].width = uniform_width;
        difficultyButtons[i].height = buttonTextSize + paddingY;
        
        difficultyButtons[i].baseColor = CP_Color_Create(0, 0, 0, 255);
        difficultyButtons[i].hoverColor = hoverColors[i];
    }
}

void difficulty_menu_update(void)
{
    CP_Graphics_ClearBackground(CP_Color_Create(40, 40, 45, 255));
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(difficultySelectBackground,
                  (float)CP_System_GetWindowWidth() / 2.0f,
                  (float)CP_System_GetWindowHeight() / 2.0f,
                  (float)CP_System_GetWindowWidth(),
                  (float)CP_System_GetWindowHeight(), 255);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    
    float mx = (float)CP_Input_GetMouseX();
    float my = (float)CP_Input_GetMouseY();
    int clicked = (int)CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);
    
    CP_Settings_TextSize(35.0);

    for (int i = 0; i < NUM_BUTTONS; ++i)
    {
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        if (IsMouseOverButton(mx, my, difficultyButtons[i]))
        {
            CP_Settings_Fill(difficultyButtons[i].hoverColor);
            
            if (clicked)
            {
                if (i == 0)
                {
                    bot_init(1);
                    CP_Engine_SetNextGameState(game_init, game_update, game_exit);
                }
                else if (i == 1)
                {
                    bot_init(2);
                    CP_Engine_SetNextGameState(game_init, game_update, game_exit);
                }
                else if (i == 2)
                {
                    bot_init(3);
                    CP_Engine_SetNextGameState(game_init, game_update, game_exit);
                }
                else if (i == 3)
                {
                    CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
                }
            }
        }
        CP_Graphics_DrawRect(difficultyButtons[i].x, difficultyButtons[i].y, difficultyButtons[i].width, difficultyButtons[i].height);
        
        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
        CP_Font_DrawText(difficultyButtons[i].label, difficultyButtons[i].x, difficultyButtons[i].y);
    }
}

void difficulty_menu_exit(void)
{
    CP_Image_Free(difficultySelectBackground);
    difficultySelectBackground = NULL;
    CP_Font_Load("Assets/Exo2-Regular.ttf");
}

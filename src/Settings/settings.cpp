#include "cprocessing.h"
#include "settings.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include <cstdio>
#include <cstring>

CP_Font custom_font;

int volume_level = 100;
int isFullscreen = 0;

button back_button, volume_button;
button fullscreen_button;
char volume_label[32];

float center_x;
float text_size = 35.0f;
float char_ratio = 0.55f;
float padding_x = 60.0f;
float padding_y = 60.0f;

void load_settings(void)
{
    FILE* file;
    if (fopen_s(&file, "config.txt", "r") == 0)
    {
        fscanf_s(file, "Volume Level = %d\n", &volume_level);
        if (volume_level < 0) volume_level = 0;
        if (volume_level > 100) volume_level = 100;

        fscanf_s(file, "IsFullscreen = %d\n", &isFullscreen);
        fclose(file);
    }
    else
    {
        volume_level = 100;
        isFullscreen = 0;
    }
}

void save_settings(void)
{
    FILE* file;
    if (fopen_s(&file, "config.txt", "w") == 0)
    {
        fprintf(file, "Volume Level = %d\n", volume_level);
        fprintf(file, "IsFullscreen = %d\n", isFullscreen);
        fclose(file);
    }
}

void settings_init(void)
{
    CP_Font_Load("Assets/Exo2-Regular.ttf");
    CP_System_SetWindowTitle("Settings");
    
    center_x = (float)CP_System_GetWindowWidth() / 2.0f;
    float button_text_size = 35.0f;
    
    CP_Color base_color = CP_Color_Create(70, 70, 75, 255);
    CP_Color hover_color = CP_Color_Create(100, 150, 200, 255);
    CP_Color back_hover_color = CP_Color_Create(200, 100, 100, 255);
    
    volume_button.x = center_x;
    volume_button.y = 300.0f;
    volume_button.height = button_text_size + padding_y;
    volume_button.baseColor = base_color;
    volume_button.hoverColor = hover_color;

    fullscreen_button.x = center_x + (padding_x * 2);
    fullscreen_button.y = volume_button.y + padding_y;
    fullscreen_button.height = button_text_size;
    fullscreen_button.width = button_text_size;
    fullscreen_button.baseColor = CP_Color_Create(200, 200, 200, 255);
    fullscreen_button.hoverColor = hover_color;
    
    back_button.label = (char*)"Back to Menu";
    back_button.x = center_x;
    back_button.y = (float)CP_System_GetWindowHeight() - 100.0f;
    back_button.height = button_text_size + padding_y;
    back_button.baseColor = base_color;
    back_button.hoverColor = back_hover_color;
}

void settings_update(void)
{
    

    CP_Graphics_ClearBackground(CP_Color_Create(30, 45, 45, 255));
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    
    CP_Settings_TextSize(70.0f);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText("SETTINGS", (float)CP_System_GetWindowWidth() / 2.0f, 150.0f);
    
    back_button.width = (float)strlen(back_button.label) * (text_size * char_ratio) + padding_x;
    
    float mouse_x = CP_Input_GetMouseX();
    float mouse_y = CP_Input_GetMouseY();
    int clicked = (int)CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);
    int mouse_down = (int)CP_Input_MouseDown(MOUSE_BUTTON_LEFT);
    
    CP_Settings_TextSize(text_size);
    
    float slider_width = 300.0f;
    float slider_height = 30.0f;
    float slider_y = volume_button.y;
    float slider_left = center_x - (slider_width / 2.0f);
    float slider_right = center_x + (slider_width / 2.0f);
    float slider_top = slider_y - (slider_height / 2.0f);

    if (CP_Input_MouseDown(MOUSE_BUTTON_LEFT))
    {
        if (mouse_down && mouse_x >= slider_left && mouse_x <= slider_right && mouse_y >= slider_top && mouse_y <= slider_top + slider_height)
        {
            float normalized_x = (mouse_x - slider_left) / slider_width;
            volume_level = (int)(normalized_x * 100.0f);

            if (volume_level < 0) volume_level = 0;
            if (volume_level > 100) volume_level = 100;
            CP_Sound_SetGroupVolume(CP_SOUND_GROUP_MUSIC, (float)volume_level / 100.0f);
        }
    }
    
    sprintf_s(volume_label, "Master Volume: %d%%", volume_level);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText(volume_label, center_x, slider_y - 40.0f);
    
    CP_Settings_RectMode(CP_POSITION_CORNER);
    
    CP_Settings_Fill(volume_button.baseColor);
    CP_Graphics_DrawRect(slider_left, slider_top, slider_width, slider_height);
    
    float fill_width = ((float)volume_level / 100.0f) * slider_width;
    if (mouse_x >= slider_left && mouse_x <= slider_right && mouse_y >= slider_top && mouse_y <= slider_top + slider_height)
    {
        CP_Settings_Fill(CP_Color_Create(200, 200, 200, 255));
    }
    else
    {
        CP_Settings_Fill(CP_Color_Create(200, 200, 200, 255));
    }
    CP_Graphics_DrawRect(slider_left, slider_top, fill_width, slider_height);
    
    CP_Settings_RectMode(CP_POSITION_CENTER);

    // FULLSCREEN MODE =========================================================
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText("Fullscreen Mode", center_x - (padding_x / 2), slider_y + padding_y);


    if (settings_is_mouse_over(mouse_x, mouse_y, fullscreen_button))
    {
        if (clicked)
        {
            isFullscreen ? CP_System_SetWindowSize(1600, 900) : CP_System_Fullscreen();

            center_x = (float)CP_System_GetWindowWidth() / 2.0f;
            volume_button.x = center_x;
            fullscreen_button.x = center_x + (padding_x * 2);
            back_button.x = center_x;
            back_button.y = (float)CP_System_GetWindowHeight() - 100.0f;

            isFullscreen = isFullscreen ? 0 : 1;
        }
    }
    
    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
    isFullscreen ? CP_Settings_Fill(fullscreen_button.baseColor) : CP_Settings_NoFill();
    CP_Graphics_DrawRect(fullscreen_button.x, fullscreen_button.y, fullscreen_button.width, fullscreen_button.height);
    // =========================================================================


    if (settings_is_mouse_over(mouse_x, mouse_y, back_button))
    {
        CP_Settings_Fill(back_button.hoverColor);
        if (clicked)
        {
            CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
        }
    }
    else
    {
        CP_Settings_Fill(back_button.baseColor);
    }
    CP_Graphics_DrawRect(back_button.x , back_button.y, back_button.width, back_button.height);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText(back_button.label, back_button.x, back_button.y);
}

void settings_exit(void)
{
    save_settings();
}

//The icon pauses the match , Settings is a page inside the pause menu
static bool gamePaused = false;
static bool showMatchSettings = false;
static CP_Image gameSettingsIcon = NULL;
static CP_Image pausedMatchImage = NULL;
static button matchSettingsButton = {};
static button matchMenuButton = {};
static button matchResumeButton = {};
static button matchOpenSettingsButton = {};
static button matchBackButton = {};
static button matchVolumeDown = {};
static button matchVolumeUp = {};
static button matchFullscreenButton = {};

//Calculate positions again each frame so the controls follow the window size
static void setupGameMenuButtons(void)
{
    float width = (float)CP_System_GetWindowWidth();
    float height = (float)CP_System_GetWindowHeight();
    float size = height / 20.0f;
    if (size < 32.0f) size = 32.0f;
    if (size > 56.0f) size = 56.0f;
    matchSettingsButton.label = "";
    matchSettingsButton.x = width - (width / 100.0f) - size / 2.0f;
    matchSettingsButton.y = size / 2.0f + 8.0f;
    matchSettingsButton.width = matchSettingsButton.height = size;
    matchMenuButton.label = "MAIN MENU";
    matchMenuButton.width = size * 4.2f;
    matchMenuButton.height = size;
    matchMenuButton.x = width / 2.0f;
    matchMenuButton.y = height * 0.66f;
    matchOpenSettingsButton.label = "SETTINGS";
    matchOpenSettingsButton.x = width / 2.0f;
    matchOpenSettingsButton.y = height * 0.54f;
    matchOpenSettingsButton.width = size * 4.2f;
    matchOpenSettingsButton.height = size;
    matchBackButton.label = "BACK";
    matchBackButton.x = width / 2.0f;
    matchBackButton.y = height * 0.70f;
    matchBackButton.width = size * 4.2f;
    matchBackButton.height = size;
    matchVolumeDown.label = "-";
    matchVolumeUp.label = "+";
    matchVolumeDown.x = width / 2.0f - size * 1.7f;
    matchVolumeUp.x = width / 2.0f + size * 1.7f;
    matchVolumeDown.y = matchVolumeUp.y = height * 0.46f;
    matchVolumeDown.width = matchVolumeUp.width = size;
    matchVolumeDown.height = matchVolumeUp.height = size;
    matchFullscreenButton.label = "FULLSCREEN";
    if (isFullscreen == 1) matchFullscreenButton.label = "WINDOWED";
    matchFullscreenButton.x = width / 2.0f;
    matchFullscreenButton.y = height * 0.58f;
    matchFullscreenButton.width = size * 4.2f;
    matchFullscreenButton.height = size;
    matchResumeButton.label = "RESUME";
    matchResumeButton.x = width / 2.0f;
    matchResumeButton.y = height * 0.42f;
    matchResumeButton.width = size * 4.2f;
    matchResumeButton.height = size;
}

static bool mouseInsideGameMenuButton(button currentButton)
{
    float x = CP_Input_GetMouseX();
    float y = CP_Input_GetMouseY();
    return x >= currentButton.x - currentButton.width / 2.0f &&
           x <= currentButton.x + currentButton.width / 2.0f &&
           y >= currentButton.y - currentButton.height / 2.0f &&
           y <= currentButton.y + currentButton.height / 2.0f;
}

//Draw only , mouse presses are checked in game_menu_update
static void drawGameMenuButton(button currentButton)
{
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_NoStroke();
    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
    if (mouseInsideGameMenuButton(currentButton) == true)
    {
        CP_Settings_Fill(CP_Color_Create(205, 199, 167, 255));
    }
    CP_Graphics_DrawRect(currentButton.x, currentButton.y, currentButton.width, currentButton.height);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_TextSize(currentButton.height * 0.36f);
    CP_Settings_Fill(CP_Color_Create(35, 25, 25, 255));
    CP_Font_DrawText(currentButton.label, currentButton.x, currentButton.y);
}

void game_menu_draw(void)
{
    setupGameMenuButtons();
    //A light background keeps the supplied black icon visible
    drawGameMenuButton(matchSettingsButton);
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(gameSettingsIcon, matchSettingsButton.x, matchSettingsButton.y,
                  matchSettingsButton.width * 0.82f, matchSettingsButton.height * 0.82f, 255);
}

static void drawPausedMatch(void)
{
    float width = (float)CP_System_GetWindowWidth();
    float height = (float)CP_System_GetWindowHeight();
    CP_Graphics_ClearBackground(CP_Color_Create(43, 23, 23, 255));
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(pausedMatchImage, width / 2.0f, height / 2.0f, width, height, 255);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_NoStroke();
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 170));
    CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height);
    float panelWidth = width * 0.40f;
    if (panelWidth < 300.0f) panelWidth = 300.0f;
    if (panelWidth > width * 0.92f) panelWidth = width * 0.92f;
    CP_Settings_Fill(CP_Color_Create(66, 39, 39, 255));
    CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, panelWidth, height * 0.62f);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
    CP_Settings_TextSize(height / 22.0f);
    if (showMatchSettings == true)
    {
        CP_Font_DrawText("SETTINGS", width / 2.0f, height * 0.30f);
        CP_Settings_TextSize(height / 40.0f);
        CP_Font_DrawText("Volume", width / 2.0f, height * 0.39f);
        char text[32];
        sprintf_s(text, 32, "%d%%", volume_level);
        CP_Font_DrawText(text, width / 2.0f, height * 0.46f);
        drawGameMenuButton(matchVolumeDown);
        drawGameMenuButton(matchVolumeUp);
        drawGameMenuButton(matchFullscreenButton);
        drawGameMenuButton(matchBackButton);
    }
    else
    {
        CP_Font_DrawText("GAME PAUSED", width / 2.0f, height * 0.30f);
        drawGameMenuButton(matchResumeButton);
        drawGameMenuButton(matchOpenSettingsButton);
        drawGameMenuButton(matchMenuButton);
    }
    game_menu_draw();
}

static void closeGamePause(void)
{
    gamePaused = false;
    showMatchSettings = false;
    CP_Image_Free(pausedMatchImage);
    pausedMatchImage = NULL;
    save_settings();
}

void game_menu_init(void)
{
    gamePaused = false;
    showMatchSettings = false;
    if (gameSettingsIcon == NULL)
    {
        gameSettingsIcon = CP_Image_Load("Assets/UI/Settings_Icon.png");
    }
}

bool game_menu_update(void)
{
    setupGameMenuButtons();
    bool clicked = CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) != 0;
    if (gamePaused == false)
    {
        if (clicked == false || mouseInsideGameMenuButton(matchSettingsButton) == false)
        {
            return false;
        }
        pausedMatchImage = CP_Image_Screenshot(0, 0, CP_System_GetWindowWidth(), CP_System_GetWindowHeight());
        gamePaused = true;
        drawPausedMatch();
        return true;
    }

    //Draw the frozen match while all chess and card updates are skipped
    drawPausedMatch();
    if (clicked == true && mouseInsideGameMenuButton(matchSettingsButton) == true)
    {
        closeGamePause();
        return true; //Do not let the closing click also hit a game button
    }
    if (CP_Input_KeyTriggered(KEY_ESCAPE) != 0)
    {
        if (showMatchSettings == true)
        {
            showMatchSettings = false; //Escape from Settings returns to the pause menu
            save_settings();
        }
        else
        {
            closeGamePause();
        }
        return true;
    }
    if (clicked == false)
    {
        return true;
    }

    if (showMatchSettings == false)
    {
        if (mouseInsideGameMenuButton(matchResumeButton) == true)
        {
            closeGamePause();
        }
        else if (mouseInsideGameMenuButton(matchOpenSettingsButton) == true)
        {
            showMatchSettings = true;
        }
        else if (mouseInsideGameMenuButton(matchMenuButton) == true)
        {
            closeGamePause();
            CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
        }
    }
    else
    {
        if (mouseInsideGameMenuButton(matchBackButton) == true)
        {
            showMatchSettings = false; //Keep the match paused when leaving Settings
            save_settings();
        }
        else if (mouseInsideGameMenuButton(matchVolumeDown) == true)
        {
            volume_level -= 10;
            if (volume_level < 0) volume_level = 0;
        }
        else if (mouseInsideGameMenuButton(matchVolumeUp) == true)
        {
            volume_level += 10;
            if (volume_level > 100) volume_level = 100;
        }
        else if (mouseInsideGameMenuButton(matchFullscreenButton) == true)
        {
            if (isFullscreen == 0)
            {
                CP_System_Fullscreen();
                isFullscreen = 1;
            }
            else
            {
                CP_System_SetWindowSize(1600, 900);
                isFullscreen = 0;
            }
        }
        CP_Sound_SetGroupVolume(CP_SOUND_GROUP_MUSIC, (float)volume_level / 100.0f);
    }
    return true;
}

void game_menu_exit(void)
{
    closeGamePause();
    CP_Image_Free(gameSettingsIcon);
    gameSettingsIcon = NULL;
}

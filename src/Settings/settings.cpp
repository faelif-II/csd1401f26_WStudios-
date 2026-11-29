//---------------------------------------------------------
// file:    settings.cpp
// author:  Richard/Alif
// email:   marzanrichardpaul.p@digipen.edu/alifasyraaf.b@digipen.edu
//
// brief:   Control the general game settings such as noise level.
//          Draws the settings/pause menu as well.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


#include "cprocessing.h"
#include "settings.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include "../SFX/sfx.h"
#include <cstdio>
#include <cstring>

CP_Font custom_font;

int music_volume_level = 100;
int sound_effects_volume_level = 100;
int isFullscreen = 0;

button back_button, music_button, sound_effects_button;

float center_x;
float text_size = 35.0f;
float char_ratio = 0.55f;
float padding_x = 60.0f;
float padding_y = 60.0f;

void load_settings(void)
{
    FILE* file;
    music_volume_level = 100;
    sound_effects_volume_level = 100;
    if (fopen_s(&file, "config.txt", "r") == 0)
    {
        fscanf_s(file, "Music Volume Level = %d\n", &music_volume_level);
        if (music_volume_level < 0) music_volume_level = 0;
        if (music_volume_level > 100) music_volume_level = 100;

        fscanf_s(file, "Sound Effects Volume Level = %d\n", &sound_effects_volume_level);
        if (sound_effects_volume_level < 0) sound_effects_volume_level = 0;
        if (sound_effects_volume_level > 100) sound_effects_volume_level = 100;
        fclose(file);
    }
    else
    {
        isFullscreen = 0;
    }
}

void save_settings(void)
{
    FILE* file;
    if (fopen_s(&file, "config.txt", "w") == 0)
    {
        fprintf(file, "Music Volume Level = %d\n", music_volume_level);
        fprintf(file, "Sound Effects Volume Level = %d\n", sound_effects_volume_level);
        fclose(file);
    }
}

void settings_init(void)
{
    custom_font = CP_Font_Load("Assets/Fonts/LilitaOne-Regular.ttf");

    center_x = (float)CP_System_GetWindowWidth() / 2.0f;
    float button_text_size = 35.0f;

    CP_Color base_color = CP_Color_Create(70, 70, 75, 255);
    CP_Color hover_color = CP_Color_Create(100, 150, 200, 255);
    CP_Color back_hover_color = CP_Color_Create(200, 100, 100, 255);

    music_button.x = center_x;
    music_button.y = 280.0f;
    music_button.height = button_text_size + padding_y;
    music_button.baseColor = base_color;
    music_button.hoverColor = hover_color;

    sound_effects_button.x = center_x;
    sound_effects_button.y = 450.0f;
    sound_effects_button.height = button_text_size + padding_y;
    sound_effects_button.baseColor = base_color;
    sound_effects_button.hoverColor = hover_color;

    back_button.label = (char*)"Back to Menu";
    back_button.x = center_x;
    back_button.y = (float)CP_System_GetWindowHeight() - 100.0f;
    back_button.height = button_text_size + padding_y;
    back_button.baseColor = base_color;
    back_button.hoverColor = back_hover_color;
}

//Use the same volume slider on the Settings page and inside the paused match
static int settingsVolumeSlider(const char* label, int volume, float x, float y, CP_SOUND_GROUP group)
{
    float sliderWidth = 300.0f;
    float sliderHeight = 30.0f;
    float left = x - sliderWidth / 2.0f;
    float top = y - sliderHeight / 2.0f;
    float mouseX = CP_Input_GetMouseX();
    float mouseY = CP_Input_GetMouseY();

    //Holding the mouse inside the slider changes only this sound group's volume
    if (CP_Input_MouseDown(MOUSE_BUTTON_LEFT) != 0 &&
        mouseX >= left && mouseX <= left + sliderWidth &&
        mouseY >= top && mouseY <= top + sliderHeight)
    {
        volume = (int)((mouseX - left) / sliderWidth * 100.0f);
        CP_Sound_SetGroupVolume(group, (float)volume / 100.0f);
    }

    char text[64];
    sprintf_s(text, 64, "%s: %d%%", label, volume);
    CP_Settings_NoStroke();
    CP_Settings_TextSize(text_size);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText(text, x, y - 40.0f);
    CP_Settings_RectMode(CP_POSITION_CORNER);
    CP_Settings_Fill(CP_Color_Create(70, 70, 75, 255));
    CP_Graphics_DrawRect(left, top, sliderWidth, sliderHeight);
    CP_Settings_Fill(CP_Color_Create(200, 200, 200, 255));
    CP_Graphics_DrawRect(left, top, sliderWidth * volume / 100.0f, sliderHeight);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    return volume; //Save this returned value in the matching volume variable
}

void settings_update(void)
{
    CP_Graphics_ClearBackground(CP_Color_Create(43, 23, 23, 255));
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_RectMode(CP_POSITION_CENTER);

    CP_Settings_TextSize(70.0f);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText("SETTINGS", (float)CP_System_GetWindowWidth() / 2.0f, 150.0f);

    back_button.width = (float)strlen(back_button.label) * (text_size * char_ratio) + padding_x;

    float mouse_x = CP_Input_GetMouseX();
    float mouse_y = CP_Input_GetMouseY();
    int clicked = (int)CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT);

    CP_Settings_TextSize(text_size);

    music_volume_level = settingsVolumeSlider("Music Volume", music_volume_level,
        center_x, music_button.y, CP_SOUND_GROUP_MUSIC);
    sound_effects_volume_level = settingsVolumeSlider("Sound Effects Volume", sound_effects_volume_level,
        center_x, sound_effects_button.y, CP_SOUND_GROUP_SFX);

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
    CP_Graphics_DrawRect(back_button.x, back_button.y, back_button.width, back_button.height);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText(back_button.label, back_button.x, back_button.y);
}

void settings_exit(void)
{
    save_settings();
    CP_Font_Free(custom_font);
    custom_font = NULL;
}

//The icon pauses the match , Settings is a page inside the pause menu
static bool gamePaused = false;
static bool showMatchSettings = false;
static bool showMainMenuConfirmation = false;
static CP_Image gameSettingsIcon = NULL;
static CP_Image pausedMatchImage = NULL;
static CP_Font matchSettingsFont = NULL; //Use the same font as the Settings page
struct PauseButtons
{
    button icon;
    button mainMenu;
    button resume;
    button settings;
    button back;
    button yes;
    button no;
};

static PauseButtons pauseButtons;

//Draw only , mouse presses are checked in settingButtonHandler
static void drawGameMenuButton(button currentButton, float fontSize, bool settingsStyle = false)
{
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
    CP_Settings_StrokeWeight(5.0f);
    CP_Color baseColor = CP_Color_Create(246, 240, 201, 255);
    CP_Color hoverColor = CP_Color_Create(205, 199, 167, 255);
    CP_Color textColor = CP_Color_Create(35, 25, 25, 255);
    //The Settings back button uses the same colours as the actual Settings page
    if (settingsStyle == true)
    {
        baseColor = CP_Color_Create(70, 70, 75, 255);
        hoverColor = CP_Color_Create(200, 100, 100, 255);
        textColor = CP_Color_Create(255, 255, 255, 255);
    }
    CP_Settings_Fill(baseColor);
    if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), currentButton))
    {
        CP_Settings_Fill(hoverColor);
    }
    CP_Graphics_DrawRect(currentButton.x, currentButton.y, currentButton.width, currentButton.height);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_TextSize(fontSize);
    CP_Settings_Fill(textColor);
    CP_Font_DrawText(currentButton.label, currentButton.x, currentButton.y);
}

void game_menu_draw(void)
{
    drawGameMenuButton(pauseButtons.icon, text_size);
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(gameSettingsIcon, pauseButtons.icon.x, pauseButtons.icon.y, pauseButtons.icon.width * 0.82f, pauseButtons.icon.height * 0.82f, 255);
}

static void settingPanel(void)
{
    float width = (float)CP_System_GetWindowWidth();
    float height = (float)CP_System_GetWindowHeight();
    CP_Graphics_ClearBackground(CP_Color_Create(43, 23, 23, 255));
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(pausedMatchImage, width / 2.0f, height / 2.0f, width, height, 255);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    //CP_Settings_NoStroke();
    CP_Settings_Fill(CP_Color_Create(0, 0, 0, 170));
    CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, width, height);
    float panelWidth = width * 0.40f;
    if (panelWidth < 300.0f) panelWidth = 300.0f;
    if (panelWidth > width * 0.92f) panelWidth = width * 0.92f;
    CP_Settings_Fill(CP_Color_Create(43, 23, 23, 255));
    CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, panelWidth, height * 0.62f);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
    CP_Settings_TextSize(height / 22.0f);
    if (showMainMenuConfirmation == true)
    {
        CP_Settings_TextSize(80.0f);
        CP_Font_DrawText("ARE YOU SURE?", width / 2.0f, height * 0.30f);
        CP_Settings_TextSize(32.0f);
        CP_Font_DrawText("RETURN TO MAIN MENU", width / 2.0f, height * 0.48f);
        //Font size for Yes/No Comfirmation buttons 
        const float confirmationFontSize = 40.0f;
        drawGameMenuButton(pauseButtons.yes, confirmationFontSize);
        drawGameMenuButton(pauseButtons.no, confirmationFontSize);
    }
    else if (showMatchSettings == true)
    {
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        CP_Settings_TextSize(75.0f);
        CP_Font_DrawText("SETTINGS", width / 2.0f, height * 0.30f);
        music_volume_level = settingsVolumeSlider("Music Volume", music_volume_level,
            width / 2.0f, height * 0.44f, CP_SOUND_GROUP_MUSIC);
        sound_effects_volume_level = settingsVolumeSlider("Sound Effects Volume", sound_effects_volume_level,
            width / 2.0f, height * 0.58f, CP_SOUND_GROUP_SFX);
        drawGameMenuButton(pauseButtons.back, text_size, true);
    }
    else
    {
        CP_Settings_TextSize(80.0f);
        CP_Font_DrawText("GAME PAUSED", width / 2.0f, height * 0.30f);
        //Adjust font size for Resume , Settings , Menu 
        const float pauseMenuFontSize = 50.0f;
        drawGameMenuButton(pauseButtons.resume, pauseMenuFontSize);
        drawGameMenuButton(pauseButtons.settings, pauseMenuFontSize);
        drawGameMenuButton(pauseButtons.mainMenu, pauseMenuFontSize);
    }


}

static void closeGamePause(void)
{
    gamePaused = false;
    showMatchSettings = false;
    showMainMenuConfirmation = false;
    CP_Image_Free(pausedMatchImage);
    pausedMatchImage = NULL;
    save_settings();
}

void game_menu_init(void)
{
    gamePaused = false;
    showMatchSettings = false;
    showMainMenuConfirmation = false;
    gameSettingsIcon = CP_Image_Load("Assets/UI/Settings_Icon.png");
    matchSettingsFont = CP_Font_Load("Assets/Fonts/LilitaOne-Regular.ttf");
}



bool settingButtonHandler(void)
{
    CP_Font_Set(matchSettingsFont);

    //Place the buttons for this frame
    float width = (float)CP_System_GetWindowWidth();
    float height = (float)CP_System_GetWindowHeight();
    float size = height / 12.5f;

    pauseButtons.icon.label = "";
    pauseButtons.icon.x = width - (width / 100.0f) - size / 2.0f;
    pauseButtons.icon.y = size / 2.0f + 8.0f;
    pauseButtons.icon.width = pauseButtons.icon.height = size;

    pauseButtons.mainMenu.label = "MAIN MENU";
    pauseButtons.mainMenu.width = size * 4.2f;
    pauseButtons.mainMenu.height = size;
    pauseButtons.mainMenu.x = width / 2.0f;
    pauseButtons.mainMenu.y = height * 0.66f;

    pauseButtons.settings.label = "SETTINGS";
    pauseButtons.settings.x = width / 2.0f;
    pauseButtons.settings.y = height * 0.54f;
    pauseButtons.settings.width = size * 4.2f;
    pauseButtons.settings.height = size;

    pauseButtons.back.label = "Back to Pause";
    pauseButtons.back.x = width / 2.0f;
    pauseButtons.back.y = height * 0.70f;
    pauseButtons.back.width = (float)strlen(pauseButtons.back.label) * (text_size * char_ratio) + padding_x;
    pauseButtons.back.height = text_size + padding_y;

    pauseButtons.resume.label = "RESUME";
    pauseButtons.resume.x = width / 2.0f;
    pauseButtons.resume.y = height * 0.42f;
    pauseButtons.resume.width = size * 4.2f;
    pauseButtons.resume.height = size;

    pauseButtons.yes.label = "YES";
    pauseButtons.yes.x = width / 2.0f - size * 1.2f;
    pauseButtons.yes.y = height * 0.58f;
    pauseButtons.yes.width = size * 2.0f;
    pauseButtons.yes.height = size;

    pauseButtons.no.label = "NO";
    pauseButtons.no.x = width / 2.0f + size * 1.2f;
    pauseButtons.no.y = height * 0.58f;
    pauseButtons.no.width = size * 2.0f;
    pauseButtons.no.height = size;

    bool clicked = CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) != 0;
    if ((CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) && IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), pauseButtons.icon)) || CP_Input_KeyTriggered(KEY_ESCAPE) || CP_Input_KeyTriggered(KEY_Q))
    {
        Play_SFX(SFX_CLICKED);
        if (gamePaused)
        {
            closeGamePause();
            return true; //Keep the closing press inside the menu
        }

        pausedMatchImage = CP_Image_Screenshot(0, 0, CP_System_GetWindowWidth(), CP_System_GetWindowHeight());
        gamePaused = true;
    }
    else if (!gamePaused)
    {
        return false; //Let the match run
    }
    else if (clicked)
    {
        Play_SFX(SFX_CLICKED);
        if (showMainMenuConfirmation)
        {
            if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), pauseButtons.yes))
            {
                closeGamePause();
                CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
            }
            else if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), pauseButtons.no))
            {
                showMainMenuConfirmation = false;
            }
        }
        else if (showMatchSettings)
        {
            if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), pauseButtons.back))
            {
                showMatchSettings = false;
                save_settings();
            }
        }
        else
        {
            if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), pauseButtons.resume))
            {
                closeGamePause();
            }
            else if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), pauseButtons.settings))
            {
                showMatchSettings = true;
            }
            else if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), pauseButtons.mainMenu))
            {
                showMainMenuConfirmation = true;
            }
        }
    }

    if (gamePaused)
    {
        settingPanel(); //Draw the current page every paused frame
    }
    return true;
}

void game_menu_exit(void)
{
    closeGamePause();
    CP_Image_Free(gameSettingsIcon);
    CP_Font_Free(matchSettingsFont);
}

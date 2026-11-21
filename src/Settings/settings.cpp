#include "cprocessing.h"
#include "settings.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include <cstdio>
#include <cstring>

CP_Font custom_font;
static CP_Image settingsBackground = NULL;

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
    settingsBackground = CP_Image_Load("Assets/Background/Background_settings.png");
    custom_font = CP_Font_Load("Assets/Exo2-Regular.ttf");
    CP_Font_Set(custom_font);
    CP_System_SetWindowTitle("Settings");
    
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
    

    CP_Graphics_ClearBackground(CP_Color_Create(30, 45, 45, 255));
    CP_Settings_ImageMode(CP_POSITION_CENTER);
    CP_Image_Draw(settingsBackground,
                  (float)CP_System_GetWindowWidth() / 2.0f,
                  (float)CP_System_GetWindowHeight() / 2.0f,
                  (float)CP_System_GetWindowWidth(),
                  (float)CP_System_GetWindowHeight(), 255);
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
    CP_Graphics_DrawRect(back_button.x , back_button.y, back_button.width, back_button.height);
    CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
    CP_Font_DrawText(back_button.label, back_button.x, back_button.y);
}

void settings_exit(void)
{
    save_settings();
    CP_Image_Free(settingsBackground);
    settingsBackground = NULL;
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
static button matchSettingsButton = {};
static button matchMenuButton = {};
static button matchResumeButton = {};
static button matchOpenSettingsButton = {};
static button matchBackButton = {};
static button matchYesButton = {};
static button matchNoButton = {};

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
    matchBackButton.label = "Back to Pause";
    matchBackButton.x = width / 2.0f;
    matchBackButton.y = height * 0.70f;
    matchBackButton.width = (float)strlen(matchBackButton.label) * (text_size * char_ratio) + padding_x;
    matchBackButton.height = text_size + padding_y;
    matchResumeButton.label = "RESUME";
    matchResumeButton.x = width / 2.0f;
    matchResumeButton.y = height * 0.42f;
    matchResumeButton.width = size * 4.2f;
    matchResumeButton.height = size;
    matchYesButton.label = "YES";
    matchYesButton.x = width / 2.0f - size * 1.2f;
    matchYesButton.y = height * 0.58f;
    matchYesButton.width = size * 2.0f;
    matchYesButton.height = size;
    matchNoButton.label = "NO";
    matchNoButton.x = width / 2.0f + size * 1.2f;
    matchNoButton.y = height * 0.58f;
    matchNoButton.width = size * 2.0f;
    matchNoButton.height = size;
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
static void drawGameMenuButton(button currentButton, bool settingsStyle = false)
{
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Settings_NoStroke();
    CP_Color baseColor = CP_Color_Create(246, 240, 201, 255);
    CP_Color hoverColor = CP_Color_Create(205, 199, 167, 255);
    CP_Color textColor = CP_Color_Create(35, 25, 25, 255);
    float fontSize = currentButton.height * 0.36f;
    //The Settings back button uses the same colours as the actual Settings page
    if (settingsStyle == true)
    {
        baseColor = CP_Color_Create(70, 70, 75, 255);
        hoverColor = CP_Color_Create(200, 100, 100, 255);
        textColor = CP_Color_Create(255, 255, 255, 255);
        fontSize = text_size;
    }
    CP_Settings_Fill(baseColor);
    if (mouseInsideGameMenuButton(currentButton) == true)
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
    CP_Settings_Fill(CP_Color_Create(43, 23, 23, 255));
    CP_Graphics_DrawRect(width / 2.0f, height / 2.0f, panelWidth, height * 0.62f);
    CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);
    CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
    CP_Settings_TextSize(height / 22.0f);
    if (showMainMenuConfirmation == true)
    {
        CP_Font_DrawText("ARE YOU SURE?", width / 2.0f, height * 0.40f);
        CP_Settings_TextSize(height / 35.0f);
        CP_Font_DrawText("RETURN TO MAIN MENU", width / 2.0f, height * 0.48f);
        drawGameMenuButton(matchYesButton);
        drawGameMenuButton(matchNoButton);
    }
    else if (showMatchSettings == true)
    {
        CP_Font_Set(matchSettingsFont);
        CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
        CP_Settings_TextSize(70.0f);
        CP_Font_DrawText("SETTINGS", width / 2.0f, height * 0.30f);
        music_volume_level = settingsVolumeSlider("Music Volume", music_volume_level,
                                                 width / 2.0f, height * 0.44f, CP_SOUND_GROUP_MUSIC);
        sound_effects_volume_level = settingsVolumeSlider("Sound Effects Volume", sound_effects_volume_level,
                                                         width / 2.0f, height * 0.58f, CP_SOUND_GROUP_SFX);
        drawGameMenuButton(matchBackButton, true);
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
    setupGameMenuButtons();
    if (gameSettingsIcon == NULL)
    {
        gameSettingsIcon = CP_Image_Load("Assets/UI/Settings_Icon.png");
    }
    if (matchSettingsFont == NULL)
    {
        matchSettingsFont = CP_Font_Load("Assets/Exo2-Regular.ttf");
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
        if (showMainMenuConfirmation == true)
        {
            showMainMenuConfirmation = false; //Escape returns to the pause menu
        }
        else if (showMatchSettings == true)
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

    if (showMainMenuConfirmation == true)
    {
        if (mouseInsideGameMenuButton(matchYesButton) == true)
        {
            closeGamePause();
            CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
        }
        else if (mouseInsideGameMenuButton(matchNoButton) == true)
        {
            showMainMenuConfirmation = false;
        }
    }
    else if (showMatchSettings == false)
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
            showMainMenuConfirmation = true;
        }
    }
    else if (mouseInsideGameMenuButton(matchBackButton) == true)
    {
        showMatchSettings = false; //Keep the match paused when leaving Settings
        save_settings();
    }
    return true;
}

void game_menu_exit(void)
{
    closeGamePause();
    CP_Image_Free(gameSettingsIcon);
    gameSettingsIcon = NULL;
    CP_Font_Free(matchSettingsFont);
    matchSettingsFont = NULL;
}

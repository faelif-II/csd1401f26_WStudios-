#include "cprocessing.h"
#include "settings.h"
#include "../MainMenu/mainmenu.h"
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

int settings_is_mouse_over(float mouse_x, float mouse_y, button button)
{
    float half_w = button.width / 2.0f;
    float half_h = button.height / 2.0f;
    return (mouse_x >= button.x - half_w && mouse_x <= button.x + half_w && mouse_y >= button.y - half_h && mouse_y <= button.y + half_h);
}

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
            isFullscreen ? CP_System_SetWindowSize(1920, 1080) : CP_System_Fullscreen();

            center_x = (float)CP_System_GetWindowWidth() / 2.0f;
            volume_button.x = center_x;
            fullscreen_button.x = center_x + (padding_x * 2);
            back_button.x = center_x;
            back_button.y = (float)CP_System_GetWindowHeight() - 100.0f;

            isFullscreen = isFullscreen ? 0 : 1;
        }
    }
    
    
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

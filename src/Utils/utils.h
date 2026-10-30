#pragma once
#include "cprocessing.h"

typedef struct button
{
    const char* label;
    float x, y;
    float width, height;
    CP_Color baseColor;
    CP_Color hoverColor;
} button;

int settings_is_mouse_over(float mouse_x, float mouse_y, button button);
int IsMouseOverButton(float mouseX, float mouseY, button btn);
int DrawButton(float mouseX, float mouseY, button btn);

void DrawHeart(float size, float posX, float posY);
void DrawHealth(int health, int posX, int posY);
void basicFrameRateCounter();

int hand_hover(float hand_x, float hand_y, float hand_w, float hand_h, float mouse_x, float mouse_y);
int card_selection(float card_x, float card_y, float card_w, float card_h, float mouse_x, float mouse_y);
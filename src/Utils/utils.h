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

void DrawHeart(float size, float posX, float posY);
void DrawHealth(int health, int posX, int posY);
void basicFrameRateCounter();

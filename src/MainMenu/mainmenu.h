#pragma once

#define NUM_BUTTONS 3

typedef struct Button
{
    const char* label;
    float x, y;
    float width, height;
    CP_Color baseColor;
    CP_Color hoverColor;
};

void main_menu_init(void);
void main_menu_update(void);
void main_menu_exit(void);

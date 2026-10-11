#pragma once

#define NUM_BUTTONS 4

typedef struct button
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

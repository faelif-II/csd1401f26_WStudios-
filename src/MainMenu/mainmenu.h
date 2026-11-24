#pragma once

#define MENU_NUM_BUTTONS 5

typedef enum MainMenuBGs
{
    MAINMENU_SPLASHSCREEN,
    MAINMENU_TITLE1,
    MAINMENU_TITLE2,
    MAINMENU_BUTTON,
    MAINMENU_TOTALCOUNT
};

extern int isDifficultyTriggered;
extern CP_Image bgMainMenu[MAINMENU_TOTALCOUNT];

void main_menu_init(void);
void main_menu_update(void);
void main_menu_exit(void);

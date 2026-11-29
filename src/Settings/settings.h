//---------------------------------------------------------
// file:    settings.h
// author:  Richard/Alif
// email:   marzanrichardpaul.p@digipen.edu/alifasyraaf.b@digipen.edu
//
// brief:   Contains the declaration of functions used in
//			general game settings such as volume and menus.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//--------------------------------------------------------- 

#pragma once

extern int music_volume_level;
extern int sound_effects_volume_level;
extern int isFullscreen;

void load_settings(void);
void save_settings(void);
void settings_init(void);
void settings_update(void);
void settings_exit(void);

//The icon opens a pause menu , Settings returns to the paused match
void game_menu_init(void);
bool settingButtonHandler(void); //True means the game should skip the rest of this frame
void game_menu_draw(void);
void game_menu_exit(void);

#pragma once

extern int volume_level;
extern int isFullscreen;

void load_settings(void);
void save_settings(void);
void settings_init(void);
void settings_update(void);
void settings_exit(void);
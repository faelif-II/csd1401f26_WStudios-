#pragma once

struct bot_state
{
    int difficulty;
    int lives;
    int action_timer;
};

extern bot_state bot;

void bot_init(int difficulty_level);
void bot_place_king(void);
void bot_update(void);
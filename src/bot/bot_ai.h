//---------------------------------------------------------
// file:     bot_ai.h
// author:   Richard
// email:    marzanrichardpaul.p@digipen.edu	       
//
// brief:    Main declaration for functions and variables
//           used in bot AI.
//           Bot AI is called in single player mode and is
//           used for all 3 difficulties.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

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
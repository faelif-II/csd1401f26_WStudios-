//---------------------------------------------------------
// file:     game.h
// author:   Haizal
// email:    haizal.chew@digipen.edu					       
//
// brief:    Main declaration for functions and variables
//           used in single player mode.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#pragma once

extern int isPlayingAgainstBot;

void game_init(void);
void game_update(void);
void game_exit(void);
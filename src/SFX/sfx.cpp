//---------------------------------------------------------
// file:    sfx.cpp
// author:  Haizal
// email:   haizal.chew@digipen.edu
//
// brief:   Controls all sounds and music for the game.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


#include "CProcessing.h"
#include "sfx.h"

const char* SFXPath[] = {
    "Assets/Sounds/card-place-1.ogg",
    "Assets/Sounds/card-place-2.ogg",
    "Assets/Sounds/card-place-3.ogg",
    "Assets/Sounds/card-place-4.ogg",
    "Assets/Sounds/blackjackwin-1.mp3",
    "Assets/Sounds/blackjacklose-1.mp3",
    "Assets/Sounds/card-sell.mp3",
    "Assets/Sounds/chess-place1.wav",
    "Assets/Sounds/chess-place2.wav",
    "Assets/Sounds/extraturn.mp3",
    "Assets/Sounds/swap.mp3",
    "Assets/Sounds/fireball.mp3",
    "Assets/Sounds/change-piece.wav",
    "Assets/Sounds/button-clicked.ogg",
    "Assets/Sounds/switch-turn.ogg",
    "Assets/Sounds/game-lose.mp3",
    "Assets/Sounds/game-win.mp3"
};

CP_Sound SFX[SFX_MAXAMOUNT];

CP_Sound background_music;

void Init_SFX()
{
    for (int i = 0; i < SFX_MAXAMOUNT; i++)
    {
        SFX[i] = CP_Sound_Load(SFXPath[i]);
    }

    background_music = CP_Sound_LoadMusic("Assets/background-music.mp3");
}

void Init_BackgroundMusic()
{
    CP_Sound_PlayMusic(background_music);
}

void Play_SFX(SFX_TYPE type)
{
    CP_Sound_Play(SFX[type]);
}

void Exit_SFX()
{
    for (int i = 0; i < SFX_MAXAMOUNT; i++)
    {
        CP_Sound_Free(SFX[i]);
    }

    CP_Sound_Free(background_music);
}
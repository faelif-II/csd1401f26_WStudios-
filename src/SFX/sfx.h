//---------------------------------------------------------
// file:    sfx.h
// author:  Haizal
// email:   haizal.chew@digipen.edu
//
// brief:   Contains declaration of functions used for
//          all sound effects.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#pragma once
enum SFX_TYPE {
    BJSFX_PLACE1,
    BJSFX_PLACE2,
    BJSFX_PLACE3,
    BJSFX_PLACE4,
    BJSFX_WIN,
    BJSFX_LOSE,
    BJSFX_SELL,
    CHESSSFX_PLACE1,
    CHESSSFX_PLACE2,
    CARDSFX_EXTRATURN,
    CARDSFX_SWAP,
    CARDSFX_FIREBALL,
    CARDSFX_CHANGE,
    SFX_CLICKED,
    SFX_SWITCHTURN,
    SFX_GAMELOSE,
    SFX_GAMEWIN,
    SFX_MAXAMOUNT
};

void Init_SFX();
void Init_BackgroundMusic();
void Play_SFX(SFX_TYPE type);
void Exit_SFX();
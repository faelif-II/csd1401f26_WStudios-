//---------------------------------------------------------
// file:    gamemechanics.h
// author:  Haizal
// email:   haizal.chew@digipen.edu
//
// brief:   Contains the declaration of functions used in
//			the game mechanics.
//			Contains the control for the win/lose screen.
//          Also draws the Bot(Liv) Character onto
//          the screen as well controls the player interactivity
//          to it.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#pragma once

enum CharacterFaceExpressions
{
	FACE_NATURAL,
	FACE_SHOCK,
	FACE_CLOSED,
	FACE_MAXAMOUNT
};

enum CharacterMouthExpressions
{
	MOUTH_CLOSED,
	MOUTH_OPEN,
	MOUTH_SHOCK,
	MOUTH_SMILE,
	MOUTH_MAXAMOUNT
};

extern int isTakeDamage;

void DrawWinLoseScreen(EVENT_WINSTATE gameEvent, int* retryWasClicked, int* mainMenuWasClicked);
void DrawGameMessages();
void ResetGameMessageTrigger();

void InitEnemyProfile();
void ExitEnemyProfile();
void DrawEnemyProfile(CharacterFaceExpressions facialExpression, CharacterMouthExpressions mouthExpression);
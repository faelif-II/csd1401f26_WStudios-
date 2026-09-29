#pragma once
#include "hexagons.h"

enum CHARACTER_TYPE
{
	PLAYER,
	ENEMY
};

typedef struct CharacterData {
	Hex hexLocation;
	int Health;
	int MovementSteps;
	int ActionsAmount;
	CHARACTER_TYPE charType;
	char name[30];
};

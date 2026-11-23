#pragma once

typedef enum CharacterFaceExpressions
{
	FACE_NATURAL,
	FACE_SHOCK
};

typedef enum CharacterMouthExpressions
{
	MOUTH_CLOSED,
	MOUTH_OPEN,
	MOUTH_SHOCK,
	MOUTH_SMILE
};

extern int isTakeDamage;

void DrawWinLoseScreen(EVENT_WINSTATE gameEvent, int* retryWasClicked, int* mainMenuWasClicked);
void DrawGameMessages();
void ResetGameMessageTrigger();

void InitEnemyProfile();
void ExitEnemyProfile();
void DrawEnemyProfile(CharacterFaceExpressions facialExpression, CharacterMouthExpressions mouthExpression);
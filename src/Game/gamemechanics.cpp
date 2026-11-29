//---------------------------------------------------------
// file:    gamemechanics.cpp
// author:  Haizal
// email:   haizal.chew@digipen.edu
//
// brief:   Contains the control for the win/lose screen.
//			Also draws the Bot(Liv) Character onto
//			the screen as well controls the player interactivity
//			to it.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


#include "cprocessing.h"
#include "../Utils/utils.h"
#include "../ChessEngine/chessengine.h"
#include "../VFX/vfx.h"
#include "../Animation/animation.h"
#include "gamemechanics.h"
	
char const* imgCharLivBodyPath = "Assets/Character/Character_Liv_Body.png";
char const* imgBgCharPortalPath = "Assets/Background/Background_Character_Portal.png";
char const* imgCharLivFacePath[FACE_MAXAMOUNT] = {		"Assets/Character/Character_Liv_Natural.png", 
														"Assets/Character/Character_Liv_Shocked.png",
														"Assets/Character/Character_Liv_Eyeclosed.png" };

char const* imgCharLivMouthPath[MOUTH_MAXAMOUNT] = {	"Assets/Character/Character_Liv_Natural_Mouth.png",
														"Assets/Character/Character_Liv_Open_Mouth.png",
														"Assets/Character/Character_Liv_Shocked_Mouth.png",
														"Assets/Character/Character_Liv_Smile_Mouth.png" };

CP_Image imgCharLivBody;
CP_Image imgBgCharPortal;
CP_Image imgCharLivFace[FACE_MAXAMOUNT];
CP_Image imgCharLivMouth[MOUTH_MAXAMOUNT];


void DrawWinLoseScreen(EVENT_WINSTATE gameEvent, int *retryWasClicked, int *mainMenuWasClicked)
{
	CP_Font font = CP_Font_Load("Assets/Fonts/LilitaOne-Regular.ttf");

	CP_Font_Set(font);

	float posX = CP_System_GetWindowWidth() / 2.0f;
	float posY = CP_System_GetWindowHeight() / 2.0f;

	float mouseX = CP_Input_GetMouseX();
	float mouseY = CP_Input_GetMouseY();

	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 130));
	CP_Graphics_DrawRect(posX, posY, posX * 2.5f, posY * 2.5f);
	
	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	CP_Settings_StrokeWeight(5.0f);
	CP_Settings_TextAlignment(CP_TEXT_ALIGN_H_CENTER, CP_TEXT_ALIGN_V_MIDDLE);

	// Menu Back screen
	
	CP_Settings_Fill(CP_Color_Create(43, 23, 23, 255));
	CP_Graphics_DrawRect(posX, posY, (float)posX, (float)posY);

	// Win/Lose text
	CP_Settings_TextSize(80.0f);
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));

	char buffer[20];

	switch (gameEvent)
	{
	case EVENT_WIN:
		sprintf_s(buffer, 20, "BLACK WINS!");
		break;
	case EVENT_LOSE:
		sprintf_s(buffer, 20, "WHITE WINS!");
		break;
	case EVENT_INPROGRESS:
		break;
	case EVENT_DRAW:
		sprintf_s(buffer, 20, "GAME DRAW!");
		break;
	default:
		break;
	}

	CP_Settings_Fill(CP_Color_Create(246, 240, 201, 255));
	CP_Font_DrawText(buffer, posX, posY - 100.0f);

	// Retry Button
	button retryButton;
	retryButton.baseColor = CP_Color_Create(246, 240, 201, 255);
	retryButton.hoverColor = CP_Color_Create(246, 240, 201, 180);
	retryButton.label = "Retry Game";
	retryButton.height = 70.0f;
	retryButton.width = 300.0f;
	retryButton.x = posX;
	retryButton.y = posY + 10.0f;

	// Exit Button
	button exitButton;
	exitButton.baseColor = CP_Color_Create(246, 240, 201, 255);
	exitButton.hoverColor = CP_Color_Create(246, 240, 201, 180);
	exitButton.label = "Main Menu";
	exitButton.height = 70.0f;
	exitButton.width = 300.0f;
	exitButton.x = posX;
	exitButton.y= posY + 110.0f;

	int retryClicked = DrawButton(mouseX, mouseY, retryButton);

	*retryWasClicked = retryClicked;

	int exitClicked = DrawButton(mouseX, mouseY, exitButton);

	*mainMenuWasClicked = exitClicked;

	CP_Font_Free(font);
}

#define GAMEMESSAGE_COUNT 5

enum {	MINUTE_5 = 0,
		MINUTE_3,
		MINUTE_2,
		MINUTE_1,
		SECOND_30
};

int wasGameMessagesTriggered[GAMEMESSAGE_COUNT];

void ResetGameMessageTrigger()
{
	for (int i = 0; i < GAMEMESSAGE_COUNT; i++)
	{
		wasGameMessagesTriggered[i] = 0;
	}
}

void DrawGameMessages()
{
	float centerX = CP_System_GetWindowWidth() / 2.0f;
	float centerY = CP_System_GetWindowHeight() / 2.0f;

	if (gameTimerInSeconds <= (5 * 60.0f) && !wasGameMessagesTriggered[MINUTE_5])
	{
		wasGameMessagesTriggered[MINUTE_5] = 1;
		isDrawGlobalText = 1;
		Generate_AddGlobalText(centerX, centerY,
			100.0f, 10.0f, 5.0f, "5 MINUTES LEFT (DRAW RATE UP)", CP_Color_Create(220, 55, 62, 255));
	}

	if (gameTimerInSeconds <= (3 * 60.0f) && !wasGameMessagesTriggered[MINUTE_3])
	{
		wasGameMessagesTriggered[MINUTE_3] = 1;
		isDrawGlobalText = 1;
		Generate_AddGlobalText(centerX, centerY,
			100.0f, 10.0f, 5.0f, "3 MINUTES LEFT (YOUR KING IS NOT SAFE)", CP_Color_Create(220, 55, 62, 255));
	}

	if (gameTimerInSeconds <= (2 * 60.0f) && !wasGameMessagesTriggered[MINUTE_2])
	{
		wasGameMessagesTriggered[MINUTE_2] = 1;
		isDrawGlobalText = 1;
		Generate_AddGlobalText(centerX, centerY,
			100.0f, 10.0f, 5.0f, "2 MINUTES LEFT...", CP_Color_Create(220, 55, 62, 255));
	}

	if (gameTimerInSeconds <= (1 * 60.0f) && !wasGameMessagesTriggered[MINUTE_1])
	{
		wasGameMessagesTriggered[MINUTE_1] = 1;
		isDrawGlobalText = 1;
		Generate_AddGlobalText(centerX, centerY,
			100.0f, 10.0f, 5.0f, "1 MINUTE LEFT (TIMER REDUCED)", CP_Color_Create(220, 55, 62, 255));
	}

	if (gameTimerInSeconds <= 30.0f && !wasGameMessagesTriggered[SECOND_30])
	{
		wasGameMessagesTriggered[SECOND_30] = 1;
		isDrawGlobalText = 1;
		Generate_AddGlobalText(centerX, centerY,
			100.0f, 10.0f, 5.0f, "30 SECONDS LEFT (NO TIME TO THINK)", CP_Color_Create(220, 55, 62, 255));
	}


	Generate_AddGlobalText(centerX, centerY,
		100.0f, 10.0f, 5.0f, "GENERATOR", CP_Color_Create(220, 55, 62, 255));
}


void InitEnemyProfile()
{
	imgCharLivBody = CP_Image_Load(imgCharLivBodyPath);
	imgBgCharPortal = CP_Image_Load(imgBgCharPortalPath);

	for (int i = 0; i < FACE_MAXAMOUNT; i++)
	{
		imgCharLivFace[i] = CP_Image_Load(imgCharLivFacePath[i]);
	}

	for (int i = 0; i < MOUTH_MAXAMOUNT; i++)
	{
		imgCharLivMouth[i] = CP_Image_Load(imgCharLivMouthPath[i]);
	}
}

void ExitEnemyProfile()
{
	CP_Image_Free(imgCharLivBody);
	CP_Image_Free(imgBgCharPortal);

	for (int i = 0; i < FACE_MAXAMOUNT; i++)
	{
		CP_Image_Free(imgCharLivFace[i]);
	}

	for (int i = 0; i < MOUTH_MAXAMOUNT; i++)
	{
		CP_Image_Free(imgCharLivMouth[i]);
	}
}


int isTakeDamage = 0;
void DrawEnemyProfile(CharacterFaceExpressions facialExpression, CharacterMouthExpressions mouthExpression)
{
	static float damageTimer = 0.0f;
	const float maxDamageTimer = 1.0f;

	static float blinkTimer = 0.0f;
	const float maxBlinkTimer = 4.0f;

	static float clickTooManyTimer = 0.0f;
	const float maxClickTooManyTimer = 1.5f;
	static int isClickedTooManyTimes = 0;

	static int isClicked = 0;
	static float clickedTimer = 0.0f;
	static float maxClickedTimer = 0.2f;

	if (isTakeDamage)
	{
		damageTimer = maxDamageTimer;
		isTakeDamage = 0;
	}

	float originalWidth = (float)CP_Image_GetWidth(imgCharLivBody);
	float originalHeight = (float)CP_Image_GetHeight(imgCharLivBody);
	float scaled = 0.38f;

	float posX = CP_System_GetWindowWidth() / 2 + 230.0f;
	float posY = originalHeight * scaled / 2 + 30.0f;

	float facePosXOffset = 90.0f;
	float facePosYOffset = 324.0f;

	static float bounceSpeed = 1.0f;
	//static float bounceScaleX = 1.0f;
	static float bounceScaleY = 1.0f;

	float mouseX = CP_Input_GetMouseX();
	float mouseY = CP_Input_GetMouseY();



	if (!isClicked && CP_Input_MouseTriggered(MOUSE_BUTTON_1) && mouseX >= posX - originalWidth * scaled / 2.0f && mouseX <= posX + originalWidth * scaled / 2.0f
		&& mouseY >= posY - originalHeight * scaled * bounceScaleY / 2.0f && mouseY <= posY + originalHeight * scaled * bounceScaleY / 2.0f)
	{
		isClicked = 1;
		clickTooManyTimer += 0.5f;
	}

	if (clickTooManyTimer)
	{
		if (clickTooManyTimer > maxClickTooManyTimer)
		{
			clickTooManyTimer = maxClickTooManyTimer;
			isClickedTooManyTimes = 1;
		}

		clickTooManyTimer -= CP_System_GetDt();
	}

	if (isClickedTooManyTimes)
	{
		if (clickTooManyTimer > 0)
		{
			facialExpression = FACE_SHOCK;
		}
		else
		{
			isClickedTooManyTimes = 0;
		}
		
	}

	if (isClicked)
	{
		clickedTimer = maxClickedTimer;
		isClicked = 0;
	}

	float scaleWithBounceSpeed = CP_Math_LerpFloat(1.0f, 1.1f, clickedTimer / maxClickedTimer);

	//bounceScaleX = CP_Math_LerpFloat(0.9f, 1.1f, easeOutCubic(fabsf(sinf(CP_System_GetSeconds() * bounceSpeed))));
	bounceScaleY = CP_Math_LerpFloat(0.99f, 1.01f, easeInOut(fabsf(cosf(CP_System_GetSeconds() * bounceSpeed))));

	//CP_Settings_NoStroke();
	//CP_Settings_Fill(CP_Color_Create(0, 0,0, 255));
	//CP_Settings_RectMode(CP_POSITION_CENTER);
	//CP_Graphics_DrawRect(posX, posY + (originalHeight * scaled / 2.5f), originalWidth * scaled + 20.0f, originalHeight * scaled / 4);

	CP_Image_Draw(imgBgCharPortal, posX + 30.0f, posY + (originalHeight * scaled / 2.5f), CP_Image_GetWidth(imgBgCharPortal) * scaled * 2.2f, CP_Image_GetHeight(imgBgCharPortal) * scaled * 2.2f, 255);

	if (blinkTimer > 0)
	{
		blinkTimer -= CP_System_GetDt();
	}
	else if (blinkTimer <= 0 && blinkTimer > -0.1f)
	{
		facialExpression = FACE_CLOSED;
		blinkTimer -= CP_System_GetDt();
	}
	else
	{
		blinkTimer = CP_Random_RangeFloat(maxBlinkTimer, 3.0f + maxBlinkTimer);
	}

	if (damageTimer > 0)
	{
		facialExpression = FACE_SHOCK;
		mouthExpression = MOUTH_SHOCK;
		damageTimer -= CP_System_GetDt();
	}

	if (clickedTimer > 0)
	{
		clickedTimer -= CP_System_GetDt();
	}

	float DamageOffsetX = CP_Math_LerpFloat(10.0f, 0.0f, easeOutCubic(1.0f - damageTimer / maxDamageTimer));

	// BODY
	CP_Image_Draw(imgCharLivBody, posX + DamageOffsetX, posY, originalWidth * scaled * scaleWithBounceSpeed, originalHeight * scaled * bounceScaleY * scaleWithBounceSpeed, 255);

	// EYES
	CP_Image_Draw(imgCharLivFace[facialExpression], posX + DamageOffsetX + (facePosXOffset * scaled * scaleWithBounceSpeed), posY - (facePosYOffset * scaled * bounceScaleY * scaleWithBounceSpeed),
		CP_Image_GetWidth(imgCharLivFace[facialExpression]) * scaled * scaleWithBounceSpeed, CP_Image_GetHeight(imgCharLivFace[facialExpression]) * scaled * bounceScaleY * scaleWithBounceSpeed, 255);
		
	//MOUTH
	CP_Image_Draw(imgCharLivMouth[mouthExpression], posX + DamageOffsetX + (facePosXOffset * scaled * scaleWithBounceSpeed), posY - (facePosYOffset * scaled * bounceScaleY * scaleWithBounceSpeed),
		CP_Image_GetWidth(imgCharLivMouth[mouthExpression]) * scaled * scaleWithBounceSpeed, CP_Image_GetHeight(imgCharLivMouth[mouthExpression]) * scaled * bounceScaleY * scaleWithBounceSpeed, 255);
	
	// Enemy Health
	//DrawHealth(bot.lives, windowWidth / 2 + activeBoard.squareSize + paddingX, 180.0f + paddingY + height - 10.0f, 1);
}

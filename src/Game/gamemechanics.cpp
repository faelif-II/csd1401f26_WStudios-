#include "cprocessing.h"
#include "../Utils/utils.h"
#include "../ChessEngine/chessengine.h"
#include "../VFX/vfx.h"
#include "../Animation/animation.h"
#include "gamemechanics.h"
	
char const* imgCharLivBodyPath = "Assets/Character/Character_Liv_Body.png";
char const* imgCharLivFaceNaturalPath = "Assets/Character/Character_Liv_Natural.png";
char const* imgCharLivFaceShockPath = "Assets/Character/Character_Liv_Shocked.png";
char const* imgCharLivMouthClosePath = "Assets/Character/Character_Liv_Natural_Mouth.png";
char const* imgCharLivMouthOpenPath = "Assets/Character/Character_Liv_Open_Mouth.png";
char const* imgCharLivMouthSmilePath = "Assets/Character/Character_Liv_Smile_Mouth.png";
char const* imgCharLivMouthShockPath = "Assets/Character/Character_Liv_Shocked_Mouth.png";

CP_Image imgCharLivBody;
CP_Image imgCharLivFaceNatural;
CP_Image imgCharLivFaceShock;
CP_Image imgCharLivMouthClose;
CP_Image imgCharLivMouthOpen;
CP_Image imgCharLivMouthSmile;
CP_Image imgCharLivMouthShock;


void DrawWinLoseScreen(EVENT_WINSTATE gameEvent, int *retryWasClicked, int *mainMenuWasClicked)
{
	float posX = CP_System_GetWindowWidth() / 2;
	float posY = CP_System_GetWindowHeight() / 2;

	float mouseX = CP_Input_GetMouseX();
	float mouseY = CP_Input_GetMouseY();

	// Menu Back screen
	CP_Settings_Fill(CP_Color_Create(225, 232, 240, 255));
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

	CP_Font_DrawText(buffer, posX, posY - 100.0f);

	// Retry Button
	button retryButton;
	retryButton.baseColor = CP_Color_Create(200, 220, 240, 255);
	retryButton.hoverColor = CP_Color_Create(100, 110, 120, 255);
	retryButton.label = "Retry Game";
	retryButton.height = 70.0f;
	retryButton.width = 300.0f;
	retryButton.x = posX;
	retryButton.y = posY + 100.0f;

	// Exit Button
	button exitButton;
	exitButton.baseColor = CP_Color_Create(200, 220, 240, 255);
	exitButton.hoverColor = CP_Color_Create(100, 110, 120, 255);
	exitButton.label = "Main Menu";
	exitButton.height = 70.0f;
	exitButton.width = 300.0f;
	exitButton.x = posX;
	exitButton.y= posY + 200.0f;

	int retryClicked = DrawButton(mouseX, mouseY, retryButton);

	*retryWasClicked = retryClicked;

	int exitClicked = DrawButton(mouseX, mouseY, exitButton);

	*mainMenuWasClicked = exitClicked;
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
	float centerX = CP_System_GetWindowWidth() / 2;
	float centerY = CP_System_GetWindowHeight() / 2;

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
	imgCharLivFaceNatural = CP_Image_Load(imgCharLivFaceNaturalPath);
	imgCharLivFaceShock = CP_Image_Load(imgCharLivFaceShockPath);
	imgCharLivMouthClose = CP_Image_Load(imgCharLivMouthClosePath);
	imgCharLivMouthOpen = CP_Image_Load(imgCharLivMouthOpenPath);
	imgCharLivMouthSmile = CP_Image_Load(imgCharLivMouthSmilePath);
	imgCharLivMouthShock = CP_Image_Load(imgCharLivMouthShockPath);
}

void ExitEnemyProfile()
{
	CP_Image_Free(imgCharLivBody);
	CP_Image_Free(imgCharLivFaceNatural);
	CP_Image_Free(imgCharLivFaceShock);
	CP_Image_Free(imgCharLivMouthClose);
	CP_Image_Free(imgCharLivMouthOpen);
	CP_Image_Free(imgCharLivMouthSmile);
	CP_Image_Free(imgCharLivMouthShock);
}


int isTakeDamage = 0;
void DrawEnemyProfile(CharacterFaceExpressions facialExpression, CharacterMouthExpressions mouthExpression)
{
	static float damageTimer = 0.0f;
	const float maxDamageTimer = 1.0f;

	if (isTakeDamage)
	{
		damageTimer = maxDamageTimer;
		isTakeDamage = 0;
	}

	float originalWidth = CP_Image_GetWidth(imgCharLivBody);
	float originalHeight = CP_Image_GetHeight(imgCharLivBody);
	float scaled = 0.45f;

	float posX = CP_System_GetWindowWidth() / 2 + 270.0f;
	float posY = originalHeight * scaled / 2 + 30.0f;

	float facePosXOffset = 90.0f;
	float facePosYOffset = 324.0f;

	static float bounceSpeed = 1.0f;
	//static float bounceScaleX = 1.0f;
	static float bounceScaleY = 1.0f;

	//bounceScaleX = CP_Math_LerpFloat(0.9f, 1.1f, easeOutCubic(fabsf(sinf(CP_System_GetSeconds() * bounceSpeed))));
	bounceScaleY = CP_Math_LerpFloat(0.99f, 1.01f, easeInOut(fabsf(cosf(CP_System_GetSeconds() * bounceSpeed))));

	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(0, 0,0, 255));
	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Graphics_DrawRect(posX, posY + (originalHeight * scaled / 2.5f), originalWidth * scaled + 20.0f, originalHeight * scaled / 4);

	if (damageTimer > 0)
	{
		facialExpression = FACE_SHOCK;
		mouthExpression = MOUTH_SHOCK;
		damageTimer -= CP_System_GetDt();
	}

	float DamageOffsetX = CP_Math_LerpFloat(10.0f, 0.0f, easeOutCubic(1.0f - damageTimer / maxDamageTimer));

	// BODY
	CP_Image_Draw(imgCharLivBody, posX + DamageOffsetX, posY, originalWidth * scaled, originalHeight * scaled * bounceScaleY, 255);

	// EYES
	switch (facialExpression)
	{
		case FACE_SHOCK:
			CP_Image_Draw(imgCharLivFaceShock, posX + DamageOffsetX + (facePosXOffset * scaled), posY - (facePosYOffset * scaled * bounceScaleY), CP_Image_GetWidth(imgCharLivFaceNatural) * scaled, CP_Image_GetHeight(imgCharLivFaceNatural) * scaled * bounceScaleY, 255);
			break;
		case FACE_NATURAL:
			CP_Image_Draw(imgCharLivFaceNatural, posX + DamageOffsetX + (facePosXOffset * scaled), posY - (facePosYOffset * scaled * bounceScaleY), CP_Image_GetWidth(imgCharLivFaceNatural) * scaled, CP_Image_GetHeight(imgCharLivFaceNatural) * scaled * bounceScaleY, 255);
			break;
		
	}
		
	//MOUTH
	switch (mouthExpression)
	{
		case MOUTH_SHOCK:
			CP_Image_Draw(imgCharLivMouthShock, posX + DamageOffsetX + (facePosXOffset * scaled), posY - (facePosYOffset * scaled * bounceScaleY), CP_Image_GetWidth(imgCharLivMouthClose) * scaled, CP_Image_GetHeight(imgCharLivMouthClose) * scaled * bounceScaleY, 255);
			break;
		case MOUTH_CLOSED:
			CP_Image_Draw(imgCharLivMouthClose, posX + DamageOffsetX + (facePosXOffset * scaled), posY - (facePosYOffset * scaled * bounceScaleY), CP_Image_GetWidth(imgCharLivMouthClose) * scaled, CP_Image_GetHeight(imgCharLivMouthClose) * scaled * bounceScaleY, 255);
			break;
		case MOUTH_OPEN:
			CP_Image_Draw(imgCharLivMouthOpen, posX + DamageOffsetX + (facePosXOffset * scaled), posY - (facePosYOffset * scaled * bounceScaleY), CP_Image_GetWidth(imgCharLivMouthClose) * scaled, CP_Image_GetHeight(imgCharLivMouthClose) * scaled * bounceScaleY, 255);
			break;
		case MOUTH_SMILE:
			CP_Image_Draw(imgCharLivMouthSmile, posX + DamageOffsetX + (facePosXOffset * scaled), posY - (facePosYOffset * scaled * bounceScaleY), CP_Image_GetWidth(imgCharLivMouthClose) * scaled, CP_Image_GetHeight(imgCharLivMouthClose) * scaled * bounceScaleY, 255);
			break;
	}

	
	// Enemy Health
	//DrawHealth(bot.lives, windowWidth / 2 + activeBoard.squareSize + paddingX, 180.0f + paddingY + height - 10.0f, 1);
}

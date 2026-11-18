#include "cprocessing.h"
#include "../Utils/utils.h"
#include "../ChessEngine/chessengine.h"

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
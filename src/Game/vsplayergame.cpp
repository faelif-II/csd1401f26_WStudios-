#include "cprocessing.h"
#include "../ChessEngine/chessEngine.h"
#include "../CardLogic/cardlogic.h"
#include "../Animation/animation.h"
#include "../../blackjackengine.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include <stdbool.h>
#include <stdlib.h>


char** vsPlayerBoard = NULL;

char emptyBoard[GRID][GRID] = {
					{ ' ' , ' ' , ' ' , 'K' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , 'k' , ' ' , ' ' , ' ' , ' ' }
};

Board_Settings vsPlayerBoardSettings = {
	130.0f,
	0.0f,
	0.0f
};

CP_Color vsPlayerBackgroundColor;

button vsPlayerTurnButton;

EVENT_WINSTATE vsPlayerGameWinState;

int player1Life = 3;
int player2Life = 3;

int frameTimeElapsedVsPlayer;

void vsplayergame_init()
{
	vsPlayerBackgroundColor = CP_Color_Create(43, 23, 23, 255);

	vsPlayerBoardSettings.squareSize = (CP_System_GetWindowWidth() / 2.0f) / 9;
	vsPlayerBoardSettings.positionY = CP_System_GetWindowHeight() / 2.0f - 100.0f;
	vsPlayerBoardSettings.positionX = CP_System_GetWindowWidth() / 2.0f;

	vsPlayerBoard = InitBoard(emptyBoard);

	chessEngine_init(vsPlayerBoard);

	vsPlayerTurnButton.baseColor = CP_Color_Create(255, 255, 255, 255);
	vsPlayerTurnButton.hoverColor = CP_Color_Create(100, 100, 100, 255);
	vsPlayerTurnButton.height = 80.0f;
	vsPlayerTurnButton.width = 400.0f;
	vsPlayerTurnButton.x = CP_System_GetWindowWidth() / 2;
	vsPlayerTurnButton.y = CP_System_GetWindowHeight() - 100.0f;

	//Set up both ability hands for Blackjack rewards
	//Black uses the primary right hand , White uses the secondary left hand
	card_logic_init();
	//True creates two separate Blackjack games on the left and right
	//Each player starts with one coin and their panel closed
	//true chooses two player mode , each panel keeps its own Blackjack deck , cards , score and coins
	blackjackInit(true);
}

void vsplayergame_update()
{
	basicFrameRateCounter();

	if (CP_Input_KeyDown(KEY_Q))
	{
		CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
	}

	CP_Graphics_ClearBackground(vsPlayerBackgroundColor);

	// CHESS FUNCTIONS ==========================================================================
	chessEngine_update(vsPlayerBoardSettings);

	// NEXT TURN
	vsPlayerTurnButton.x = CP_System_GetWindowWidth() / 2;
	vsPlayerTurnButton.y = CP_System_GetWindowHeight() - 100.0f;

	if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), vsPlayerTurnButton))
	{
		if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
		{
			NewTurn();
		}

		CP_Settings_Fill(vsPlayerTurnButton.hoverColor);
	}
	else
	{
		CP_Settings_Fill(vsPlayerTurnButton.baseColor);
	}

	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Graphics_DrawRect(vsPlayerTurnButton.x, vsPlayerTurnButton.y, vsPlayerTurnButton.width, vsPlayerTurnButton.height);

	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
	CP_Settings_TextSize(50.0f);
	CP_Font_DrawText(gameTurnState == TURN_PLAYER ? "BLACK TURN" : "WHITE TURN", vsPlayerTurnButton.x, vsPlayerTurnButton.y);
	// CHESS FUNCTIONS END ==========================================================================

	// HEALTH =======================================================================================
	// Player 1 health
	DrawHealth(player1Life, 100.0f , CP_System_GetWindowHeight() / 2);

	// Player 2 health
	DrawHealth(player2Life, CP_System_GetWindowWidth() - 300, CP_System_GetWindowHeight() / 2);


	if (isWhiteKingEaten)
	{
		if (vsPlayerGameWinState != EVENT_WIN)
		{
			player1Life--;
			vsPlayerGameWinState = EVENT_WIN;
		}
		CP_Settings_TextSize(60.0f);
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
		CP_Font_DrawText("YOU WIN!", CP_System_GetWindowWidth() / 2, 140.0f);
	}
	else if (isBlackKingEaten)
	{
		if (vsPlayerGameWinState != EVENT_LOSE)
		{
			player2Life--;
			vsPlayerGameWinState = EVENT_LOSE;
		}
		CP_Settings_TextSize(60.0f);
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
		CP_Font_DrawText("YOU LOSE!", CP_System_GetWindowWidth() / 2, 140.0f);
	}
	else
	{
		vsPlayerGameWinState = EVENT_INPROGRESS;
	}

	// CARD LOGIC ===================================================================================
	//The primary update delivers waiting Blackjack rewards for both players before checking whose turn it is
	card_logic_update(vsPlayerBoardSettings);
	//Then update White's hand , inactive hands display their card backs
	card_logic_update_player2(vsPlayerBoardSettings);
	//Advance the one shared ability draw animation after the reward and hand checks
	Update_Draw();
	// CARD LOGIC ===============================================================================


	// BLACKJACK LOGIC ==========================================================================
	//Update and draw both players' Blackjack games
	//Use the board centre and square size to place the panels beside the board
	//Each panel passes its own hand ID when it wins so the reward goes to the matching ability hand
	blackjackUpdate(vsPlayerBoardSettings.positionX, vsPlayerBoardSettings.squareSize);
	// BLACKJACK LOGIC ==========================================================================
}

void vsplayergame_exit()
{
	free(vsPlayerBoard);
	chessEngine_exit();
	//Free the shared ability card images
	//Stop the ability animation first so it cannot keep using an image after leaving this game
	card_logic_exit();
	//Free the Blackjack images and clear both games
	blackjackExit();
}

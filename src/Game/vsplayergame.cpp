#include "cprocessing.h"
#include "../ChessEngine/chessEngine.h"
#include "../CardLogic/cardlogic.h"
#include "../Animation/animation.h"
#include "../Blackjack/blackjackengine.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include "../Game/gamemechanics.h"
#include "../History/history.h"
#include "../VFX/vfx.h"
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


const char* bgNextTurnBtnPath = "Assets/Background/Background_Change_Button.png";
const char* bgNextTurnBtnHoverPath = "Assets/Background/Background_Change_Hover.png";
const char* vsPlayerFontPath = "Assets/Fonts/Knewave-Regular.ttf";

CP_Image bgNextTurnBtn;
CP_Image bgNextTurnBtnHover;

CP_Font vsPlayerFont;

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


	bgNextTurnBtn = CP_Image_Load(bgNextTurnBtnPath);
	bgNextTurnBtnHover = CP_Image_Load(bgNextTurnBtnHoverPath);
	vsPlayerFont = CP_Font_Load(vsPlayerFontPath);

	vsPlayerTurnButton.baseColor = CP_Color_Create(255, 255, 255, 255);
	vsPlayerTurnButton.hoverColor = CP_Color_Create(100, 100, 100, 255);
	vsPlayerTurnButton.height = CP_Image_GetHeight(bgNextTurnBtn);
	vsPlayerTurnButton.width = CP_Image_GetWidth(bgNextTurnBtn);
	vsPlayerTurnButton.x = CP_System_GetWindowWidth() / 2;
	vsPlayerTurnButton.y = CP_System_GetWindowHeight() - 100.0f;


	//Set up both ability hands for Blackjack rewards
	//Black uses the primary right hand , White uses the secondary left hand
	card_logic_init();
	//True creates two separate Blackjack games on the left and right
	//Each player starts with one coin and their panel closed
	//true chooses two player mode , each panel keeps its own Blackjack deck , cards , score and coins
	blackjackInit(true);

	// Initialize History Background
	InitHistoryBackground();

	// Initialize Utils Background
	initUtilsBackground(1);

	// Initialize VFX
	VFX_Init();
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

	CP_Image_Draw(bgNextTurnBtn, vsPlayerTurnButton.x, vsPlayerTurnButton.y, CP_Image_GetWidth(bgNextTurnBtn), CP_Image_GetHeight(bgNextTurnBtn), 255);

	
	CP_Settings_TextSize(60.0f);
	
	if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), vsPlayerTurnButton))
	{
		if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
		{
			NewTurn();
		}

		CP_Image_Draw(bgNextTurnBtnHover, vsPlayerTurnButton.x, vsPlayerTurnButton.y, vsPlayerTurnButton.width, vsPlayerTurnButton.height, 255);
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	}
	else
	{
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
	}

	CP_Font_Set(vsPlayerFont);
	CP_Font_DrawText(gameTurnState == TURN_PLAYER ? "BLACK TURN" : "WHITE TURN", vsPlayerTurnButton.x, vsPlayerTurnButton.y);

	// CHESS FUNCTIONS END ==========================================================================

	// HEALTH =======================================================================================
	// Player 1 health
	DrawHealth(player1Life, CP_System_GetWindowWidth() - BG_UTILS_HLTH_WIDTH / 2 - BG_PADDING / 2, CP_System_GetWindowHeight() / 2 + BG_PADDING, 0);
	
	// Player 2 health
	DrawHealth(player2Life, BG_UTILS_HLTH_WIDTH / 2 + BG_PADDING / 2, CP_System_GetWindowHeight() / 2 + BG_PADDING, 1);

	DrawMoves(moves, gameTurnState == TURN_PLAYER ? CP_System_GetWindowWidth() - BG_UTILS_HLTH_WIDTH + BG_PADDING * 0.5f : 
		BG_UTILS_HLTH_WIDTH - BG_PADDING * 0.6f, CP_System_GetWindowHeight() / 2 + BG_PADDING * 0.8f);

	if (isWhiteKingEaten)
	{
		if (vsPlayerGameWinState != EVENT_WIN)
		{
			player1Life--;
			vsPlayerGameWinState = EVENT_WIN;
			
		}

	}
	else if (isBlackKingEaten)
	{
		if (vsPlayerGameWinState != EVENT_LOSE)
		{
			player2Life--;
			vsPlayerGameWinState = EVENT_LOSE;
		}
	}
	else
	{
		vsPlayerGameWinState = EVENT_INPROGRESS;
	}

	
	// CARD LOGIC ===============================================================================
	card_logic_update(vsPlayerBoardSettings);
	//Then update White's hand , inactive hands display their card backs
	card_logic_update_player2(vsPlayerBoardSettings);
	// CARD LOGIC ===============================================================================



	// HISTORY BOARD ============================================================================
	DrawHistoryMessageBoard();
	// HISTORY BOARD ============================================================================



	// BLACKJACK LOGIC ==========================================================================
	//Update and draw both players' Blackjack games
	//Use the board centre and square size to place the panels beside the board
	//Each panel passes its own hand ID when it wins so the reward goes to the matching ability hand
	blackjackUpdate(vsPlayerBoardSettings.positionX, vsPlayerBoardSettings.squareSize);
	// BLACKJACK LOGIC ==========================================================================

	// WINSCREEN ================================================================================
	if (player1Life <= 0 || player2Life <= 0)
	{
		int retryClicked = 0, mainMenuClicked = 0;
		DrawWinLoseScreen((player1Life <= 0) ? 1 : 0, &retryClicked, &mainMenuClicked);
		if (retryClicked)
		{
			ResetGameMenu(&vsPlayerGameWinState, InitBoard(emptyBoard));
			player1Life = 3;
			player2Life = 3;
		}
		else if (mainMenuClicked)
		{
			CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
		}
		
	}
	else
	{
		ResetGameMenu(&vsPlayerGameWinState, InitBoard(emptyBoard));
	}


	
	// WINSCREEN ================================================================================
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

	// Unload vsplayergame
	CP_Image_Free(bgNextTurnBtn);
	CP_Image_Free(bgNextTurnBtnHover);
	CP_Font_Free(vsPlayerFont);

	// Unload History Background
	UnloadHistoryBackground();

	// Unload Utils Background
	UnloadUtilsBackground(1);

	// Unload VFX Background
	VFX_Exit();
}

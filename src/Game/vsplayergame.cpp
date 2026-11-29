//---------------------------------------------------------
// file:    vsplayergame.cpp
// author:  Tze Han
// email:   tzehan.lim@digipen.edu
//
// brief:   Controls the gameplay logic for the VS Player
//			gamemode.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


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
#include "../SFX/sfx.h"
#include "../Settings/settings.h"
#include "game.h"
#include <stdbool.h>
#include <stdlib.h>


char** vsPlayerBoard = NULL;

const char emptyBoard[GRID][GRID] = {
					{ ' ' , ' ' , ' ' , 'K' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , 'k' , ' ' , ' ' , ' ' }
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
const char* bgTurnBannerPath = "Assets/Background/Background_Turn_Banner.png";

CP_Image bgNextTurnBtn;
CP_Image bgNextTurnBtnHover;
CP_Image bgTurnBanner;
CP_Font vsPlayerFont = NULL;

button vsPlayerTurnButton;

EVENT_WINSTATE vsPlayerGameWinState;

int player1Life = 3;
int player2Life = 3;

int frameTimeElapsedVsPlayer;

static float fadeInTimer = 0.0f;
static const float fadeInTimerMax = 2.0f;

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
	
	bgTurnBanner = CP_Image_Load(bgTurnBannerPath);

	vsPlayerTurnButton.baseColor = CP_Color_Create(255, 255, 255, 255);
	vsPlayerTurnButton.hoverColor = CP_Color_Create(100, 100, 100, 255);
	vsPlayerTurnButton.height = (float)CP_Image_GetHeight(bgNextTurnBtn);
	vsPlayerTurnButton.width = (float)CP_Image_GetWidth(bgNextTurnBtn);
	vsPlayerTurnButton.label = "END TURN";
	vsPlayerTurnButton.x = CP_System_GetWindowWidth() / 2.0f;
	vsPlayerTurnButton.y = CP_System_GetWindowHeight() - 80.0f;


	//Set up both ability hands for Blackjack rewards
	//Black is primary on the right , White is secondary on the left
	card_logic_init();
	//Two players , each starts with 1 coin and their own Blackjack tab closed
	blackjackInit(true);
    game_menu_init();

	// Initialize History Background
	InitHistoryBackground();

	// Initialize Utils Background
	initUtilsBackground(1);

	// Initialize VFX
	VFX_Init();

	// Initalize counter Triggers
	ResetGameMessageTrigger();

	// Place pawns randomly
	for (int i = 0; i < (int)CP_Random_RangeInt(0, 6); i++)
	{
		PlaceRandomPiece(B_FIRSTPAWN, B_KING);
		PlaceRandomPiece(W_FIRSTPAWN, B_KING);
	}

	fadeInTimer = fadeInTimerMax;
	isPlayingAgainstBot = 0;
	complete = 1;
}

void vsplayergame_update()
{
	//Check if mini setting menu is open 
    if (settingButtonHandler() == true) return; 
	//basicFrameRateCounter();

	//if (CP_Input_KeyDown(KEY_Q))
	//{
	//	CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
	//}


	if (CP_Input_KeyDown(KEY_S))
	{
		//Create_Glow_File(CP_Color_Create(180, 73, 82, 255));
		isShaking = 1;

	}

	PostEffect_ScreenShake(0.5f, 30.0f);

	CP_Graphics_ClearBackground(vsPlayerBackgroundColor);

	// HISTORY BOARD ============================================================================
	DrawHistoryMessageBoard();
	// HISTORY BOARD ============================================================================

	// CHESS FUNCTIONS ==========================================================================
	chessEngine_update(vsPlayerBoardSettings);
	GetCurrentState(&vsPlayerGameWinState);

	// NEXT TURN
	//vsPlayerTurnButton.x = CP_System_GetWindowWidth() / 2;
	//vsPlayerTurnButton.y = CP_System_GetWindowHeight() - 100.0f;

	static float sizeAnimTrigger = 1.0f;
	float speed = 4.0f;

	if (sizeAnimTrigger < 1.0f)
		sizeAnimTrigger += CP_System_GetDt() * speed;

	bool isTurnGreyOut = complete && turnTimer < 28.0f; //COMMENTED OUT FOR DEBUGGING

	CP_Image_Draw(bgNextTurnBtn, vsPlayerTurnButton.x, vsPlayerTurnButton.y, CP_Image_GetWidth(bgNextTurnBtn) * sizeAnimTrigger, CP_Image_GetHeight(bgNextTurnBtn) * sizeAnimTrigger, !isTurnGreyOut ? 100 : 255);
	
	CP_Settings_TextSize(60.0f * sizeAnimTrigger);
	vsPlayerFont = CP_Font_Load(vsPlayerFontPath);
	CP_Font_Set(vsPlayerFont);

	if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), vsPlayerTurnButton))
	{
		if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) && isTurnGreyOut)
		{
			NewTurn();
			sizeAnimTrigger = 0.7f;
		}

		if (isTurnGreyOut)
		CP_Image_Draw(bgNextTurnBtnHover, vsPlayerTurnButton.x, vsPlayerTurnButton.y, vsPlayerTurnButton.width * sizeAnimTrigger, vsPlayerTurnButton.height * sizeAnimTrigger, 255);
		CP_Settings_Fill(isTurnGreyOut ? CP_Color_Create(255, 255, 255, 255) : CP_Color_Create(0, 0, 0, 100));
	}
	else
	{
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, isTurnGreyOut ? 255 : 100));
	}
	CP_Font_DrawText(vsPlayerTurnButton.label, vsPlayerTurnButton.x, vsPlayerTurnButton.y);

	char buffer[20];
	
	CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	CP_Settings_TextSize(90.0f);
	CP_Image_Draw(bgTurnBanner, CP_Image_GetWidth(bgTurnBanner) / 2 - 70.0f, CP_Image_GetHeight(bgTurnBanner) / 2 + 100.0f, CP_Image_GetWidth(bgTurnBanner) * 0.9f, CP_Image_GetHeight(bgTurnBanner) - 50.0f, 255);
	CP_Font_DrawText(gameTurnState == TURN_PLAYER ? "BLACK TURN" : "WHITE TURN", CP_Image_GetWidth(bgTurnBanner) / 2 - 80.0f, CP_Image_GetHeight(bgTurnBanner) / 2 + 70.0f);

	CP_Settings_TextSize(50.0f);
	sprintf_s(buffer, 20, "Turn: %d", turnCount);
	CP_Font_DrawText(buffer, CP_Image_GetWidth(bgTurnBanner) / 2 - 80.0f, CP_Image_GetHeight(bgTurnBanner) + 15.0f);

	CP_Settings_TextSize(60.0f);

	if (turnTimer <= 5.0f)
	{
		((int)turnTimer) % 2 == 0 ? CP_Settings_Fill(CP_Color_Create(162, 55, 62, 255)) : CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	}
	else
	{
		CP_Settings_Fill(CP_Color_Create(255, 255, 255, 255));
	}

	sprintf_s(buffer, 20, "%d", (int)turnTimer);
	CP_Font_DrawText(buffer, vsPlayerTurnButton.x, vsPlayerTurnButton.y - vsPlayerTurnButton.height / 2 - 5.0f);

	// CHESS FUNCTIONS END ==========================================================================

	// HEALTH =======================================================================================
	// Player 1 health
	DrawHealth(blackMoves, (float)CP_System_GetWindowWidth() - BG_UTILS_HLTH_WIDTH / 2.0f - BG_PADDING / 2.0f + 10.0f, (float)CP_System_GetWindowHeight() / 2 + 60.0f, 0);
	CP_Settings_Fill(CP_Color_Create(179, 127, 123, 255));
	CP_Settings_TextSize(80.0f);
	CP_Font_DrawText("BLACK'S", (float)CP_System_GetWindowWidth() - BG_UTILS_HLTH_WIDTH / 2.0f - BG_PADDING / 2.0f - 90.0f, (float)CP_System_GetWindowHeight() / 2 + BG_PADDING + 90.0f);
	
	// Player 2 health
	DrawHealth(whiteMoves, BG_UTILS_HLTH_WIDTH / 2.0f + BG_PADDING / 2.0f - 10.0f, CP_System_GetWindowHeight() / 2.0f + 60.0f, 1);
	CP_Settings_Fill(CP_Color_Create(179, 127, 123, 255));
	CP_Settings_TextSize(80.0f);
	CP_Font_DrawText("WHITE'S", BG_UTILS_HLTH_WIDTH / 2.0f + BG_PADDING / 2.0f + 90.0f, CP_System_GetWindowHeight() / 2.0f + BG_PADDING + 90.0f);

	DrawMoves(gameTurnState == TURN_PLAYER ? blackMoves : whiteMoves, gameTurnState == TURN_PLAYER ? CP_System_GetWindowWidth() - BG_UTILS_HLTH_WIDTH + BG_PADDING * 0.6f :
		BG_UTILS_HLTH_WIDTH - BG_PADDING * 0.6f, CP_System_GetWindowHeight() / 2 + BG_PADDING * 0.6f);

	static CP_Vector explPos = {0};
	static int explosionToGenerate = 0;

	if (isWhiteKingEaten)
	{
		
		if (vsPlayerGameWinState != EVENT_WIN)
		{
			Play_SFX(SFX_GAMEWIN);
			Play_SFX(CARDSFX_FIREBALL);
			//printf("BLACK WINS!");
			isShaking = 1;
			player2Life--;
			toGenerateExplosionAmount++;
			explPos = BoardPositionToScreenCoordinates(vsPlayerBoardSettings, isWhiteKingEaten);

			vsPlayerGameWinState = EVENT_WIN;
			
		}

	}
	else if (isBlackKingEaten)
	{
		
		if (vsPlayerGameWinState != EVENT_LOSE)
		{
			Play_SFX(SFX_GAMEWIN);
			Play_SFX(CARDSFX_FIREBALL);
			//printf("WHITE WINS!");
			isShaking = 1;
			player1Life--;
			toGenerateExplosionAmount++;
			explPos = BoardPositionToScreenCoordinates(vsPlayerBoardSettings, isBlackKingEaten);



			vsPlayerGameWinState = EVENT_LOSE;
		}
	}
	else
	{
		vsPlayerGameWinState = EVENT_INPROGRESS;
	}
	

	// VFX ======================================================================================
	// THESE FUNCTIONS ARE GENERATORS
	Generate_Explosion(explPos.x + vsPlayerBoardSettings.squareSize / 2, explPos.y + vsPlayerBoardSettings.squareSize / 2, 40.0f, 1.0f, CP_Color_Create(255,255,255,255), 0);
	Generate_GroundPlace(9.0f, 200.0f, 3.0f, CP_Color_Create(220, 220, 200, 255));
	Generate_FlamesFlicker(CP_Input_GetMouseX(), CP_Input_GetMouseY(), 9.0f, 100.0f, 3.0f, 20, 0.3f, 
		CP_Color_Create(CP_Random_RangeInt(220,255)/*255*/, CP_Random_RangeInt(120, 180)/*127*/, CP_Random_RangeInt(20, 50)/*39*/, 255));
	Generate_AddWarningText((float)CP_System_GetWindowWidth() / 2.0f, (float)CP_System_GetWindowHeight() / 2.0f,
		60.0f, 100.0f, 3.0f, "GENERATOR", CP_Color_Create(255, 100, 100, 255));
	
	// ==========================================================================================


	// CARD LOGIC ================================================================================
	card_logic_update(vsPlayerBoardSettings, 0);
	//Then update White's hand , inactive hands display their card backs
	card_logic_update_secondary(vsPlayerBoardSettings, 0);
	// CARD LOGIC ===============================================================================

	
	// CHESS PROMOTION DRAWING ==================================================================
	for (int i = 10; i <= 80; i += 70)
	{
		for (int j = 1; j <= 8; j++)
		{
			int boardPosition = i + j;
			if (CheckIfPawnReachedEnd(GetPieceTypeFromBoardPosition(boardPosition), boardPosition))
			{
				DrawPawnPromotion(GetPieceTypeFromBoardPosition(boardPosition), vsPlayerBoardSettings, boardPosition);
			}
		}
	}
	// CHESS PROMOTION DRAWING ==================================================================

	// BLACKJACK LOGIC ==========================================================================
	//Update both Blackjack games , one on each side of the board
	blackjackUpdate();
	// BLACKJACK LOGIC ==========================================================================

	DrawGameMessages();

	// WINSCREEN ================================================================================
	if (gameTimerInSeconds <= 0.0f || vsPlayerGameWinState == EVENT_WIN || vsPlayerGameWinState == EVENT_LOSE)
	{
		int retryClicked = 0, mainMenuClicked = 0;

		if (gameTimerInSeconds <= 0.0f && vsPlayerGameWinState != EVENT_DRAW)
		{
			Play_SFX(SFX_GAMELOSE);
			vsPlayerGameWinState = EVENT_DRAW;
		}

		DrawWinLoseScreen(vsPlayerGameWinState, &retryClicked, &mainMenuClicked);

		if (retryClicked)
		{
			//ResetGameMenu(&vsPlayerGameWinState, InitBoard(emptyBoard), player1Life, player2Life);
			//player1Life = 3;
			//player2Life = 3;			
			//ResetHealth();

			vsPlayerGameWinState = EVENT_INPROGRESS;

			//vsPlayerBoard = InitBoard(emptyBoard);
			//chessEngine_init(vsPlayerBoard);
			//blackjackInit(1);
			//card_logic_init();
			//complete = 1;

			//// Initalize counter Triggers
			//ResetGameMessageTrigger();

			//ClearAllDecks();

			////DrawWithoutAnimation(0, 0, 4);
			////DrawWithoutAnimation(1, 0, 4);
			////for (int i = 0; i < 2; i++)
			////{
			////	DrawWithoutAnimation(1);
			////	DrawWithoutAnimation(0);
			////}

			vsplayergame_init();
			

			// Place pawns randomly
			for (int i = 0; i < (int)CP_Random_RangeInt(0, 6); i++)
			{
				PlaceRandomPiece(B_FIRSTPAWN, B_KING);
				PlaceRandomPiece(W_FIRSTPAWN, B_KING);
			}
		}
		else if (mainMenuClicked)
		{
			CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
		}
		
	}
	// WINSCREEN ================================================================================

	Generate_CoinSpray(0.0f, 0.0f, 50.0f, 5.0f, CP_Color_Create(255, 255, 255, 255), 0);

    game_menu_draw();

	// Game Timer
	DrawTimer(300.0f, 80.0f, 100.0f, (int)gameTimerInSeconds);

	if (turnTimer <= 5.0f)
	{
		PostEffect_Vignette(4.0f);
	}

	if (fadeInTimer > 0)
	{
		fadeInTimer -= CP_System_GetDt();
	}

	// Fade in Screen
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, CP_Math_LerpInt(0, 255, fadeInTimer / fadeInTimerMax)));
	CP_Graphics_DrawRect(CP_System_GetWindowWidth() / 2.0f, CP_System_GetWindowHeight() / 2.0f,(float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
}

void vsplayergame_exit()
{
	chessEngine_exit();

	//if (vsPlayerBoard != NULL)
	//{
	//	free(vsPlayerBoard);
	//}
	//Free the shared ability card images
	//Stop ability animations before freeing the card images
	card_logic_exit();
	//Free Blackjack images and clear both games
	blackjackExit();
    game_menu_exit();

	// Unload vsplayergame
	CP_Image_Free(bgNextTurnBtn);
	CP_Image_Free(bgNextTurnBtnHover);
	CP_Image_Free(bgTurnBanner);
	CP_Font_Free(vsPlayerFont);

	// Unload History Background
	UnloadHistoryBackground();

	// Unload Utils Background
	UnloadUtilsBackground(1);

	// Unload VFX Background
	VFX_Exit();
}

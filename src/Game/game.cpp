//---------------------------------------------------------
// file:	game.cpp
// author:	Haizal
// email:   haizal.chew@digipen.edu
//
// brief:    Main declaration for functions and variables
//           used in single player mode.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------


#include "cprocessing.h"
#include "../ChessEngine/chessengine.h"
#include "../Blackjack/blackjackengine.h"
#include "gamemechanics.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include "../CardLogic/cardlogic.h"
#include "../Animation/animation.h"
#include "../History/history.h"
#include "../bot/bot_ai.h"
#include "../VFX/vfx.h"
#include "../SFX/sfx.h"
#include "../Settings/settings.h"
#include <stdio.h>


CP_Color backgroundColor;

char** board = NULL;

char gameBoard[GRID][GRID] = {
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , 'k' , ' ' , ' ' , ' ' , ' ' }
};

Board_Settings vsBotBoardSettings = {
	130.0f,
	0.0f,
	0.0f
};

const char* bgTurnBtnPath = "Assets/Background/Background_Change_Button.png";
const char* bgTurnBtnHoverPath = "Assets/Background/Background_Change_Hover.png";
const char* vsBotFontPath = "Assets/Fonts/Knewave-Regular.ttf";

CP_Image bgTurnBtn;
CP_Image bgTurnBtnHover;

CP_Font vsBotFont = NULL;

int playerLife = 3;
int enemyLife = 3;
EVENT_WINSTATE vsBotWinState;

CharacterFaceExpressions faceExprs = FACE_NATURAL;
CharacterMouthExpressions mouthExprs = MOUTH_CLOSED;

// End turn button
const char* turn_labels[2] = { "END TURN", "AWAITING BOT..." };
button TurnButton;

// Game padding
float windowWidth;
float windowHeight;
float paddingX = 50.0f;
float paddingY = 20.0f;

// Mouse inputs
float mouseX;
float mouseY;

static float fadeInTimer = 0.0f;
static const float fadeInTimerMax = 2.0f;

int isPlayingAgainstBot = 1;

void game_init()
{
	windowWidth = (float)CP_System_GetWindowWidth();
	windowHeight = (float)CP_System_GetWindowHeight();

	backgroundColor = CP_Color_Create(43, 23, 23, 255);

	vsBotBoardSettings.squareSize = (CP_System_GetWindowWidth() / 2.0f) / 7.5f;
	vsBotBoardSettings.positionY = CP_System_GetWindowHeight() / 2.0f;
	vsBotBoardSettings.positionX = 20.0f + (vsBotBoardSettings.squareSize * 4.0f);

	board = InitBoard(gameBoard);

	bgTurnBtn = CP_Image_Load(bgTurnBtnPath);
	bgTurnBtnHover = CP_Image_Load(bgTurnBtnHoverPath);
	vsBotFont = CP_Font_Load(vsBotFontPath);
	
	chessEngine_init(board);
	bot_init(3);
	bot_place_king();
	//Set up the ability hand so Blackjack wins can give it a card
	//This also clears old rewards and ability animations before starting the new chess game
	card_logic_init();
	//Single-player bot mode: keep the bot hand and Blackjack tab independent
	//from the two-player Blackjack layout.
	blackjackInit(false);
    game_menu_init();

	gameTurnState = TURN_PLAYER;

	TurnButton.baseColor = CP_Color_Create(255, 255, 255, 255);
	TurnButton.hoverColor = CP_Color_Create(100, 100, 100, 255);
	TurnButton.height = CP_Image_GetHeight(bgTurnBtn) * 0.8f;
	TurnButton.width = CP_Image_GetWidth(bgTurnBtn) * 0.8f;
	TurnButton.label = turn_labels[0];
	TurnButton.x = windowWidth - 20.0f - (TurnButton.width / 2);
	TurnButton.y = windowHeight / 2 + 35.0f;


	// Initialize History Background
	InitHistoryBackground();

	// Initialize Utils Background
	initUtilsBackground(1);

	// Initialize VFX
	VFX_Init();

	// Initalize counter Triggers
	ResetGameMessageTrigger();

	// Initalize Enemy Screens
	InitEnemyProfile();
	faceExprs = FACE_NATURAL;
	mouthExprs = MOUTH_CLOSED;

	// Place pawns randomly
	for (int i = 0; i < (int)CP_Random_RangeInt(0, 6); i++)
	{
		PlaceRandomPiece(B_FIRSTPAWN, B_KING);
		PlaceRandomPiece(W_FIRSTPAWN, B_KING);
	}
	fadeInTimer = fadeInTimerMax;
	isPlayingAgainstBot = 1;
	complete = 1;
}

void game_update()
{
	//Check if mini setting menu is open
    if (settingButtonHandler() == true) return; 

	windowWidth = (float)CP_System_GetWindowWidth();
	windowHeight = (float)CP_System_GetWindowHeight();

	mouseX = CP_Input_GetMouseX();
	mouseY = CP_Input_GetMouseY();

	//basicFrameRateCounter();

	//if (CP_Input_KeyDown(KEY_Q))
	//{
	//	CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
	//}

	PostEffect_ScreenShake(0.5f, 30.0f);

	CP_Graphics_ClearBackground(backgroundColor);

	// HISTORY BOARD ============================================================================
	DrawHistoryMessageBoard();
	// HISTORY BOARD ============================================================================


	// CHESS FUNCTIONS ==========================================================================
	chessEngine_update(vsBotBoardSettings);


	// NEXT TURN
	static float sizeAnimTrigger = 1.0f;
	float speed = 4.0f;

	if (sizeAnimTrigger < 1.0f)
		sizeAnimTrigger += CP_System_GetDt() * speed;

	bool isTurnGreyOut = complete && turnTimer < 28.0f && gameTurnState == TURN_PLAYER; //COMMENTED OUT FOR DEBUGGING

	CP_Image_Draw(bgTurnBtn, TurnButton.x, TurnButton.y, TurnButton.width * sizeAnimTrigger, TurnButton.height * sizeAnimTrigger, isTurnGreyOut ? 255 : 100);

	CP_Settings_TextSize(60.0f * sizeAnimTrigger);
	vsBotFont = CP_Font_Load(vsBotFontPath);
	CP_Font_Set(vsBotFont);

	if (IsMouseOverButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), TurnButton) && gameTurnState == TURN_PLAYER)
	{
		if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT) && isTurnGreyOut)
		{
			NewTurn();
			sizeAnimTrigger = 0.7f;
		}

		if (isTurnGreyOut)
		CP_Image_Draw(bgTurnBtnHover, TurnButton.x, TurnButton.y, TurnButton.width * sizeAnimTrigger, TurnButton.height * sizeAnimTrigger, 255);
		CP_Settings_Fill(isTurnGreyOut ? CP_Color_Create(255, 255, 255, 255) : CP_Color_Create(0, 0, 0, 100));
	}
	else
	{
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, isTurnGreyOut ? 255 : 100));
	}

	CP_Font_DrawText(gameTurnState == TURN_PLAYER ? turn_labels[0] : turn_labels[1], TurnButton.x, TurnButton.y);

	char buffer[20];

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
	CP_Font_DrawText(buffer, TurnButton.x - TurnButton.width / 4 , TurnButton.y + TurnButton.height / 2 + 10.0f);


	
	// HEALTH =======================================================================================
	// Player 1 health
	DrawHealth(blackMoves, CP_System_GetWindowWidth() - BG_UTILS_HLTH_WIDTH - BG_PADDING * 1.0f, CP_System_GetWindowHeight() / 2.0f + BG_PADDING * 3.0f, 0);
	CP_Settings_Fill(CP_Color_Create(179, 127, 123, 255));
	CP_Settings_TextSize(80.0f);
	CP_Font_DrawText("BLACK'S", CP_System_GetWindowWidth() - BG_UTILS_HLTH_WIDTH + 20.0f, CP_System_GetWindowHeight() / 2 + BG_PADDING * 3.6f);

	if (gameTurnState == TURN_PLAYER)
		DrawMoves(blackMoves, CP_System_GetWindowWidth() - BG_UTILS_HLTH_WIDTH - BG_PADDING * 2.5f, CP_System_GetWindowHeight() / 2 + BG_PADDING * 2.8f);

	// HEALTH =======================================================================================

	static CP_Vector explPos = { 0 };
	static int explosionToGenerate = 0;

	if (isWhiteKingEaten)
	{
		if (vsBotWinState != EVENT_WIN)
		{
			Play_SFX(SFX_GAMEWIN);
			Play_SFX(CARDSFX_FIREBALL);
			faceExprs = FACE_SHOCK;
			mouthExprs = MOUTH_SHOCK;
			playerLife--;
			isShaking = 1;
			toGenerateExplosionAmount++;
			explPos = BoardPositionToScreenCoordinates(vsBotBoardSettings, isWhiteKingEaten);
			vsBotWinState = EVENT_WIN;
		}
	}
	else if (isBlackKingEaten)
	{
		if (vsBotWinState != EVENT_LOSE)
		{
			Play_SFX(SFX_GAMELOSE);
			Play_SFX(CARDSFX_FIREBALL);
			faceExprs = FACE_NATURAL;
			mouthExprs = MOUTH_SMILE;
			bot.lives--;
			isShaking = 1;
			toGenerateExplosionAmount++;
			explPos = BoardPositionToScreenCoordinates(vsBotBoardSettings, isWhiteKingEaten);
			vsBotWinState = EVENT_LOSE;
		}
	}
	else
	{
		vsBotWinState = EVENT_INPROGRESS;
	}


	// VFX ======================================================================================
	Generate_Explosion(explPos.x + vsBotBoardSettings.squareSize / 2, explPos.y + vsBotBoardSettings.squareSize / 2, 40.0f, 1.0f, CP_Color_Create(255, 255, 255, 255), 0);
	Generate_GroundPlace(9.0f, 200.0f, 3.0f, CP_Color_Create(220, 220, 200, 255));
	Generate_FlamesFlicker(CP_Input_GetMouseX(), CP_Input_GetMouseY(), 9.0f, 100.0f, 3.0f, 20, 0.3f,
		CP_Color_Create(CP_Random_RangeInt(220, 255)/*255*/, CP_Random_RangeInt(120, 180)/*127*/, CP_Random_RangeInt(20, 50)/*39*/, 255));
	Generate_AddWarningText(CP_System_GetWindowWidth() / 2.0f, CP_System_GetWindowHeight() / 2.0f,
		60.0f, 100.0f, 3.0f, "GENERATOR", CP_Color_Create(255, 100, 100, 255));
	// ==========================================================================================


	// Enemy profile
	mouthExprs = (gameTurnState == TURN_OPPONENT) ? MOUTH_SMILE : MOUTH_CLOSED;
		

	DrawEnemyProfile(faceExprs, mouthExprs);

	//Update ability cards and any waiting Blackjack reward
	//Update rewards and the card animation
	card_logic_update(vsBotBoardSettings, 1);

	//The bot uses an automatic secondary-hand update so rewards do not need a click.
	card_logic_update_secondary(vsBotBoardSettings, 1);
	//Run once per frame , otherwise a reward can start an animation but never move towards the hand
	//Update_Draw(); //Play own turn ability card animations in single player too
	bot_update();

	// CHESS PROMOTION DRAWING ==================================================================
	for (int i = 10; i <= 80; i += 70)
	{
		for (int j = 1; j <= 8; j++)
		{
			int boardPosition = i + j;
			if (CheckIfPawnReachedEnd(GetPieceTypeFromBoardPosition(boardPosition), boardPosition))
			{
				DrawPawnPromotion(GetPieceTypeFromBoardPosition(boardPosition), vsBotBoardSettings, boardPosition);
			}
		}
	}
	// CHESS PROMOTION DRAWING ==================================================================

	//Update Blackjack beside the board , draw it last so it stays on top
	blackjackUpdate();

	DrawGameMessages();

	// WINSCREEN ================================================================================
	if (gameTimerInSeconds <= 0.0f || vsBotWinState == EVENT_WIN || vsBotWinState == EVENT_LOSE)
	{
		int retryClicked = 0, mainMenuClicked = 0;

		if (gameTimerInSeconds <= 0.0f && vsBotWinState != EVENT_DRAW)
		{
			Play_SFX(SFX_GAMELOSE);
			vsBotWinState = EVENT_DRAW;
		}

		DrawWinLoseScreen(vsBotWinState, &retryClicked, &mainMenuClicked);

		if (retryClicked)
		{
			faceExprs = FACE_NATURAL;
			mouthExprs = MOUTH_CLOSED;
			vsBotWinState = EVENT_INPROGRESS;

			//board = InitBoard(gameBoard);
			//chessEngine_init(board);
			//blackjackInit(false);
			//card_logic_init();
			//complete = 1;

			//// Initalize counter Triggers
			//ResetGameMessageTrigger();

			game_init();

			// Place pawns randomly
			for (int i = 0; i < (int)CP_Random_RangeInt(0, 6); i++)
			{
				PlaceRandomPiece(B_FIRSTPAWN, B_KING);
				PlaceRandomPiece(W_FIRSTPAWN, B_KING);
			}

			//bot_place_king();
		}
		else if (mainMenuClicked)
		{
			CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
		}

	}
	// WINSCREEN ================================================================================

	Generate_CoinSpray(0.0f, 0.0f, 50.0f, 5.0f, CP_Color_Create(255, 255, 255, 255), 0);

	game_menu_draw();

	if (turnTimer <= 5.0f)
	{
		PostEffect_Vignette(4.0f);
	}

	// Game Timer
	DrawTimer(CP_System_GetWindowWidth() - 300.0f, 40.0f, 100.0f, (int)gameTimerInSeconds);

	if (fadeInTimer > 0)
	{
		fadeInTimer -= CP_System_GetDt();
	}

	// Fade in Screen
	CP_Settings_Fill(CP_Color_Create(0, 0, 0, CP_Math_LerpInt(0, 255, fadeInTimer / fadeInTimerMax)));
	CP_Graphics_DrawRect(CP_System_GetWindowWidth() / 2.0f, CP_System_GetWindowHeight() / 2.0f, (float)CP_System_GetWindowWidth(), (float)CP_System_GetWindowHeight());
}

void game_exit()
{
	CP_Image_Free(bgTurnBtn);
	CP_Image_Free(bgTurnBtnHover);
	CP_Font_Free(vsBotFont);

	//free(board);
	chessEngine_exit();
	//Free the ability card images
	//Clear ability animations before freeing their images
	card_logic_exit();
	//Free Blackjack images and clear its game
	blackjackExit();

	// Unload History Background
	UnloadHistoryBackground();

	// Unload Utils Background
	UnloadUtilsBackground(1);

	// Unload VFX Background
	VFX_Exit();
    game_menu_exit();

	// Unload Enemy Screen
	ExitEnemyProfile();

	isPlayingAgainstBot = 0;
}

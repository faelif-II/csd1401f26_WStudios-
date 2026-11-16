#include "cprocessing.h"
#include "../ChessEngine/chessengine.h"
#include "../Blackjack/blackjackengine.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include "../CardLogic/cardlogic.h"
#include "../Animation/animation.h"
#include "../History/history.h"
#include "../bot/bot_ai.h"
#include "../VFX/vfx.h"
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

int playerLife = 3;
// int enemyLife = 3;
EVENT_WINSTATE gameWinState;

// End turn button
const char* turn_labels[2] = { "Next Turn", "Opponent's Turn" };
button TurnButton;

// Game padding @TODO: Edit for both fullscreen and for 1920 x 1080 default setting
float windowWidth;
float windowHeight;
float paddingX = 50.0f;
float paddingY = 20.0f;

// Mouse inputs
float mouseX;
float mouseY;

void DrawEnemyProfile()
{
	float width = 360.0f;
	float height = 420.0f;

	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(13, 6, 6, 255));
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Graphics_DrawRect(windowWidth / 2 + boardSettings.squareSize, 180.0f + paddingY, width, height);

	// Enemy Health
	DrawHealth(bot.lives, windowWidth / 2 + boardSettings.squareSize + paddingX, 180.0f + paddingY + height - 10.0f, 1);
}

void DrawGameHistory()
{

}

// Next turn Button control
//void DrawNextTurnButton(button TurnButton)
//{
//	TurnButton.x = windowWidth - 20.0f - (TurnButton.width / 2);
//	TurnButton.y = windowHeight / 2;
//
//	if (IsMouseOverButton(mouseX, mouseY, TurnButton))
//	{
//		if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
//		{
//			NewTurn(board);
//		}
//
//		CP_Settings_Fill(TurnButton.hoverColor);
//	}
//	else
//	{
//		CP_Settings_Fill(TurnButton.baseColor);
//	}
//
//	CP_Settings_RectMode(CP_POSITION_CENTER);
//	CP_Graphics_DrawRect(TurnButton.x, TurnButton.y, TurnButton.width, TurnButton.height);
//
//	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
//	CP_Settings_TextSize(50.0f);
//	CP_Font_DrawText(gameTurnState == TURN_PLAYER ? turn_labels[0] : turn_labels[1], TurnButton.x, TurnButton.y);
//}

void game_init()
{
	windowWidth = CP_System_GetWindowWidth();
	windowHeight = CP_System_GetWindowHeight();

	backgroundColor = CP_Color_Create(43, 23, 23, 255);

	boardSettings.squareSize = (CP_System_GetWindowWidth() / 2.0f) / 7.5;
	boardSettings.positionY = CP_System_GetWindowHeight() / 2.0f;
	boardSettings.positionX = 20.0f + (boardSettings.squareSize * 4.0f);

	board = InitBoard(gameBoard);
	chessEngine_init(board);
	bot_init(3);
	bot_place_king();
	//Set up the ability hand so Blackjack wins can give it a card
	//This also clears old rewards and ability animations before starting the new chess game
	card_logic_init();
	//Single player , start with 1 coin and the right Blackjack tab closed
	blackjackInit(false);
    game_menu_init();

	gameTurnState = TURN_PLAYER;

	TurnButton.baseColor = CP_Color_Create(255, 255, 255, 255);
	TurnButton.hoverColor = CP_Color_Create(100, 100, 100, 255);
	TurnButton.height = 80.0f;
	TurnButton.width = 400.0f;
	TurnButton.label = turn_labels[0];
	TurnButton.x = windowWidth - 20.0f - (TurnButton.width / 2);
	TurnButton.y = windowHeight / 2;


	// Initialize History Background
	InitHistoryBackground();

	// Initialize Utils Background
	initUtilsBackground(1);

	// Initialize VFX
	VFX_Init();
}

void game_update()
{
    if (game_menu_update() == true) return; //Settings pauses the match without resetting it
	windowWidth = CP_System_GetWindowWidth();
	windowHeight = CP_System_GetWindowHeight();

	mouseX = CP_Input_GetMouseX();
	mouseY = CP_Input_GetMouseY();

	basicFrameRateCounter();

	if (CP_Input_KeyDown(KEY_Q))
	{
		CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
	}

	CP_Graphics_ClearBackground(backgroundColor);

	//DrawChessBoard(boardSettings);

	//if (CP_Input_MouseDown(MOUSE_BUTTON_1))
	// RUNS CHESS SYSTEM
	chessEngine_update(boardSettings);

	if (isWhiteKingEaten)
	{
		if (gameWinState != EVENT_WIN)
		{
			playerLife--;
			gameWinState = EVENT_WIN;
		}
		CP_Settings_TextSize(60.0f);
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
		CP_Font_DrawText("YOU WIN!", windowWidth / 2, 140.0f);
	}
	else if (isBlackKingEaten)
	{
		if (gameWinState != EVENT_LOSE)
		{
			bot.lives--;
			gameWinState = EVENT_LOSE;
		}
		CP_Settings_TextSize(60.0f);
		CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
		CP_Font_DrawText("YOU LOSE!", windowWidth / 2, 140.0f);
	}
	else
	{
		gameWinState = EVENT_INPROGRESS;
	}

	// Player health
	//DrawHealth(playerLife, windowWidth / 2 + boardSettings.squareSize + paddingX, 180.0f);

	// Enemy profile
	DrawEnemyProfile();

	// History Chatboard
	DrawHistoryMessageBoard();

	// Next turn button
	TurnButton.x = windowWidth - 20.0f - (TurnButton.width / 2);
	TurnButton.y = windowHeight / 2;

	if (IsMouseOverButton(mouseX, mouseY, TurnButton))
	{
		if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
		{
			if (gameTurnState == TURN_PLAYER || blackjackBotTurnComplete() == true)
			{
			    NewTurn();
			}
		}

		CP_Settings_Fill(TurnButton.hoverColor);
	}
	else
	{
		CP_Settings_Fill(TurnButton.baseColor);
	}

	CP_Settings_RectMode(CP_POSITION_CENTER);
	CP_Graphics_DrawRect(TurnButton.x, TurnButton.y, TurnButton.width, TurnButton.height);

	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
	CP_Settings_TextSize(50.0f);
	CP_Font_DrawText(gameTurnState == TURN_PLAYER ? turn_labels[0] : turn_labels[1], TurnButton.x, TurnButton.y);


	//Update ability cards and any waiting Blackjack reward
//Update rewards and the card animation
	card_logic_update(boardSettings, 1);

	//The bot uses an automatic secondary-hand update so rewards do not need a click.
	card_logic_update_secondary(boardSettings, 1);
	//Run once per frame , otherwise a reward can start an animation but never move towards the hand
	//Update_Draw(); //Play own turn ability card animations in single player too
	bot_update();

	//Update Blackjack beside the board , draw it last so it stays on top
	blackjackUpdate(boardSettings.positionX, boardSettings.squareSize);
    game_menu_draw();
}

void game_exit()
{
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
}

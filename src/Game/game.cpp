#include "cprocessing.h"
#include "../ChessEngine/chessengine.h"
#include "../../blackjackengine.h"
#include "../MainMenu/mainmenu.h"
#include "../Utils/utils.h"
#include "../CardLogic/cardlogic.h"
#include <stdio.h>

// Event listener to check if player have won/lost in Chess
typedef enum EVENT_WINSTATE {
	EVENT_WIN,
	EVENT_LOSE,
	EVENT_INPROGRESS
} EVENT_WINSTATE;

CP_Color backgroundColor;

char** board = NULL;

char gameBoard[GRID][GRID] = {
					{ 'R' , 'N' , 'B' , 'K' , 'Q' , 'B' , 'N' , 'R' },
					{ 'F' , 'F' , 'F' , 'F' , 'F' , 'F' , 'F' , 'F' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' , ' ' },
					{ 'f' , 'f' , 'f' , 'f' , 'f' , 'f' , 'f' , 'f' },
					{ 'r' , 'n' , 'b' , 'k' , 'q' , 'b' , 'n' , 'r' }
};

//Boolean for Blackjack
bool blackjackActive = false;

float frameTimeElapsed = 0;
int playerLife = 3;
int enemyLife = 3;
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
	DrawHealth(enemyLife, windowWidth / 2 + boardSettings.squareSize + paddingX, 180.0f + paddingY + height - 10.0f);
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

	gameTurnState = TURN_PLAYER;



	TurnButton.baseColor = CP_Color_Create(255, 255, 255, 255);
	TurnButton.hoverColor = CP_Color_Create(100, 100, 100, 255);
	TurnButton.height = 80.0f;
	TurnButton.width = 400.0f;
	TurnButton.label = turn_labels[0];
	TurnButton.x = windowWidth - 20.0f - (TurnButton.width / 2);
	TurnButton.y = windowHeight / 2;
}

void game_update()
{
	windowWidth = CP_System_GetWindowWidth();
	windowHeight = CP_System_GetWindowHeight();

	mouseX = CP_Input_GetMouseX();
	mouseY = CP_Input_GetMouseY();

	if (frameTimeElapsed <= 1)
	{
		frameTimeElapsed += CP_System_GetDt();
	}
	else
	{
		basicFrameRateCounter();
		frameTimeElapsed = 0;
	}

	if (CP_Input_KeyDown(KEY_Q))
	{
		CP_Engine_SetNextGameState(main_menu_init, main_menu_update, main_menu_exit);
	}

	CP_Graphics_ClearBackground(backgroundColor);

	//DrawChessBoard(boardSettings);

	//if (CP_Input_MouseDown(MOUSE_BUTTON_1))
	// RUNS CHESS SYSTEM
	chessEngine_update(boardSettings);
	card_logic_update(boardSettings);

	if (isWhiteKingEaten)
	{
		if (gameWinState != EVENT_WIN)
		{
			enemyLife--;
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
			playerLife--;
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
	DrawHealth(playerLife, windowWidth / 2 + boardSettings.squareSize + paddingX, 180.0f);
	
	/*
	if (CP_Input_MouseTriggered(MOUSE_BUTTON_1) && !isPieceSelected)
	{
		if (gameTurnState == TURN_OPPONENT)
		{
			if (GetPieceTypeFromBoardPosition(
				MouseToBoardPosition(boardSettings, mousePosX, mousePosY), board) >= 10)
			{
				selectedPosition = MouseToBoardPosition(
					boardSettings, mousePosX, mousePosY);

				selectedPiece = GetPieceTypeFromBoardPosition(
					selectedPosition, board);

				isPieceSelected = 1;
			}
		}
		else
		{
			if (GetPieceTypeFromBoardPosition(
				MouseToBoardPosition(boardSettings, mousePosX, mousePosY), board) >= 0 &&
				GetPieceTypeFromBoardPosition(
					MouseToBoardPosition(boardSettings, mousePosX, mousePosY), board) < 10)
			{
				selectedPosition = MouseToBoardPosition(
					boardSettings, mousePosX, mousePosY);

				selectedPiece = GetPieceTypeFromBoardPosition(
					selectedPosition, board);

				isPieceSelected = 1;
			}
		}
	}

	if (CP_Input_MouseReleased(MOUSE_BUTTON_1) && isPieceSelected)
	{
		moveToPosition = MouseToBoardPosition(
			boardSettings, mousePosX, mousePosY);

		if (GetPieceTypeFromBoardPosition(selectedPosition, board) != EMPTY &&
			CheckIfValidMove(selectedPosition, moveToPosition, board))
		{
			board = UpdateBoardPosition(
				board, selectedPosition, moveToPosition);

			NewTurn();
		}

		selectedPosition = 0;
		selectedPiece = EMPTY;
		isPieceSelected = 0;
	}

	DrawAllPositions(
		chessPiecesAtlas, board, boardSettings, selectedPosition);

	if (CP_Input_MouseDown(MOUSE_BUTTON_1) && isPieceSelected)
	{
		DrawPiece(
			chessPiecesAtlas,
			selectedPiece,
			boardSettings.squareSize,
			mousePosX,
			mousePosY,
			0
		);
	}

	CP_Settings_TextSize(60.0f);
	sprintf_s(
		turn_label,
		"Turn: %s",
		gameTurnState == TURN_PLAYER ? "PLAYER" : "OPPONENT"
	);

	CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
	CP_Font_DrawText(turn_label, 200.0f, 70.0f);
	*/

	//When the Blackjack tab is clicked the functions will activate and draw the blackjack game 
	blackjackUpdate(0, &blackjackActive);
	blackjackDraw(0, &blackjackActive);

	// Enemy profile
	DrawEnemyProfile();
	
	// Next turn button
	TurnButton.x = windowWidth - 20.0f - (TurnButton.width / 2);
	TurnButton.y = windowHeight / 2;

	if (IsMouseOverButton(mouseX, mouseY, TurnButton))
	{
		if (CP_Input_MouseTriggered(MOUSE_BUTTON_LEFT))
		{
			NewTurn();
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
}

void game_exit()
{
	chessEngine_exit();
}

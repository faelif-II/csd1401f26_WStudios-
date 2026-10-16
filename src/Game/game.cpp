#include "cprocessing.h"
#include "../ChessEngine/chessengine.h"
#include "../../blackjackengine.h"
#include "../MainMenu/mainmenu.h"
#include <stdio.h>

enum TURN_STATE
{
	TURN_PLAYER,
	TURN_OPPONENT
};

CP_Color backgroundColor;
CP_Image chessPiecesAtlas;
Board_Settings boardSettings = {
	130.0f,
	0.0f,
	0.0f
};

char** board = NULL;

TURN_STATE gameTurnState;
PIECE_TYPE selectedPiece = EMPTY;

//Boolean for Blackjack
bool blackjackActive = false;


// Piece Selection
int selectedPosition = 0;
int moveToPosition = 0;
int isPieceSelected = 0;

float mousePosX;
float mousePosY;

char turn_label[32];


float frameTimeElapsed = 0;

void basicFrameRateCounter()
{
	char buffer[256] = { 0 };
	float currentFrameRate = CP_System_GetFrameRate();
	sprintf_s(buffer, 256, "%.1f FPS", currentFrameRate);
	CP_System_SetWindowTitle(buffer);
}


void NewTurn()
{
	gameTurnState = gameTurnState == TURN_PLAYER ? TURN_OPPONENT : TURN_PLAYER;

	//---------------------------
	blackjackActive = true;
	blackjackStart(gameTurnState);
	//--------------------------
}

void game_init(void) 
{
	backgroundColor = CP_Color_Create(200, 200, 200, 255);
	chessPiecesAtlas = CP_Image_Load("Assets/Chess_Pieces_Sprite.png");
	boardSettings.positionY = CP_System_GetWindowHeight() / 2.0f;
	boardSettings.positionX = CP_System_GetWindowWidth() / 2.0f;

	board = InitBoard();
	gameTurnState = TURN_PLAYER;


	//-------------------------

	blackjackActive = true;
	blackjackStart(gameTurnState);

	//--------------------------
}

void game_update(void)
{
	mousePosX = CP_Input_GetMouseX();
	mousePosY = CP_Input_GetMouseY();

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

	// Draw the chessboard behind the popup
	if (blackjackActive)
	{
		DrawChessBoard(boardSettings);
		DrawAllPositions(chessPiecesAtlas, board, boardSettings, selectedPosition);

		blackjackUpdate();
		blackjackDraw();

		if (!blackjackIsActive())
		{
			blackjackActive = false;
		}

		return; // Prevents chess input while Blackjack is open
	}

	DrawChessBoard(boardSettings);

	if (CP_Input_MouseDown(MOUSE_BUTTON_1))
	{
		if (GetPieceTypeFromBoardPosition(selectedPosition, board) != EMPTY)
		{
			DrawValidChessMoves(boardSettings, selectedPosition, board);
		}
	}

	DrawKingCheckWarning(boardSettings, board);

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
}

void game_exit(void)
{
	CP_Image_Free(chessPiecesAtlas);
}

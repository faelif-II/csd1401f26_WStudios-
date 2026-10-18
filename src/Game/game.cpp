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
int playerLife = 3;
int enemyLife = 3;
EVENT_WINSTATE gameWinState;
CP_Color backgroundColor;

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

void basicFrameRateCounter()
{
	char buffer[256] = { 0 };
	float currentFrameRate = CP_System_GetFrameRate();
	sprintf_s(buffer, 256, "%.1f FPS", currentFrameRate);
	CP_System_SetWindowTitle(buffer);
}

void DrawHeart(float size, float posX, float posY)
{
	gameTurnState = gameTurnState == TURN_PLAYER ? TURN_OPPONENT : TURN_PLAYER;

	// Every player turn the player gets a coin, Only for player turn 
	if (gameTurnState == TURN_PLAYER)
	{
		blackjackAddCoin();
	}
	CP_Graphics_BeginShape();
	CP_Graphics_AddVertex((0 * size) + posX, (0 * size) + posY);
	CP_Graphics_AddVertex((-1 * size) + posX, (-1 * size) + posY);
	CP_Graphics_AddVertex((-2 * size) + posX, (-2 * size) + posY);
	CP_Graphics_AddVertex((-3 * size) + posX, (-3 * size) + posY);
	CP_Graphics_AddVertex((-3 * size) + posX, (-4 * size) + posY);
	CP_Graphics_AddVertex((-2 * size) + posX, (-5 * size) + posY);
	CP_Graphics_AddVertex((-1 * size) + posX, (-5 * size) + posY);
	CP_Graphics_AddVertex((0 * size) + posX, (-4 * size) + posY);
	CP_Graphics_AddVertex((1 * size) + posX, (-5 * size) + posY);
	CP_Graphics_AddVertex((2 * size) + posX, (-5 * size) + posY);
	CP_Graphics_AddVertex((3 * size) + posX, (-4 * size) + posY);
	CP_Graphics_AddVertex((3 * size) + posX, (-3 * size) + posY);
	CP_Graphics_AddVertex((2 * size) + posX, (-2 * size) + posY);
	CP_Graphics_AddVertex((1 * size) + posX, (-1 * size) + posY);
	CP_Graphics_AddVertex((0 * size) + posX, (0 * size) + posY);
	CP_Graphics_EndShape();
}

void DrawHealth(int health, int posX, int posY)
{
	CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
	for (int i = 0; i < 3; i++)
	{
		i < health ? CP_Settings_Fill(CP_Color_Create(255, 0, 0, 255)) : CP_Settings_NoFill();
		DrawHeart(15.0f, posX + (i * 100.0f), posY);
	}
}

void DrawEnemyProfile()
{
	float width = 360.0f;
	float height = 420.0f;

	CP_Settings_NoStroke();
	CP_Settings_Fill(CP_Color_Create(100, 100, 100, 255));
	CP_Settings_RectMode(CP_POSITION_CORNER);
	CP_Graphics_DrawRect(windowWidth / 2 + boardSettings.squareSize, 180.0f + paddingY, width, height);

	// Enemy Health
	DrawHealth(enemyLife, windowWidth / 2 + boardSettings.squareSize + paddingX, 180.0f + paddingY + height - 10.0f);
}

void DrawGameHistory()
{

}

// Next turn Button control
void DrawNextTurnButton()
{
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

void game_init()
{
	windowWidth = CP_System_GetWindowWidth();
	windowHeight = CP_System_GetWindowHeight();

	backgroundColor = CP_Color_Create(200, 200, 200, 255);
	chessEngine_init();

	board = InitBoard();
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

	DrawChessBoard(boardSettings);

	if (CP_Input_MouseDown(MOUSE_BUTTON_1))
	// RUNS CHESS SYSTEM
	chessEngine_update();
	card_logic_update();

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


	//When the Blackjack tab is clicked the functions will activate and draw the blackjack game 
	blackjackUpdate();
	blackjackDraw();
	blackjackActive = blackjackIsActive();
	// Enemy profile
	DrawEnemyProfile();
	
	// Next turn button
	DrawNextTurnButton();
}

void game_exit()
{
	chessEngine_exit();
}

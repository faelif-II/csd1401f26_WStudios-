//---------------------------------------------------------
// file:     chessengine.h
// author:   Haizal
// email:    haizal.chew@digipen.edu			       
//
// brief:    Main declaration for functions and variables
//           used in chess.
//           Chess engine is used for the entire game of chess
//           such as board allocation, piece creation and
//           destruction, piece movement, and cooldown timings.
//
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#pragma once

#include <list>

#define GRID 8
#define COOLDOWN_MAXSIZE 32
#define MAXTIME_TURN 30.0f
#define GAME_LENGTH_IN_SECONDS 600.0f

enum PIECE_TYPE
{
    EMPTY = -1,
    B_PAWN,
    B_FIRSTPAWN,
    B_KNIGHT,
    B_BISHOP,
    B_ROOK,
    B_QUEEN,
    B_KING,
    W_PAWN = 10,
    W_FIRSTPAWN,
    W_KNIGHT,
    W_BISHOP,
    W_ROOK,
    W_QUEEN,
    W_KING
};

struct Board_Settings
{
    float squareSize;
    float positionX;
    float positionY;
};

enum TURN_STATE : unsigned int
{
    TURN_PLAYER,
    TURN_OPPONENT
};

// Event listener to check if player have won/lost in Chess
enum EVENT_WINSTATE {
    EVENT_WIN,
    EVENT_LOSE,
    EVENT_INPROGRESS,
    EVENT_DRAW
};

struct PieceCooldown
{
    int boardPosition;
    int cooldownCount;
};

//extern Board_Settings boardSettings;
extern Board_Settings activeBoard;
extern TURN_STATE gameTurnState;
extern CP_Image chessPiecesAtlas;
extern PIECE_TYPE selectedPiece;
extern int selectedPosition;
extern int moveToPosition;
extern int isPieceSelected;
extern char turn_label[32];
extern int turnCount;
extern int whiteMoves;
extern int blackMoves;
extern float turnTimer;
extern float gameTimerInSeconds;

extern int isWhiteKingEaten;
extern int isBlackKingEaten;
extern int isAOEActive;
extern int isKingProtected;
extern CP_Image swapIcon;
extern int isSWAPActive;
extern int isSwapping;

char** InitBoard(const char board[GRID][GRID]);
void DrawChessBoard(Board_Settings boardSettings);
void DrawPiece(PIECE_TYPE type, float rectSize, float posX, float posY, int isCornerAlign, int alpha = 255);
int MouseToBoardPosition(Board_Settings boardSettings, float mousePosX, float mousePosY);
CP_Vector BoardPositionToScreenCoordinates(Board_Settings boardSettings, int boardPos);
PIECE_TYPE GetPieceType(char piece);
PIECE_TYPE GetPieceTypeFromBoardPosition(int boardPos);
//char** UpdateBoardPosition(char** boardData, int fromPos, int toPos);
void UpdateBoardPosition(int fromPos, int toPos);
void DrawAllPositions(Board_Settings boardSettings, int ignoreDrawPosition);
char* InitChessBoard(void);
int CheckIfValidMove(int piecePos, int moveToPos);
void DrawValidChessMoves(Board_Settings boardSettings, int piecePos);
void DrawKingCheckWarning(Board_Settings boardSettings);
void AddPieceToBoard(PIECE_TYPE ptype, int boardPos, PIECE_TYPE cooldownType = EMPTY);
std::list<int> GetNeighbourTiles(int boardPos, int size);
void RemovePieceFromBoard(int boardPos);
void DrawValidSummonArea(Board_Settings boardSettings, PIECE_TYPE pType);
int isSummonOnValidPosition(int boardPos, PIECE_TYPE pType);
void AddToListCooldown(int boardPos, PIECE_TYPE ptype);
void UpdateCooldownOnNewTurn();
void ClearAllCooldownOnBoard();
int CheckIfPieceHasACooldown(int boardPos);
void ClearCooldownOnBoardPosition(int boardPos);
void DrawCooldownOnBoard(Board_Settings boardset);
void StartSwap(int startPos);
//void ResetGameMenu(EVENT_WINSTATE *event, char** gameBoard, int player1Health, int player2Health);
void GetCurrentState(EVENT_WINSTATE* event);
void CompleteBotSwap(int startPos, int endPos);
void DrawMoves(int moves, float posX, float posY);
void DrawPawnPromotion(PIECE_TYPE pawnType, Board_Settings boardsettings, int boardPos);
int CheckIfPawnReachedEnd(PIECE_TYPE pawnType, int boardPos);
void PlaceRandomPiece(PIECE_TYPE piece, PIECE_TYPE cooldownType);

void NewTurn();

void chessEngine_init(char** gameBoard);
void chessEngine_update(Board_Settings boardSettings);
void chessEngine_exit(void);

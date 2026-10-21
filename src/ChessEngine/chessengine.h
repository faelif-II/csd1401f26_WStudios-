#pragma once

#include <list>

#define GRID 8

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

enum TURN_STATE
{
    TURN_PLAYER,
    TURN_OPPONENT
};

extern Board_Settings boardSettings;
extern TURN_STATE gameTurnState;
extern CP_Image chessPiecesAtlas;
extern PIECE_TYPE selectedPiece;
extern int selectedPosition;
extern int moveToPosition;
extern int isPieceSelected;
extern float mousePosX;
extern float mousePosY;
extern char turn_label[32];

extern int isWhiteKingEaten;
extern int isBlackKingEaten;
extern int isAOEActive;

char** InitBoard(char board[GRID][GRID]);
void DrawChessBoard(Board_Settings boardSettings);
void DrawPiece(PIECE_TYPE type, float rectSize, float posX, float posY, int isCornerAlign);
int MouseToBoardPosition(Board_Settings boardSettings, float mousePosX, float mousePosY);
PIECE_TYPE GetPieceType(char piece);
PIECE_TYPE GetPieceTypeFromBoardPosition(int boardPos, char** boardData);
//char** UpdateBoardPosition(char** boardData, int fromPos, int toPos);
void UpdateBoardPosition(int fromPos, int toPos);
void DrawAllPositions(char** boardData, Board_Settings boardSettings, int ignoreDrawPosition);
char* InitChessBoard(void);
int CheckIfValidMove(int piecePos, int moveToPos, char** board);
void DrawValidChessMoves(Board_Settings boardSettings, int piecePos, char** board);
void DrawKingCheckWarning(Board_Settings boardSettings, char** board);
void AddPieceToBoard(PIECE_TYPE ptype, int boardPos);
std::list<int> GetNeighbourTiles(int boardPos, int size);
void RemovePieceFromBoard(int boardPos);

void NewTurn();

void chessEngine_init(char** gameBoard);
void chessEngine_update(Board_Settings boardSettings);
void chessEngine_exit(void);

#include "cprocessing.h"
#include "chessengine.h"
#include "../Blackjack/blackjackengine.h"
#include "../CardLogic/cardlogic.h"
#include "../Utils/utils.h"
#include "../History/history.h"
#include "../VFX/vfx.h"
#include "../Animation/animation.h"
#include "../Game/gamemechanics.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <list>



// Uppercase represent white / Lowercase represent black
// Using FEN string to store board data
//char init_board[] = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR";
//
//char* InitChessBoard(void)
//{
//    return init_board;
//}

CP_Image chessPiecesAtlas;
CP_Image swapIcon;
char** universalGameBoard = NULL;
EVENT_WINSTATE currentGameState;

Board_Settings activeBoard = { 0 };

int isAOEActive = 0;
int isSWAPActive = 0;
int lastMove = 0;

PieceCooldown cooldownList[COOLDOWN_MAXSIZE] = { { 0, 0 } }; // Max size

char** InitBoard(char board[GRID][GRID])
{
    char** newBoard = (char**)malloc(GRID * sizeof(char*));
    if (newBoard == NULL)
    {
        return NULL;
    }


    for (int i = 0; i < GRID; i++)
    {
        newBoard[i] = (char*)malloc(GRID * sizeof(char));

        if (newBoard[i] == NULL)
        {
            for (int j = 0; j < i; j++)
            {
                free(newBoard[j]);
            }
            free(newBoard);
            return NULL;
        }
    }

    for (int i = 0; i < GRID; i++)
    {
        for (int j = 0; j < GRID; j++)
        {
            newBoard[i][j] = board[i][j];
        }
    }

    return newBoard;
}

PIECE_TYPE GetPieceType(char piece)
{
    switch (piece)
    {
    case 'p': return B_PAWN;
    case 'f': return B_FIRSTPAWN;
    case 'n': return B_KNIGHT;
    case 'b': return B_BISHOP;
    case 'r': return B_ROOK;
    case 'q': return B_QUEEN;
    case 'k': return B_KING;
    case 'P': return W_PAWN;
    case 'F': return W_FIRSTPAWN;
    case 'N': return W_KNIGHT;
    case 'B': return W_BISHOP;
    case 'R': return W_ROOK;
    case 'Q': return W_QUEEN;
    case 'K': return W_KING;
    default: return EMPTY;
    }
}
char GetCharPiece(PIECE_TYPE ptype)
{
    switch (ptype)
    {
    case B_PAWN: return 'p';
    case B_FIRSTPAWN: return 'f';
    case B_KNIGHT: return 'n';
    case B_BISHOP: return 'b';
    case B_ROOK: return 'r';
    case B_QUEEN: return 'q';
    case B_KING: return 'k';
    case W_PAWN: return 'P';
    case W_FIRSTPAWN: return 'F'; 
    case W_KNIGHT: return 'N';
    case W_BISHOP: return 'B';
    case W_ROOK: return 'R';
    case W_QUEEN: return 'Q';
    case W_KING: return 'K';
    case EMPTY:
    default: return ' ';
    }
}

const char* GetPieceName(PIECE_TYPE ptype)
{
    switch (ptype)
    {
    case B_PAWN: 
    case B_FIRSTPAWN: return "BLACK PAWN";
    case B_KNIGHT: return "BLACK KNIGHT";
    case B_BISHOP: return "BLACK BISHOP";
    case B_ROOK: return "BLACK ROOK";
    case B_QUEEN: return "BLACK QUEEN";
    case B_KING: return "BLACK KING";
    case W_PAWN:
    case W_FIRSTPAWN: return "WHITE PAWN";
    case W_KNIGHT: return "WHITE KNIGHT";
    case W_BISHOP: return "WHITE BISHOP";
    case W_ROOK: return "WHITE ROOK";
    case W_QUEEN: return "WHITE QUEEN";
    case W_KING: return "WHITE KING";
    case EMPTY:
    default: return "EMPTY";
    }
}

PIECE_TYPE GetPieceTypeFromBoardPosition(int boardPos)
{
    int row = CP_Math_ClampInt(boardPos / 10 - 1, 0, GRID - 1);
    int column = CP_Math_ClampInt(boardPos % 10 - 1, 0, GRID - 1);

    return boardPos ? GetPieceType(universalGameBoard[row][column]) : EMPTY;
}

// returns as AB integer, where A position is Column, B position is row, return 0 if outside of board
int MouseToBoardPosition(Board_Settings boardSettings, float mousePosX, float mousePosY)
{
    int row = 0, column = 0;
    row = (int)roundf((mousePosX - boardSettings.positionX + boardSettings.squareSize / 2) / boardSettings.squareSize) + (GRID / 2);
    column = (int)roundf((mousePosY - boardSettings.positionY + boardSettings.squareSize / 2) / boardSettings.squareSize) + (GRID / 2);

    // Invalid Position
    {
        if (row < 1 || row > GRID || column < 1 || column > GRID)
        {
            return 0;
        }
    }

    return column * 10 + row;
}

CP_Vector BoardPositionToScreenCoordinates(Board_Settings boardSettings, int boardPos)
{
    CP_Vector pos;

    int bRow = boardPos % 10 - 1;
    int bColumn = boardPos / 10 - 1;

    pos.x = boardSettings.positionX + ((bRow - (GRID / 2)) * boardSettings.squareSize);
    pos.y = boardSettings.positionY + ((bColumn - (GRID / 2)) * boardSettings.squareSize);

    return pos;
}

int CheckIfValidMove(int piecePos, int moveToPos)
{
    if (moveToPos == 0)
    {
        return 0;
    }

    PIECE_TYPE pieceTypePosition = GetPieceTypeFromBoardPosition(piecePos);
    PIECE_TYPE moveTypePosition = GetPieceTypeFromBoardPosition(moveToPos);

    if (pieceTypePosition >= 10)
    {
        if (moveTypePosition >= 10)
        {
            return 0;
        }
    }
    else if (pieceTypePosition < 10 && moveTypePosition >= 0)
    {
        if (moveTypePosition < 10)
        {
            return 0;
        }
    }

    // CHESS RULES
    int pieceColumn = piecePos / 10;
    int pieceRow = piecePos % 10;
    
    int moveToColumn = moveToPos / 10;
    int moveToRow = moveToPos % 10;
    int a = 1;
    int b = 0;

    if (isKingProtected && (moveTypePosition == B_KING || moveTypePosition == W_KING))
    {
        return 0;
    }

    switch (GetPieceTypeFromBoardPosition(piecePos))
    {
        case W_FIRSTPAWN:
        if (pieceColumn + 2 == moveToColumn && pieceRow == moveToRow)
        {
            if (GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) < 10 &&
                GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) >= 0 ||
                (GetPieceTypeFromBoardPosition((moveToColumn - 1) * 10 + moveToRow) < 10 &&
                 GetPieceTypeFromBoardPosition((moveToColumn - 1) * 10 + moveToRow) >= 0))
            {
                return 0;
            }
            else
            {
                return 1;
            }
        }
        case W_PAWN:
            if (pieceColumn + 1 == moveToColumn && pieceRow == moveToRow)
            {
                if (GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) < 10 &&
                    GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) >= 0)
                {
                    return 0;
                }
                else
                {
                    return 1;
                }
            }
            if (pieceColumn + 1 == moveToColumn && pieceRow + 1 == moveToRow)
            {
                if (GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) < 10 &&
                    GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) >= 0)
                {
                    return 1;
                }

            }
            if (pieceColumn + 1 == moveToColumn && pieceRow - 1 == moveToRow)
            {
                if (GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) < 10 &&
                    GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) >= 0)
                {
                    return 1;
                }
            }

            break;
        case B_FIRSTPAWN:
            if (pieceColumn - 2 == moveToColumn && pieceRow == moveToRow)
            {
                if (GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) >= 10 ||
                    GetPieceTypeFromBoardPosition((moveToColumn + 1) * 10 + moveToRow) >= 10)
                {
                    return 0;
                }
                else
                {
                    return 1;
                }
            }
        case B_PAWN:
            if (pieceColumn - 1 == moveToColumn && pieceRow == moveToRow)
            {
                if (GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) >= 10)
                {
                    return 0;
                }
                else
                {
                    return 1;
                }
            }
            if (pieceColumn - 1 == moveToColumn && pieceRow - 1 == moveToRow)
            {
                if (GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) >= 10)
                {
                    return 1;
                }
            }
            if (pieceColumn - 1 == moveToColumn && pieceRow + 1 == moveToRow)
            {
                if (GetPieceTypeFromBoardPosition(moveToColumn * 10 + moveToRow) >= 10)
                {
                    return 1;
                }
            }

            break;
        case W_ROOK:
        case B_ROOK:
            if (pieceRow == moveToRow)
            {
                // LOS implementation
                if (pieceColumn > moveToColumn)
                {
                    while (pieceColumn - a > moveToColumn)
                    {
                        if (GetPieceTypeFromBoardPosition((pieceColumn - a) * 10 + pieceRow) != EMPTY)
                        {
                            return 0;
                        }
                        a++;
                    }
                }
                else
                {
                    while (pieceColumn + a < moveToColumn)
                    {
                        if (GetPieceTypeFromBoardPosition((pieceColumn + a) * 10 + pieceRow) != EMPTY)
                        {
                            return 0;
                        }
                        a++;
                    }
                }
                return 1;
            }
            else if (pieceColumn == moveToColumn)
            {
                if (pieceRow > moveToRow)
                {
                    while (pieceRow - a > moveToRow)
                    {
                        if (GetPieceTypeFromBoardPosition(pieceColumn * 10 + (pieceRow - a)) != EMPTY)
                        {
                            return 0;
                        }
                        a++;
                    }
                }
                else
                {
                    while (pieceRow + a < moveToRow)
                    {
                        if (GetPieceTypeFromBoardPosition(pieceColumn * 10 + (pieceRow + a)) != EMPTY)
                        {
                            return 0;
                        }
                        a++;
                    }
                }
                return 1;
            }
            break;
        case W_BISHOP:
        case B_BISHOP:
            if (pieceColumn > moveToColumn && pieceRow > moveToRow)
            {
                while (pieceColumn - a > moveToColumn && pieceRow - a > moveToRow)
                {
                    if (GetPieceTypeFromBoardPosition((pieceColumn - a) * 10 + (pieceRow - a)) != EMPTY)
                    {
                        return 0;
                    }
                    a++;
                }
            }
            else if (pieceColumn < moveToColumn && pieceRow > moveToRow)
            {
                while (pieceColumn + a < moveToColumn && pieceRow - a > moveToRow)
                {
                    if (GetPieceTypeFromBoardPosition((pieceColumn + a) * 10 + (pieceRow - a)) != EMPTY)
                    {
                        return 0;
                    }
                    a++;
                }
            }
            else if (pieceColumn > moveToColumn && pieceRow < moveToRow)
            {
                while (pieceColumn - a > moveToColumn && pieceRow + a < moveToRow)
                {
                    if (GetPieceTypeFromBoardPosition((pieceColumn - a) * 10 + (pieceRow + a)) != EMPTY)
                    {
                        return 0;
                    }
                    a++;
                }
            }
            else if (pieceColumn < moveToColumn && pieceRow < moveToRow)
            {
                while (pieceColumn + a < moveToColumn && pieceRow + a < moveToRow)
                {
                    if (GetPieceTypeFromBoardPosition((pieceColumn + a) * 10 + (pieceRow + a)) != EMPTY)
                    {
                        return 0;
                    }
                    a++;
                }
            }
            if ((pieceColumn + a == moveToColumn && pieceRow + a == moveToRow) || (pieceColumn - a == moveToColumn && pieceRow - a == moveToRow) ||
                (pieceColumn + a == moveToColumn && pieceRow - a == moveToRow) || (pieceColumn - a == moveToColumn && pieceRow + a == moveToRow))
            {
                return 1;
            }
            break;
        case W_KNIGHT:
        case B_KNIGHT:
            if ((pieceColumn + 2 == moveToColumn && pieceRow + 1 == moveToRow) || (pieceColumn + 1 == moveToColumn && pieceRow + 2 == moveToRow)
                || (pieceColumn + 1 == moveToColumn && pieceRow - 2 == moveToRow) || (pieceColumn + 2 == moveToColumn && pieceRow - 1 == moveToRow)
                || (pieceColumn - 2 == moveToColumn && pieceRow + 1 == moveToRow) || (pieceColumn - 1 == moveToColumn && pieceRow + 2 == moveToRow)
                || (pieceColumn - 1 == moveToColumn && pieceRow - 2 == moveToRow) || (pieceColumn - 2 == moveToColumn && pieceRow - 1 == moveToRow))
            {
                return 1;
            }
            break;
        case W_QUEEN:
        case B_QUEEN:
            // Rook abilities
            if (pieceRow == moveToRow)
            {
                // LOS implementation
                if (pieceColumn > moveToColumn)
                {
                    while (pieceColumn - a > moveToColumn)
                    {
                        if (GetPieceTypeFromBoardPosition((pieceColumn - a) * 10 + pieceRow) != EMPTY)
                        {
                            return 0;
                        }
                        a++;
                    }
                }
                else
                {
                    while (pieceColumn + a < moveToColumn)
                    {
                        if (GetPieceTypeFromBoardPosition((pieceColumn + a) * 10 + pieceRow) != EMPTY)
                        {
                            return 0;
                        }
                        a++;
                    }
                }
                return 1;
            }
            else if (pieceColumn == moveToColumn)
            {
                if (pieceRow > moveToRow)
                {
                    while (pieceRow - a > moveToRow)
                    {
                        if (GetPieceTypeFromBoardPosition(pieceColumn * 10 + (pieceRow - a)) != EMPTY)
                        {
                            return 0;
                        }
                        a++;
                    }
                }
                else
                {
                    while (pieceRow + a < moveToRow)
                    {
                        if (GetPieceTypeFromBoardPosition(pieceColumn * 10 + (pieceRow + a)) != EMPTY)
                        {
                            return 0;
                        }
                        a++;
                    }
                }
                return 1;
            }

            // Bishop abilities
            if (pieceColumn > moveToColumn && pieceRow > moveToRow)
            {
                while (pieceColumn - a > moveToColumn && pieceRow - a > moveToRow)
                {
                    if (GetPieceTypeFromBoardPosition((pieceColumn - a) * 10 + (pieceRow - a)) != EMPTY)
                    {
                        return 0;
                    }
                    a++;
                }
            }
            else if (pieceColumn < moveToColumn && pieceRow > moveToRow)
            {
                while (pieceColumn + a < moveToColumn && pieceRow - a > moveToRow)
                {
                    if (GetPieceTypeFromBoardPosition((pieceColumn + a) * 10 + (pieceRow - a)) != EMPTY)
                    {
                        return 0;
                    }
                    a++;
                }
            }
            else if (pieceColumn > moveToColumn && pieceRow < moveToRow)
            {
                while (pieceColumn - a > moveToColumn && pieceRow + a < moveToRow)
                {
                    if (GetPieceTypeFromBoardPosition((pieceColumn - a) * 10 + (pieceRow + a)) != EMPTY)
                    {
                        return 0;
                    }
                    a++;
                }
            }
            else if (pieceColumn < moveToColumn && pieceRow < moveToRow)
            {
                while (pieceColumn + a < moveToColumn && pieceRow + a < moveToRow)
                {
                    if (GetPieceTypeFromBoardPosition((pieceColumn + a) * 10 + (pieceRow + a)) != EMPTY)
                    {
                        return 0;
                    }
                    a++;
                }
            }
            if ((pieceColumn + a == moveToColumn && pieceRow + a == moveToRow) || (pieceColumn - a == moveToColumn && pieceRow - a == moveToRow) ||
                (pieceColumn + a == moveToColumn && pieceRow - a == moveToRow) || (pieceColumn - a == moveToColumn && pieceRow + a == moveToRow))
            {
                return 1;
            }
            break;
        case W_KING:
        case B_KING:
            if (pieceRow - 1 <= moveToRow && pieceRow + 1 >= moveToRow && pieceColumn - 1 <= moveToColumn && pieceColumn + 1 >= moveToColumn)
            {
                return 1;
            }

    }

    return 0;
}

void DrawChessBoard(Board_Settings boardSettings)
{
    CP_Color lightSquare = CP_Color_Create(240, 240, 211, 255);
    CP_Color darkSquare = CP_Color_Create(82, 47, 48, 255);
    CP_Color highlightedSquare = CP_Color_Create(0, 0, 0, 100);

    CP_Settings_NoStroke();
    CP_Settings_RectMode(CP_POSITION_CORNER);

    int mousePos = MouseToBoardPosition(boardSettings, CP_Input_GetMouseX(), CP_Input_GetMouseY());
    int mousePosRow = mousePos % 10 - 1;
    int mousePosColumn = mousePos / 10 - 1;

    for (int row = 0; row < GRID; row++)
    {
        for (int column = 0; column < GRID; column++)
        {
            CP_Color color = ((row + column) % 2 == 0) ? darkSquare : lightSquare;

            CP_Settings_Fill(color);
            CP_Graphics_DrawRect(boardSettings.positionX + ((row - (GRID / 2)) * boardSettings.squareSize), boardSettings.positionY + ((column - (GRID / 2)) * boardSettings.squareSize),
                              boardSettings.squareSize, boardSettings.squareSize);
        }
    }

    if (mousePos)
    {
        CP_Settings_Fill(highlightedSquare);
        CP_Graphics_DrawRect(boardSettings.positionX + ((mousePosRow - (GRID / 2)) * boardSettings.squareSize), boardSettings.positionY + ((mousePosColumn - (GRID / 2)) * boardSettings.squareSize),
            boardSettings.squareSize, boardSettings.squareSize);
    }

    // Draw AOE
    if (mousePos && isAOEActive)
    {
        std::list<int> areaOfEffect;
        areaOfEffect = GetNeighbourTiles(mousePos, 1);
        CP_Settings_Fill(CP_Color_Create(82, 82, 255, 100));
        for (int area : areaOfEffect)
        {
            int areaRow = area % 10 - 1;
            int areaColumn = area / 10 - 1;

            CP_Graphics_DrawRect(boardSettings.positionX + ((areaRow - (GRID / 2)) * boardSettings.squareSize), boardSettings.positionY + ((areaColumn - (GRID / 2)) * boardSettings.squareSize),
                boardSettings.squareSize, boardSettings.squareSize);
        }
    }

    float boardBottom = boardSettings.positionY + (GRID / 2) * boardSettings.squareSize;
    float boardWidth = GRID * boardSettings.squareSize;
    float boardHeight = GRID * boardSettings.squareSize;

    float life = 3.0f;
    float speed = boardHeight / life * 0.8f;

    Generate_Triangles(boardSettings.positionX, boardBottom, 60.0f, boardWidth, 8, speed, life, CP_Color_Create(73, 155, 216, 120), isSWAPActive);
}

void DrawValidChessMoves(Board_Settings boardSettings, int piecePos, char** board)
{
    CP_Color highlightedSquare = CP_Color_Create(0, 255, 0, 100);
    CP_Settings_NoStroke();
    CP_Settings_RectMode(CP_POSITION_CORNER);

    for (int row = 0; row < GRID; row++)
    {
        for (int column = 0; column < GRID; column++)
        {
            int moveToPos = (row + 1) + ((column + 1) * 10);
            if (CheckIfValidMove(piecePos, moveToPos) && ((gameTurnState == TURN_PLAYER && blackMoves) || (gameTurnState == TURN_OPPONENT && whiteMoves)) && CheckIfPieceHasACooldown(piecePos) == -1)
            {
                CP_Settings_Fill(highlightedSquare);
                CP_Graphics_DrawRect(boardSettings.positionX + ((row - (GRID / 2)) * boardSettings.squareSize), boardSettings.positionY + ((column - (GRID / 2)) * boardSettings.squareSize),
                    boardSettings.squareSize, boardSettings.squareSize);
            }

        }
    }
    
}

// Return bool value, 2D array linear search algorithm of O(m * n) time complexity
int LinearSearch2D(char** array, char target, int *foundRow, int *foundColumn)
{
    for (int i = 0; i < GRID; i++)
    {
        for (int j = 0; j < GRID; j++)
        {
            if (array[i][j] == target)
            {
                *foundRow = i;
                *foundColumn = j;
                return 1;
            }
        }
    }
    return 0;
}

void DrawKingCheckWarning(Board_Settings boardSettings, char** board)
{
    CP_Color highlightedSquare = CP_Color_Create(255, 0, 0, 100);
    CP_Settings_NoStroke();
    CP_Settings_RectMode(CP_POSITION_CORNER);

    int w_KingRow = 0, w_KingCol = 0;
    int b_KingRow = 0, b_KingCol = 0;

    int w_howManyChecks = 0;
    int b_howManyChecks = 0;

    if (LinearSearch2D(board, 'K', &w_KingRow, &w_KingCol))
    {
        for (int i = 0; i < GRID; i++)
        {
            for (int j = 0; j < GRID; j++)
            {
                if (GetPieceTypeFromBoardPosition((i + 1) * 10 + j + 1) < 10 &&
                    GetPieceTypeFromBoardPosition((i + 1) * 10 + j + 1) >= 0) // Check if Black Piece
                {
                    if (CheckIfValidMove((i + 1) * 10 + j + 1, (w_KingRow + 1) * 10 + w_KingCol + 1))
                    {
                        CP_Settings_Fill(highlightedSquare);
                        CP_Graphics_DrawRect(boardSettings.positionX + ((j - (GRID / 2)) * boardSettings.squareSize), boardSettings.positionY + ((i - (GRID / 2)) * boardSettings.squareSize),
                            boardSettings.squareSize, boardSettings.squareSize);
                        w_howManyChecks++;
                    }
                }
            }
        }
        if (w_howManyChecks)
        {
            CP_Settings_Fill(highlightedSquare);
            CP_Graphics_DrawRect(boardSettings.positionX + ((w_KingCol - (GRID / 2)) * boardSettings.squareSize), boardSettings.positionY + ((w_KingRow - (GRID / 2)) * boardSettings.squareSize),
                boardSettings.squareSize, boardSettings.squareSize);
        }
    }
    if (LinearSearch2D(board, 'k', &b_KingRow, &b_KingCol))
    {
        for (int i = 0; i < GRID; i++)
        {
            for (int j = 0; j < GRID; j++)
            {
                if (GetPieceTypeFromBoardPosition((i + 1) * 10 + j + 1) >= 10) // Check if White Piece
                {
                    if (CheckIfValidMove((i + 1) * 10 + j + 1, (b_KingRow + 1) * 10 + b_KingCol + 1))
                    {
                        CP_Settings_Fill(highlightedSquare);
                        CP_Graphics_DrawRect(boardSettings.positionX + ((j - (GRID / 2)) * boardSettings.squareSize), boardSettings.positionY + ((i - (GRID / 2)) * boardSettings.squareSize),
                            boardSettings.squareSize, boardSettings.squareSize);
                        b_howManyChecks++;
                    }
                }
            }
        }
        if (b_howManyChecks)
        {
            CP_Settings_Fill(highlightedSquare);
            CP_Graphics_DrawRect(boardSettings.positionX + ((b_KingCol - (GRID / 2)) * boardSettings.squareSize), boardSettings.positionY + ((b_KingRow - (GRID / 2)) * boardSettings.squareSize),
                boardSettings.squareSize, boardSettings.squareSize);
        }
    }

}

void DrawPiece(PIECE_TYPE type, float rectSize, float posX, float posY, int isCornerAlign, int alpha)
{
    float imgPieceSize = 281.5f;
    int color = 0; // 0 - white, 1 - black
    int typeOfPiece = 0; // 0 - King, 1 - Queen, 2 - Bishop, 3 - Knight, 4 - Rook, 5 - Pawn

    switch (type)
    {
    case B_FIRSTPAWN:
    case B_PAWN:
        color = 1;
        typeOfPiece = 5;
        break;

    case B_KNIGHT:
        color = 1;
        typeOfPiece = 3;
        break;

    case B_BISHOP:
        color = 1;
        typeOfPiece = 2;
        break;

    case B_ROOK:
        color = 1;
        typeOfPiece = 4;
        break;

    case B_QUEEN:
        color = 1;
        typeOfPiece = 1;
        break;

    case B_KING:
        color = 1;
        typeOfPiece = 0;
        break;
    
    case W_FIRSTPAWN:
    case W_PAWN:
        color = 0;
        typeOfPiece = 5;
        break;

    case W_KNIGHT:
        color = 0;
        typeOfPiece = 3;
        break;

    case W_BISHOP:
        color = 0;
        typeOfPiece = 2;
        break;

    case W_ROOK:
        color = 0;
        typeOfPiece = 4;
        break;

    case W_QUEEN:
        color = 0;
        typeOfPiece = 1;
        break;

    case W_KING:
        color = 0;
        typeOfPiece = 0;
        break;
    }

    if (type != EMPTY)
    {
        if (isCornerAlign)
        {
            posX += rectSize / 2;
            posY += rectSize / 2;
        }
        
        CP_Image_DrawSubImage(chessPiecesAtlas, posX, posY, rectSize, rectSize, typeOfPiece * imgPieceSize,
            color * imgPieceSize, (typeOfPiece + 1) * imgPieceSize, (color + 1) * imgPieceSize, alpha);
    }
   
}

void UpdateBoardPosition(int fromPos, int toPos)
{
    int rowOld = fromPos / 10 - 1;
    int columnOld = fromPos % 10 - 1;
    char piece;

    piece = universalGameBoard[rowOld][columnOld];

    int rowNew = toPos / 10 - 1;
    int columnNew = toPos % 10 - 1;

    if (GetPieceType(piece) != EMPTY)
    {
        if (GetPieceType(piece) == W_FIRSTPAWN)
        {
            piece = 'P';
        }
        else if (GetPieceType(piece) == B_FIRSTPAWN)
        {
            piece = 'p';
        }

        if (GetPieceTypeFromBoardPosition(toPos) != EMPTY)
        {
            char buffer[HISTORY_MAXMESSAGE_LENGTH];
            sprintf_s(buffer, HISTORY_MAXMESSAGE_LENGTH, "[%s] at [%c%d] is Killed!",
                GetPieceName(GetPieceTypeFromBoardPosition(toPos))
                    , 'a' + selectedPosition / 10 - 1, selectedPosition % 10);
            LogHistoryMessage(buffer);
            lastMove = toPos;
            isTakeDamage = 1;
            CP_Vector boardPosXY = BoardPositionToScreenCoordinates(activeBoard, toPos);
            groundPlacePosX = boardPosXY.x + activeBoard.squareSize / 2;
            groundPlacePosY = boardPosXY.y + activeBoard.squareSize / 2;
            groundPlaceToGenerateAmount = 20;
        }

        universalGameBoard[rowOld][columnOld] = ' ';
        universalGameBoard[rowNew][columnNew] = piece;
    }
}

void AddPieceToBoard(PIECE_TYPE ptype, int boardPos, PIECE_TYPE cooldownType)
{
    int row = boardPos / 10 - 1;
    int column = boardPos % 10 - 1;

    universalGameBoard[row][column] = GetCharPiece(ptype);

    CP_Vector boardPosXY = BoardPositionToScreenCoordinates(activeBoard, boardPos);
    groundPlacePosX = boardPosXY.x + activeBoard.squareSize / 2;
    groundPlacePosY = boardPosXY.y + activeBoard.squareSize / 2;
    groundPlaceToGenerateAmount = 20;

    cooldownType == EMPTY ? AddToListCooldown(boardPos, ptype) : AddToListCooldown(boardPos, cooldownType);
}

// NO REMOVING KING
void RemovePieceFromBoard(int boardPos)
{
    int row = boardPos / 10 - 1;
    int column = boardPos % 10 - 1;

    if (GetPieceType(universalGameBoard[row][column]) != B_KING && GetPieceType(universalGameBoard[row][column]) != W_KING)
    universalGameBoard[row][column] = ' ';

    if (GetPieceType(universalGameBoard[row][column]) >= 10)
        isTakeDamage = 1;

    int index = CheckIfPieceHasACooldown(boardPos);
    if (index != -1)
    {
        cooldownList[index].cooldownCount = 0;
    }
}

void DrawAllPositions(Board_Settings boardSettings, int ignoreDrawPosition)
{
    for (int column = 0; column < GRID; column++)
    {
        for (int row = 0; row < GRID; row++)
        {
            if (ignoreDrawPosition / 10 - 1 == column && ignoreDrawPosition % 10 - 1 == row)
            {
                continue;
            }

            PIECE_TYPE pType = GetPieceType(universalGameBoard[column][row]);
            if (pType != EMPTY)
            {
                DrawPiece(pType, boardSettings.squareSize, boardSettings.positionX + ((row - (GRID / 2)) * boardSettings.squareSize),
                          boardSettings.positionY + ((column - (GRID / 2)) * boardSettings.squareSize), 1);
            }
        }
    }
}

std::list<int> GetNeighbourTiles(int boardPos, int size)
{
    std::list<int> tiles;
    
    int row = boardPos / 10;
    int column = boardPos % 10;
    for (int i = row <= size ? 1 : row - size; i <= row + size && i <= GRID; i++)
    {
        for (int j = column <= size ? 1 : column - size; j <= column + size && j <= GRID; j++)
        {
            tiles.push_back(i * 10 + j);
        }
    }

    return tiles;
}

int isKingEaten(char kingType)
{
    int foundRow;
    int foundColumn;

    return LinearSearch2D(universalGameBoard, kingType, &foundRow, &foundColumn) ? 0 : lastMove;
}

int isSummonOnValidPosition(int boardPos, PIECE_TYPE pType)
{
    // Check White Pieces
    if (pType >= 10) 
    {
        if (boardPos / 10 <= 2)
        {
            return 1;
        }
    }
    else // Black piece
    {
        if (boardPos / 10 >= 7)
        {
            return 1;
        }
    }

    return 0;
}


void DrawValidSummonArea(Board_Settings boardSettings, PIECE_TYPE pType)
{
    CP_Settings_NoFill();
    CP_Settings_Stroke(CP_Color_Create(200, 30, 30, 255));
    CP_Settings_StrokeWeight(10.0f);
    CP_Settings_RectMode(CP_POSITION_CENTER);
    CP_Graphics_DrawRect(boardSettings.positionX, boardSettings.positionY + ((pType >= 10 ? -1 : 1) * (3 * boardSettings.squareSize)),
        boardSettings.squareSize * 8, boardSettings.squareSize * 2);

    CP_Settings_Stroke(CP_Color_Create(255, 255, 255, 255));
    CP_Settings_StrokeWeight(1.0f);
}

void AddToListCooldown(int boardPos, PIECE_TYPE ptype)
{
    PieceCooldown pieceCooldown;
    pieceCooldown.boardPosition = boardPos;
    
    switch (ptype)
    {
    case B_FIRSTPAWN:
    case W_FIRSTPAWN:
    case B_PAWN:
    case W_PAWN:
    case B_BISHOP:
    case W_BISHOP:
    case B_KNIGHT:
    case W_KNIGHT:
    case B_ROOK:
    case W_ROOK:
        pieceCooldown.cooldownCount = 2;
        break;
    case B_QUEEN:
    case W_QUEEN:
        pieceCooldown.cooldownCount = 4;
        break;
    case B_KING:
    case W_KING:
        pieceCooldown.cooldownCount = 0;
        break;
    }



    int exists = CheckIfPieceHasACooldown(boardPos);
    if (exists >= 0 && exists < COOLDOWN_MAXSIZE)
    {
        cooldownList[exists] = pieceCooldown;
        return;
    }

    for (int i = 0; i < COOLDOWN_MAXSIZE; i++)
    {
        if (cooldownList[i].cooldownCount == 0)
        {
            cooldownList[i] = pieceCooldown;
            return;
        }
    }
}

void UpdateCooldownOnNewTurn()
{
    for (int i = 0; i < COOLDOWN_MAXSIZE; i++)
    {
        if (cooldownList[i].cooldownCount > 0)
        {
            cooldownList[i].cooldownCount--;
        }
        else
        {
            cooldownList[i].boardPosition = 0;
        }
    }
}

void ClearAllCooldownOnBoard()
{
    for (int i = 0; i < COOLDOWN_MAXSIZE; i++)
    {
        cooldownList[i].cooldownCount = 0;
        cooldownList[i].boardPosition = 0;
    }
}

// O(n) time complexity each time when successful probably need to fix
// Maybe use hash map to check each piece
/// return index of cooldownList, return -1 if doesnt exist
int CheckIfPieceHasACooldown(int boardPos)
{
    for (int i = 0; i < COOLDOWN_MAXSIZE; i++)
    {
        if (cooldownList[i].boardPosition == boardPos)
        {
            if (cooldownList[i].cooldownCount > 0)
            {
                return i;
            }
        }
    }

    return -1;
}

void ClearCooldownOnBoardPosition(int boardPos)
{
    int index = CheckIfPieceHasACooldown(boardPos);
    if (index != -1)
    {
        cooldownList[index].cooldownCount = 0;
        cooldownList[index].boardPosition = 0;
    }
}

void DrawCooldownOnBoard(Board_Settings boardset)
{
    for (int i = 0; i < COOLDOWN_MAXSIZE; i++)
    {
        if (cooldownList[i].cooldownCount > 0)
        {
            int column = cooldownList[i].boardPosition / 10 - 1;
            int row = cooldownList[i].boardPosition % 10 - 1;
            char buffer[4] = { 0 };

            float posX = boardset.positionX + ((row - (GRID / 2)) * boardset.squareSize) + (boardset.squareSize / 2);
            float posY = boardset.positionY + ((column - (GRID / 2)) * boardset.squareSize) + (boardset.squareSize / 2);
            sprintf_s(buffer, 4, "%d", cooldownList[i].cooldownCount);
            CP_Settings_TextSize(boardset.squareSize);
            CP_Settings_Fill(CP_Color_Create(255, 82, 27, 255)); // Best color so far: 255, 82, 27, 255 
            CP_Font_DrawText(buffer, posX, posY);
        }
    }
}

void DrawMoves(int moves, float posX, float posY)
{
    char buffer[2] = { 0 };
    sprintf_s(buffer, 2, "%d", moves);
    CP_Settings_TextSize(80.0f);
    CP_Settings_Fill(CP_Color_Create(179, 127, 123, 255)); // Best color so far: 255, 82, 27, 255 
    CP_Font_DrawText(buffer, posX, posY);
}

void SwapPiece(int fromPos, int toPos)
{
    PIECE_TYPE fromPiece = GetPieceTypeFromBoardPosition(fromPos);
    int fromRow = fromPos / 10 - 1;
    int fromColumn = fromPos % 10 - 1;

    int toRow = toPos / 10 - 1;
    int toColumn = toPos % 10 - 1;

    universalGameBoard[fromRow][fromColumn] = universalGameBoard[toRow][toColumn];
    universalGameBoard[toRow][toColumn] = GetCharPiece(fromPiece);
    //ClearCooldownOnBoardPosition(fromPos);
    //ClearCooldownOnBoardPosition(toPos);
    AddToListCooldown(fromPos, W_FIRSTPAWN);
    AddToListCooldown(toPos, W_FIRSTPAWN);
    char buffer[HISTORY_MAXMESSAGE_LENGTH];
    sprintf_s(buffer, HISTORY_MAXMESSAGE_LENGTH, "[%s] used [SWAP] from [%c%d] to [%c%d}",
        gameTurnState == TURN_PLAYER ? "PLAYER" : "OPPONENT", 'a' + fromPos / 10 - 1, fromPos % 10, 'a' + toPos / 10 - 1, toPos % 10);
    LogHistoryMessage(buffer);
}

int isSwapping = 0;
int startSwapPos = 0;
void StopSwap();

void StartSwap(int startPos)
{
    startSwapPos = startPos;
    isSwapping = 1;
}

void CompleteBotSwap(int startPos, int endPos)
{
    if (GetPieceTypeFromBoardPosition(startPos) != EMPTY &&
        GetPieceTypeFromBoardPosition(startPos) % 10 != 6 &&
        GetPieceTypeFromBoardPosition(endPos) != EMPTY &&
        GetPieceTypeFromBoardPosition(endPos) % 10 != 6)
    {
        SwapPiece(startPos, endPos);
    }

    StopSwap();
}


void DrawSwap(Board_Settings boardSettings, int fromPos, int toPos)
{
    int fromRow = fromPos / 10 - 1;
    int fromColumn = fromPos % 10 - 1;

    int toRow = toPos / 10 - 1;
    int toColumn = toPos % 10 - 1;

    CP_Settings_Stroke(CP_Color_Create(225, 20, 20, 255));
    CP_Settings_StrokeWeight(20.0f);
    CP_Graphics_DrawLine(boardSettings.positionX + ((fromColumn - (GRID / 2)) * boardSettings.squareSize) + (boardSettings.squareSize / 2),
                         boardSettings.positionY + ((fromRow - (GRID / 2)) * boardSettings.squareSize) + (boardSettings.squareSize / 2),
                         boardSettings.positionX + ((toColumn - (GRID / 2)) * boardSettings.squareSize) + (boardSettings.squareSize / 2),
                         boardSettings.positionY + ((toRow - (GRID / 2)) * boardSettings.squareSize) + (boardSettings.squareSize / 2));
    CP_Settings_StrokeWeight(2.0f);

}

void StopSwap()
{
    startSwapPos = 0;
    isSwapping = 0;
}

void GetCurrentState(EVENT_WINSTATE* event)
{
    currentGameState = *event;
}

//void ResetGameMenu(EVENT_WINSTATE *event, char** gameBoard, int player1Health, int player2Health)
//{
//    button resetButton;
//    resetButton.baseColor = CP_Color_Create(219, 184, 152, 255);
//    resetButton.hoverColor = CP_Color_Create(225 / 2, 232 / 2, 240 / 2, 255);
//    resetButton.x = CP_System_GetWindowWidth() / 2;
//    resetButton.y = CP_System_GetWindowHeight() / 2 + 50.0f;
//    resetButton.width = 350.0f;
//    resetButton.height = 80.0f;
//    resetButton.label = "Next Round";
//
//    currentGameState = *event;
//
//    if (*event != EVENT_INPROGRESS)
//    {
//        CP_Settings_Fill(CP_Color_Create(219, 184, 152, 255));
//        CP_Settings_Stroke(CP_Color_Create(0, 0, 0, 255));
//        CP_Settings_StrokeWeight(5.0f);
//        CP_Graphics_DrawRect(CP_System_GetWindowWidth() / 2, CP_System_GetWindowHeight() / 2, 500.0f, 300.0f);
//
//        if (DrawButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), resetButton))
//        {
//            for (int i = 0; i < 2 + (3 - player1Health); i++)
//            {
//                card_logic_award_blackjack_win(1);
//            }
//
//            for (int i = 0; i < 2 + (3 - player2Health); i++)
//            {
//                card_logic_award_blackjack_win(0);
//            }
//
//            chessEngine_init(gameBoard);
//            ClearAllCooldownOnBoard();
//            *event = EVENT_INPROGRESS;
//        }
//    }
//
//    if (*event == EVENT_WIN)
//    {
//        CP_Settings_TextSize(60.0f);
//        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
//        CP_Font_DrawText("BLACK WIN!", CP_System_GetWindowWidth() / 2, CP_System_GetWindowHeight() / 2 - 100.0f);
//    }
//    else if (*event == EVENT_LOSE)
//    {
//        CP_Settings_TextSize(60.0f);
//        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
//        CP_Font_DrawText("WHITE WIN!", CP_System_GetWindowWidth() / 2, CP_System_GetWindowHeight() / 2 - 100.0f);
//    }
//    else if (*event == EVENT_DRAW)
//    {
//        CP_Settings_TextSize(60.0f);
//        CP_Settings_Fill(CP_Color_Create(0, 0, 0, 255));
//        CP_Font_DrawText("GAME DRAW!", CP_System_GetWindowWidth() / 2, CP_System_GetWindowHeight() / 2 - 100.0f);
//    }
//    
//}

void DrawPawnPromotion(PIECE_TYPE pawnType, Board_Settings boardsettings, int boardPos)
{
    float scale = 0.8f * boardsettings.squareSize;

    CP_Vector pos = BoardPositionToScreenCoordinates(boardsettings, boardPos);

    // 2 to 5 following pieceType
    for (int i = 2; i <= 5; i++)
    {
        button pieceButton;
        pieceButton.baseColor = CP_Color_Create(225, 232, 240, 255);
        pieceButton.hoverColor = CP_Color_Create(255, 220, 0, 255);
        pieceButton.x = pos.x + (i - 2) * scale + boardsettings.squareSize;
        pieceButton.y = pos.y + boardsettings.squareSize;
        pieceButton.width = scale;
        pieceButton.height = scale;
        pieceButton.label = "";
        int white = pawnType / 10;
        
        int clicked = DrawButton(CP_Input_GetMouseX(), CP_Input_GetMouseY(), pieceButton);

        if (clicked)
        {
            AddPieceToBoard((PIECE_TYPE)(i + (white * 10)), boardPos, B_FIRSTPAWN);
        }

        DrawPiece((PIECE_TYPE)(i + (white * 10)), scale, pieceButton.x, pieceButton.y, 0);
    }
    
}

int CheckIfPawnReachedEnd(PIECE_TYPE pawnType, int boardPos)
{
    switch (pawnType)
    {
    case B_PAWN:
    case B_FIRSTPAWN:
        if (boardPos / 10 == 1)
            return 1;
        break;
    case W_PAWN:
    case W_FIRSTPAWN:
        if (boardPos / 10 == 8)
            return 1;
        break;
    }
    return 0;
}

void PlaceRandomPiece(PIECE_TYPE piece, PIECE_TYPE cooldownType)
{
    int boardPos;
    int attempt = 0;
    do
    {
        int random_column = (rand() % 8) + 1;
        int random_row = (rand() % 2) + 1 + (piece >= 10 ? 0 : 6);
        boardPos = random_row * 10 + random_column;
        attempt++;

    } while (GetPieceTypeFromBoardPosition(boardPos) != EMPTY || attempt >= 15);
    
    AddPieceToBoard(piece, boardPos, cooldownType);
}

// Chess engine behaviour while in game
// ======================================================================================================================================

//Board_Settings boardSettings = {
//    130.0f,
//    0.0f,
//    0.0f
//};



TURN_STATE gameTurnState = TURN_PLAYER;
PIECE_TYPE selectedPiece = EMPTY;

// Piece Selection
int selectedPosition = 0;
int moveToPosition = 0;
int isPieceSelected = 0;

float mousePosX;
float mousePosY;

char turn_label[32];

int isWhiteKingEaten = 0;
int isBlackKingEaten = 0;

int turnCount = 1;
int whiteMoves = 1;
int blackMoves = 1;
float turnTimer = MAXTIME_TURN;

int isKingProtected = 0;
float gameTimerInSeconds = GAME_LENGTH_IN_SECONDS;

void NewTurn()
{
    //Give a coin to the player whose chess turn is ending
    blackjackAddCoin(gameTurnState);

    gameTurnState = gameTurnState == TURN_PLAYER ? TURN_OPPONENT : TURN_PLAYER;

    turnCount++;
    UpdateCooldownOnNewTurn();
    if ((gameTurnState == TURN_PLAYER && blackMoves < 3) || (gameTurnState == TURN_OPPONENT && whiteMoves < 3))
        gameTurnState == TURN_PLAYER ? blackMoves++ : whiteMoves++;

    if (turnCount % (gameTimerInSeconds <= (5 * 60.0f) ? 2 : 4) == 0)
    {
        card_logic_award_blackjack_win(1);
    }
    else if ((turnCount - 1) % (gameTimerInSeconds <= (5 * 60.0f) ? 2 : 4) == 0)
    {
        card_logic_award_blackjack_win(0);
    }

    if (gameTimerInSeconds <= 30.0f)
    {
        turnTimer = 7.0f + 1;
    }
    else if (gameTimerInSeconds <= 60.0f && gameTimerInSeconds > 30.0f)
    {
        turnTimer = 20.0f + 1;
    }
    else
    {
        turnTimer = MAXTIME_TURN + 1;
    }
    
    isKingProtected = 0;
}

void chessEngine_init(char** gameBoard)
{
    chessPiecesAtlas = CP_Image_Load("Assets/Chess_Pieces_Sprite.png");
    swapIcon = CP_Image_Load("../../Assets/VFX/ability_swap_anim.png");
    

    //boardSettings.squareSize = (CP_System_GetWindowWidth() / 2.0f) / 7.5;
    //boardSettings.positionY = CP_System_GetWindowHeight() / 2.0f;
    //boardSettings.positionX = 20.0f + (boardSettings.squareSize * 4.0f);
    isWhiteKingEaten = 0;
    isBlackKingEaten = 0;
    gameTurnState = TURN_PLAYER;
    currentGameState = EVENT_INPROGRESS;
    turnCount = 1;
    whiteMoves = 0;
    blackMoves = 1;
    isKingProtected = 0;

    universalGameBoard = gameBoard;
    ClearAllCooldownOnBoard();
    gameTimerInSeconds = GAME_LENGTH_IN_SECONDS;
    turnTimer = MAXTIME_TURN + 1;
}

void chessEngine_update(Board_Settings boardSettings)
{
    activeBoard = boardSettings;

    mousePosX = CP_Input_GetMouseX();
    mousePosY = CP_Input_GetMouseY();

    isWhiteKingEaten = isKingEaten('K');
    isBlackKingEaten = isKingEaten('k');

    DrawChessBoard(boardSettings);

    if (gameTimerInSeconds <= 0)
    {
        return;
    }

    if (CP_Input_MouseDown(MOUSE_BUTTON_1))
    {
        if (GetPieceTypeFromBoardPosition(selectedPosition) != EMPTY)
        {
            DrawValidChessMoves(boardSettings, selectedPosition, universalGameBoard);
        }
    }

    DrawKingCheckWarning(boardSettings, universalGameBoard);

    if (CP_Input_MouseTriggered(MOUSE_BUTTON_1) && !isPieceSelected)
    {
        if (gameTurnState == TURN_OPPONENT)
        {
            if (GetPieceTypeFromBoardPosition(MouseToBoardPosition(boardSettings, mousePosX, mousePosY)) >= 10)
            {
                selectedPosition = MouseToBoardPosition(boardSettings, mousePosX, mousePosY);
                selectedPiece = GetPieceTypeFromBoardPosition(selectedPosition);
                isPieceSelected = 1;
            }
        }
        else
        {
            if (GetPieceTypeFromBoardPosition(MouseToBoardPosition(boardSettings, mousePosX, mousePosY)) >= 0 &&
                GetPieceTypeFromBoardPosition(MouseToBoardPosition(boardSettings, mousePosX, mousePosY)) < 10)
            {
                selectedPosition = MouseToBoardPosition(boardSettings, mousePosX, mousePosY);
                selectedPiece = GetPieceTypeFromBoardPosition(selectedPosition);
                isPieceSelected = 1;
            }
        }

    }

    if (CP_Input_MouseReleased(MOUSE_BUTTON_1) && isPieceSelected)
    {
        moveToPosition = MouseToBoardPosition(boardSettings, mousePosX, mousePosY);

        if (CheckIfPieceHasACooldown(selectedPosition) != -1)
        {
            isDrawWarningText = 1;
            CP_Vector pos = BoardPositionToScreenCoordinates(boardSettings, selectedPosition);
            Generate_AddWarningText(pos.x + boardSettings.squareSize / 2, pos.y + boardSettings.squareSize / 2,
                60.0f, 100.0f, 1.0f, "PIECE HAS A COOLDOWN", CP_Color_Create(255, 60, 41, 255));
        }
        else if (isKingProtected && ((GetPieceTypeFromBoardPosition(moveToPosition) == B_KING && gameTurnState == TURN_OPPONENT) || (GetPieceTypeFromBoardPosition(moveToPosition) == W_KING && gameTurnState == TURN_PLAYER)))
        {
            isDrawWarningText = 1;
            CP_Vector pos = BoardPositionToScreenCoordinates(boardSettings, selectedPosition);
            Generate_AddWarningText(pos.x + boardSettings.squareSize / 2, pos.y + boardSettings.squareSize / 2,
                60.0f, 100.0f, 1.0f, "KING IS PROTECTED", CP_Color_Create(255, 60, 41, 255));
        }
        else if (((gameTurnState == TURN_PLAYER && !blackMoves) || (gameTurnState == TURN_OPPONENT && !whiteMoves)))
        {
            isDrawWarningText = 1;
            CP_Vector pos = BoardPositionToScreenCoordinates(boardSettings, selectedPosition);
            Generate_AddWarningText(pos.x + boardSettings.squareSize / 2, pos.y + boardSettings.squareSize / 2,
                60.0f, 100.0f, 1.0f, "OUT OF MOVES", CP_Color_Create(255, 60, 41, 255));
        }

        if (GetPieceTypeFromBoardPosition(selectedPosition) != EMPTY && CheckIfValidMove(selectedPosition, moveToPosition) 
            && (CheckIfPieceHasACooldown(selectedPosition) == -1) && ((gameTurnState == TURN_PLAYER && blackMoves) || (gameTurnState == TURN_OPPONENT && whiteMoves)))
        {
            gameTurnState == TURN_PLAYER ? blackMoves-- : whiteMoves--;
            (gameTimerInSeconds > 3 * 60.0f) ? isKingProtected = 1 : isKingProtected = 0;

            // Write to message board
            char buffer[HISTORY_MAXMESSAGE_LENGTH];
            sprintf_s(buffer, HISTORY_MAXMESSAGE_LENGTH, "[%s] moved [%s] from [%c%d] to [%c%d]",
                gameTurnState == TURN_PLAYER ? "PLAYER" : "OPPONENT", GetPieceName(GetPieceTypeFromBoardPosition(selectedPosition))
                , 'a' + selectedPosition / 10 - 1, selectedPosition % 10
                , 'a' + moveToPosition / 10 - 1, moveToPosition % 10);
            LogHistoryMessage(buffer);

            UpdateBoardPosition(selectedPosition, moveToPosition);
            ClearCooldownOnBoardPosition(moveToPosition);


        }

        selectedPosition = 0;
        selectedPiece = EMPTY;
        isPieceSelected = 0;
    }

    DrawAllPositions(boardSettings, selectedPosition);
    DrawCooldownOnBoard(boardSettings);
    
    // Draw visual shield
    if (isKingProtected)
    {
        int row, column;
        if (LinearSearch2D(universalGameBoard, GetCharPiece(gameTurnState == TURN_PLAYER ? W_KING : B_KING), &row, &column))
        {
            CP_Vector boardPos = BoardPositionToScreenCoordinates(boardSettings, (column+1) + (row +1) * 10);
            CP_Settings_Fill(CP_Color_Create(100, 100, 255, 80));
            CP_Graphics_DrawCircle(boardPos.x + boardSettings.squareSize / 2, boardPos.y + boardSettings.squareSize / 2, boardSettings.squareSize + 10.0f);
        }
    }

    if (isSwapping && MouseToBoardPosition(boardSettings, mousePosX, mousePosY) != 0)
    {
        DrawSwap(boardSettings, startSwapPos, MouseToBoardPosition(boardSettings, mousePosX, mousePosY));
    }

    if (isSwapping && CP_Input_MouseTriggered(MOUSE_BUTTON_1))
    {
        isSwapping = 0;
        int endBoardPos = MouseToBoardPosition(boardSettings, mousePosX, mousePosY);
        if (endBoardPos && GetPieceTypeFromBoardPosition(endBoardPos) != EMPTY && GetPieceTypeFromBoardPosition(endBoardPos) % 10 != 6 && endBoardPos != startSwapPos)
        {
            SwapPiece(startSwapPos, endBoardPos);
        }
        else
        {
            gameTurnState == TURN_PLAYER ? DrawWithoutAnimation(1, 6, 6) : DrawWithoutAnimation(0, 6, 6);
        }
        startSwapPos = 0;
    }

    if (CP_Input_MouseDown(MOUSE_BUTTON_1) && isPieceSelected)
    {
        DrawPiece(selectedPiece,
            boardSettings.squareSize, mousePosX, mousePosY, 0);
    }
  
    // switch turn when timer runs out
    if (turnTimer > 0 && currentGameState == EVENT_INPROGRESS && complete)
    {
        if (roundInProgress || zoom_primary_on)
        {
            turnTimer -= CP_System_GetDt() * 0.2f;
        }
        else
        {
            turnTimer -= CP_System_GetDt();
        }
    }
    else if (turnTimer <= 0)
    {
        if (isSwapping)
        {
            StopSwap();
            gameTurnState == TURN_PLAYER ? DrawWithoutAnimation(1, 6, 6) : DrawWithoutAnimation(0, 6, 6);
        }
        NewTurn();

        selectedPosition = 0;
        selectedPiece = EMPTY;
        isPieceSelected = 0;
    }

    if (gameTimerInSeconds > 0 && currentGameState == EVENT_INPROGRESS)
    {
        gameTimerInSeconds -= CP_System_GetDt();
    }

    if (isWhiteKingEaten || isBlackKingEaten)
    {
        currentGameState = EVENT_DRAW;
    }
}

void chessEngine_exit(void)
{
   
    CP_Image_Free(chessPiecesAtlas);
    CP_Image_Free(swapIcon);
}

// ================================================================================================================================================================

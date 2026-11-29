//---------------------------------------------------------
// file:	bot_ai.cpp
// author:	Richard
// email:	marzanrichardpaul.p@digipen.edu
//
// brief:    Main declaration for functions and variables
//           used in bot AI.
//           Bot AI is called in single player mode and is
//           used for all 3 difficulties.
// 
// Copyright © 2026 DigiPen, All rights reserved.
//---------------------------------------------------------

#include "cprocessing.h"
#include "../ChessEngine/chessengine.h"
#include "../CardLogic/cardlogic.h"
#include "../Blackjack/blackjackengine.h"
#include "bot_ai.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

bot_state bot;

struct BotMove
{
    int from;
    int to;
};

static int bot_piece_value(PIECE_TYPE piece)
{
    switch (piece)
    {
    case B_PAWN:
    case B_FIRSTPAWN: return 100;
    case B_KNIGHT: return 320;
    case B_BISHOP: return 330;
    case B_ROOK: return 500;
    case B_QUEEN: return 900;
    case B_KING: return 10000;
    default: return 0;
    }
}

static int board_distance(int first, int second)
{
    int row1 = first / 10;
    int column1 = first % 10;
    int row2 = second / 10;
    int column2 = second % 10;
    int rowDistance = row1 - row2;
    int columnDistance = column1 - column2;
    if (rowDistance < 0) rowDistance = -rowDistance;
    if (columnDistance < 0) columnDistance = -columnDistance;
    return rowDistance + columnDistance;
}

static void find_kings(int* playerKing, int* botKing)
{
    *playerKing = 0;
    *botKing = 0;

    for (int row = 1; row <= 8; row++)
    {
        for (int column = 1; column <= 8; column++)
        {
            int position = row * 10 + column;
            PIECE_TYPE piece = GetPieceTypeFromBoardPosition(position);
            if (piece == B_KING) *playerKing = position;
            if (piece == W_KING) *botKing = position;
        }
    }
}

static int find_move(BotMove moves[], int moveCount, int targetPosition)
{
    for (int i = 0; i < moveCount; i++)
    {
        if (moves[i].to == targetPosition)
        {
            return i;
        }
    }
    return -1;
}

static int line_clear(int from, int to)
{
    int fromRow = from / 10;
    int fromColumn = from % 10;
    int toRow = to / 10;
    int toColumn = to % 10;

    int rowStep = 0;
    int columnStep = 0;
    if (toRow > fromRow) rowStep = 1;
    if (toRow < fromRow) rowStep = -1;
    if (toColumn > fromColumn) columnStep = 1;
    if (toColumn < fromColumn) columnStep = -1;

    int row = fromRow + rowStep;
    int column = fromColumn + columnStep;
    while (row != toRow || column != toColumn)
    {
        if (GetPieceTypeFromBoardPosition(row * 10 + column) != EMPTY)
        {
            return 0;
        }
        row += rowStep;
        column += columnStep;
    }
    return 1;
}

static int piece_can_capture_king(PIECE_TYPE piece, int from, int to)
{
    int fromRow = from / 10;
    int fromColumn = from % 10;
    int toRow = to / 10;
    int toColumn = to % 10;
    int rowDistance = toRow - fromRow;
    int columnDistance = toColumn - fromColumn;

    if (rowDistance < 0) rowDistance = -rowDistance;
    if (columnDistance < 0) columnDistance = -columnDistance;

    // Come back to check behaviour
    switch (piece)
    {
    case W_ROOK:
        return ((fromRow == toRow || fromColumn == toColumn) &
            line_clear(from, to));
    case W_BISHOP:
        return ((rowDistance == columnDistance) & (rowDistance > 0) &
            line_clear(from, to));
    case W_QUEEN:
        return (((fromRow == toRow || fromColumn == toColumn) ||
            rowDistance == columnDistance) & line_clear(from, to));
    case W_KNIGHT:
        return ((rowDistance == 1 && columnDistance == 2) ||
            (rowDistance == 2 && columnDistance == 1));
    case W_PAWN:
    case W_FIRSTPAWN:
        return (toRow == fromRow + 1 &&
            (columnDistance == 1));
    case W_KING:
        return (rowDistance <= 1 && columnDistance <= 1);
    default:
        return 0;
    }
}

static int find_direct_king_capture(int playerKing)
{
    for (int row = 1; row <= 8; row++)
    {
        for (int column = 1; column <= 8; column++)
        {
            int from = row * 10 + column;
            PIECE_TYPE piece = GetPieceTypeFromBoardPosition(from);
            if (piece >= W_PAWN && piece <= W_KING &&
                CheckIfPieceHasACooldown(from) == -1 &&
                piece_can_capture_king(piece, from, playerKing))
            {
                return from;
            }
        }
    }
    return 0;
}

static int find_attack_move(BotMove moves[], int moveCount)
{
    int bestMove = -1;
    int bestValue = -1;

    for (int i = 0; i < moveCount; i++)
    {
        PIECE_TYPE target = GetPieceTypeFromBoardPosition(moves[i].to);
        int value = bot_piece_value(target);
        if (value > bestValue)
        {
            bestValue = value;
            bestMove = i;
        }
    }

    return bestValue > 0 ? bestMove : -1;
}

static int find_closest_move(BotMove moves[], int moveCount, int targetPosition)
{
    int bestMove = -1;
    int bestDistance = 100;

    for (int i = 0; i < moveCount; i++)
    {
        int distance = board_distance(moves[i].to, targetPosition);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            bestMove = i;
        }
    }
    return bestMove;
}

static void collect_bot_moves(BotMove moves[], int* moveCount)
{
    *moveCount = 0;

    for (int row = 1; row <= 8; row++)
    {
        for (int column = 1; column <= 8; column++)
        {
            int from = row * 10 + column;
            PIECE_TYPE piece = GetPieceTypeFromBoardPosition(from);

            if (piece >= W_PAWN && piece <= W_KING &&
                CheckIfPieceHasACooldown(from) == -1)
            {
                for (int toRow = 1; toRow <= 8; toRow++)
                {
                    for (int toColumn = 1; toColumn <= 8; toColumn++)
                    {
                        int to = toRow * 10 + toColumn;
                        if (*moveCount < 4096 && CheckIfValidMove(from, to))
                        {
                            moves[*moveCount].from = from;
                            moves[*moveCount].to = to;
                            (*moveCount)++;
                        }
                    }
                }
            }
        }
    }
}

static int find_defensive_move(BotMove moves[], int moveCount, int botKing)
{
    int attacker = 0;

    for (int row = 1; row <= 8; row++)
    {
        for (int column = 1; column <= 8; column++)
        {
            int position = row * 10 + column;
            PIECE_TYPE piece = GetPieceTypeFromBoardPosition(position);
            if (piece >= B_PAWN && piece <= B_KING &&
                CheckIfValidMove(position, botKing))
            {
                attacker = position;
                break;
            }
        }
        if (attacker != 0) break;
    }

    if (attacker != 0)
    {
        int captureMove = find_move(moves, moveCount, attacker);
        if (captureMove != -1)
        {
            return captureMove;
        }

        for (int i = 0; i < moveCount; i++)
        {
            if (moves[i].from == botKing)
            {
                PIECE_TYPE target = GetPieceTypeFromBoardPosition(moves[i].to);
                if (target == EMPTY)
                {
                    return i;
                }
            }
        }
    }

    return -1;
}

static void use_bot_card(int card, int position)
{
    int movesBeforeCard = whiteMoves;
    bot_use_card(card, position);
    whiteMoves = movesBeforeCard;
}

static int use_smart_card(int playerKing)
{
    if (card_logic_secondary_blackjack_draw_active())
    {
        return 0;
    }

    int cardCount = bot_get_handsize();

    // Ability cards are actions, not chess moves. Preserve the move budget
    // unless a piece is actually moved by the bot later.

    if (whiteMoves < 3)
    {
        for (int card = 0; card < cardCount; card++)
        {
            if (bot_get_card_ability(card) == ability_extraturn)
            {
                use_bot_card(card, playerKing);
                return 1;
            }
        }
    }

    for (int card = 0; card < cardCount; card++)
    {
        abilityID ability = (abilityID)bot_get_card_ability(card);
        if (ability == ability_fireball)
        {
            std::list<int> fireballArea = GetNeighbourTiles(playerKing, 1);
            int targets = 0;
            for (int position : fireballArea)
            {
                PIECE_TYPE piece = GetPieceTypeFromBoardPosition(position);
                if (piece >= B_PAWN && piece <= B_QUEEN)
                {
                    targets++;
                }
            }
            if (targets > 0)
            {
                use_bot_card(card, playerKing);
                return 1;
            }
        }
    }

    if (bot.difficulty >= 3)
    {
        for (int card = 0; card < cardCount; card++)
        {
            abilityID ability = (abilityID)bot_get_card_ability(card);
            if (ability >= ability_summonrook && ability <= ability_summonqueen)
            {
                PIECE_TYPE summonPiece = GetPieceByAbilityID(ability);
                int bestPosition = 0;
                int bestDistance = 100;

                for (int row = 1; row <= 8; row++)
                {
                    for (int column = 1; column <= 8; column++)
                    {
                        int position = row * 10 + column;
                        if (GetPieceTypeFromBoardPosition(position) == EMPTY &&
                            isSummonOnValidPosition(position, summonPiece))
                        {
                            int distance = board_distance(position, playerKing);
                            if (distance < bestDistance)
                            {
                                bestDistance = distance;
                                bestPosition = position;
                            }
                        }
                    }
                }

                if (bestPosition != 0)
                {
                    use_bot_card(card, bestPosition);
                    return 1;
                }
            }
        }

        for (int card = 0; card < cardCount; card++)
        {
            abilityID ability = (abilityID)bot_get_card_ability(card);
            if (ability >= ability_promotepawn && ability <= ability_promotequeen)
            {
                for (int row = 1; row <= 8; row++)
                {
                    for (int column = 1; column <= 8; column++)
                    {
                        int position = row * 10 + column;
                        PIECE_TYPE piece = GetPieceTypeFromBoardPosition(position);
                        if (piece >= W_PAWN && piece <= W_KNIGHT)
                        {
                            use_bot_card(card, position);
                            return 1;
                        }
                    }
                }
            }
        }

        for (int card = 0; card < cardCount; card++)
        {
            abilityID ability = (abilityID)bot_get_card_ability(card);
            if (ability == ability_swap)
            {
                for (int row = 1; row <= 8; row++)
                {
                    for (int column = 1; column <= 8; column++)
                    {
                        int position = row * 10 + column;
                        PIECE_TYPE piece = GetPieceTypeFromBoardPosition(position);
                        if (piece >= W_PAWN && piece <= W_KING)
                        {
                            use_bot_card(card, position);
                            return 1;
                        }
                    }
                }
            }
        }
    }

    return 0;
}

void bot_init(int difficulty_level)
{
    srand((unsigned int)time(NULL));
    bot.difficulty = difficulty_level;
    bot.lives = 3;
    bot.action_timer = 360;
}

void bot_place_king(void)
{
    int random_column = (rand() % 8) + 1;
    int random_row = (rand() % 2) + 1;
    int boardPos = random_row * 10 + random_column;
    
    AddPieceToBoard(W_KING, boardPos);
}

void bot_update(void)
{
    if (gameTurnState != TURN_OPPONENT) return;

    //Single-player bot Blackjack is progressed independently of chess moves.
    blackjackBotPlay(bot.difficulty);

    if (!blackjackBotTurnComplete())
    {
        return;
    }

    if (!whiteMoves)
    {
        NewTurn();
        return;
    }

    if (bot.action_timer > 0)
    {
        bot.action_timer--;
        return;
    }
    bot.action_timer = 50;

    int playerKing = 0;
    int botKing = 0;
    find_kings(&playerKing, &botKing);
    if (playerKing == 0 || botKing == 0)
    {
        return;
    }

    int kingCaptureFrom = find_direct_king_capture(playerKing);
    if (kingCaptureFrom != 0)
    {
        UpdateBoardPosition(kingCaptureFrom, playerKing);
        whiteMoves--;
        return;
    }

    if (use_smart_card(playerKing))
    {
        return;
    }

    BotMove moves[4096];
    int moveCount = 0;
    collect_bot_moves(moves, &moveCount);
    if (moveCount == 0)
    {
        //No useful chess move: end this turn. NewTurn will give the bot
        //one more accumulated move when this turn comes around again.
        NewTurn();
        return;
    }

    int chosenMove = -1;

    if (bot.difficulty >= 2)
    {
        chosenMove = find_move(moves, moveCount, playerKing);
    }

    if (chosenMove == -1 && bot.difficulty >= 2)
    {
        chosenMove = find_defensive_move(moves, moveCount, botKing);
    }

    if (chosenMove == -1 && bot.difficulty >= 2)
    {
        chosenMove = find_attack_move(moves, moveCount);
    }

    if (chosenMove == -1 && bot.difficulty >= 3)
    {
        chosenMove = find_closest_move(moves, moveCount, playerKing);
    }

    if (chosenMove == -1)
    {
        chosenMove = rand() % moveCount;
    }

    UpdateBoardPosition(moves[chosenMove].from, moves[chosenMove].to);
    whiteMoves--;
}

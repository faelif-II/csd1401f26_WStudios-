#include "cprocessing.h"
#include "bot_ai.h"
#include "../ChessEngine/chessengine.h"
#include "../CardLogic/cardlogic.h"
#include "../Blackjack/blackjackengine.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

bot_state bot;

void bot_init(int difficulty_level)
{
    srand((unsigned int)time(NULL));
    bot.difficulty = difficulty_level;
    bot.lives = 3;
    bot.action_timer = 120;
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

    if (moves <= 0)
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

    if (bot_get_handsize() > 0)
    {
        int best_summon_position = 0;

        for (int c = 1; c <= 2; c++)
        {
            for (int r = 1; r <= 8; r++)
            {
                int position = c * 10 + r;
                if (GetPieceTypeFromBoardPosition(position) == EMPTY)
                {
                    best_summon_position = position;
                    break;
                }
            }
            if (best_summon_position != 0) break;
        }

        if (best_summon_position != 0)
        {
            bot_use_card(0, best_summon_position);
            moves--;
            return;
        }
    }
    
    int player_king_position = 0;
    int bot_king_position = 0;

    for (int c = 1; c <= 8; c++)
    {
        for (int r = 1; r <= 8; r++)
        {
            int position = c * 10 + r;
            PIECE_TYPE pType = GetPieceTypeFromBoardPosition(position);
            if (pType == B_KING) player_king_position = position;
            if (pType == W_KING) bot_king_position = position;
        }
    }
    
    printf("Player King Position: %d, Bot King Position: %d\n", player_king_position, bot_king_position);
    
    int valid_from[512];
    int valid_to[512];
    int move_count = 0;

    for (int c1 = 1; c1 <= 8; c1++)
    {
        for (int r1 = 1; r1 <= 8; r1++)
        {
            int from_position = c1 * 10 + r1;
            PIECE_TYPE p = GetPieceTypeFromBoardPosition(from_position);

            if (p >= 10 && p < 16 && CheckIfPieceHasACooldown(from_position) == -1)
            {
                for (int c2 = 1; c2 <= 8; c2++)
                {
                    for (int r2 = 1; r2 <= 8; r2++)
                    {
                        int to_position = c2 * 10 + r2;
                        if (CheckIfValidMove(from_position, to_position))
                        {
                            valid_from[move_count] = from_position;
                            valid_to[move_count] = to_position;
                            move_count++;
                        }
                    }
                }
            }
        }
    }
    
    int chosen_move = -1;

    if (bot.difficulty >= 3)
    {
        for (int i = 0; i < move_count; i++)
        {
            if (valid_to[i] == player_king_position)
            {
                chosen_move = i;
                break;
            }
        }
    }

    if (chosen_move == -1 && bot.difficulty >= 2)
    {
        int is_threatened = 0;
        for (int c = 1; c <= 8; c++)
        {
            for (int r = 1; r <= 8; r++)
            {
                int position = c * 10 + r;
                PIECE_TYPE p = GetPieceTypeFromBoardPosition(position);
                if (p >= 10 && CheckIfValidMove(bot_king_position, position))
                {
                    is_threatened = 1;
                    break;
                }
            }
            if (is_threatened) break;
        }
        if (is_threatened)
        {
            for (int i = 0; i < move_count; i++)
            {
                if (valid_from[i] == bot_king_position)
                {
                    chosen_move = i;
                    break;
                }
            }
        }
    }

    if (chosen_move == -1 && move_count > 0)
    {
        chosen_move = rand() % move_count;
    }

    if (chosen_move != -1)
    {
        UpdateBoardPosition(valid_from[chosen_move], valid_to[chosen_move]);
        moves--;
    }
    else
    {
        moves = 0;
    }
    
    blackjackBotPlay();
}

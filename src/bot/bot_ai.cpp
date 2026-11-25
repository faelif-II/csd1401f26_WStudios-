#include "cprocessing.h"
#include "../ChessEngine/chessengine.h"
#include "../CardLogic/cardlogic.h"
#include "../Blackjack/blackjackengine.h"
#include "bot_ai.h"
#include <stdlib.h>
#include <time.h>
#include <stdio.h>

bot_state bot;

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

    if ((gameTurnState == TURN_PLAYER && !blackMoves) || (gameTurnState == TURN_OPPONENT && !whiteMoves))
    {
        //Do not give the player control until the bot has finished Blackjack
        //and its winning card has landed in the secondary hand.
        if (blackjackBotTurnComplete() == true)
        {
            NewTurn();
        }
        return;
    }

    if (bot.action_timer > 0)
    {
        bot.action_timer--;
        return;
    }
    bot.action_timer = 50;

    if (bot_get_handsize() > 0 && !card_logic_secondary_blackjack_draw_active())
    {
        int selected_card = -1;
        int selected_position = 0;

        for (int card = 0; card < bot_get_handsize(); card++)
        {
            abilityID ability = (abilityID)bot_get_card_ability(card);
            for (int row = 1; row <= 8 && selected_position == 0; row++)
            {
                for (int column = 1; column <= 8; column++)
                {
                    int position = row * 10 + column;
                    PIECE_TYPE piece = GetPieceTypeFromBoardPosition(position);
                    bool valid_target = false;

                    if (ability <= ability_summonqueen)
                    {
                        valid_target = piece == EMPTY &&
                            isSummonOnValidPosition(position, GetPieceByAbilityID(ability));
                    }
                    else if (ability >= ability_promotepawn &&
                             ability <= ability_promotequeen)
                    {
                        valid_target = piece != EMPTY && piece != W_KING &&
                            piece != B_KING && piece >= W_PAWN && piece <= W_KING;
                    }
                    else if (ability == ability_fireball)
                    {
                        valid_target = piece == B_PAWN || piece == B_FIRSTPAWN ||
                            piece == B_KNIGHT || piece == B_BISHOP ||
                            piece == B_ROOK || piece == B_QUEEN;
                    }
                    else if (ability == ability_swap)
                    {
                        valid_target = piece >= W_PAWN && piece <= W_QUEEN;
                    }
                    else if (ability == ability_extraturn)
                    {
                        valid_target = true;
                    }

                    if (valid_target)
                    {
                        selected_card = card;
                        selected_position = position;
                        break;
                    }
                }
            }
            if (selected_card != -1) break;
        }

        if (selected_card != -1)
        {
            bot_use_card(selected_card, selected_position);
            gameTurnState == TURN_PLAYER ? blackMoves-- : whiteMoves--;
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
        gameTurnState == TURN_PLAYER ? blackMoves-- : whiteMoves--;
    }
    else
    {
        gameTurnState == TURN_PLAYER ? blackMoves = 0 : whiteMoves = 0;
    }
}

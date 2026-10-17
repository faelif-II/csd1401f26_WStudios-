#include "bot_ai.h"
#include <stdlib.h>
#include <time.h>

bot_state bot;

void bot_init(int difficulty_level)
{
    srand((unsigned int)time(NULL));
    
    bot.difficulty = difficulty_level;
    bot.lives = 3;
    
    bot.summon_cards_count = 5;
    bot.ability_cards_count = 2;
    bot.actions_left = 0;
}

void bot_place_king(int king_top_side)
{
    srand((unsigned int)time(NULL));
    
    bot.difficulty = difficulty;
    bot.lives = 3;
    
    bot.summon_cards_count = 5;
    bot.ability_cards_count = 2;
    bot.actions_left = 0;
}

void bot_blackjack_result(int won_blackjack)
{
    if (won_blackjack)
    {
        // TODO: Draw from card deck system.
    }
    else
    {
        // White side
    }
    
    // TODO: Chess Board System to place king at the king position
}

void bot_perform_action(void)
{
    if (bot.actions_left <= 0) return;

    if (bot.difficulty == 1)
    {
        int random_action = rand() % 2;

        if (random_action == 0 && bot.summon_cards_count > 0)
        {
            bot.summon_cards_count--;
            // TODO: Chess Board System to place pawn at random empty x,y 
        }
        else
        {
            // TODO: Pick random piece and move it to a random valid position
        }
    }
    
    else if (bot.difficulty == 2)
    {
        int is_in_check = 0; // TODO: Check if king is in danger

        if (is_in_check)
        {
            // TODO: Move king to a safe box
        }
        else if (bot.summon_cards_count > 0)
        {
            bot.summon_cards_count--;
            // TODO: Place pawn next to king pos
        }
        else
        {
            // TODO: Pick a piece and advance it
        }
    }
    
    else if (bot.difficulty == 3)
    {
        int can_eat_player_king = 0;
        int is_in_check = 0;

        if (can_eat_player_king)
        {
            // TODO: MOve pice to eat player king
        }
        else if (is_in_check)
        {
            // TODO: Move king away or move piece to block check
        }
        else if (bot.summon_cards_count > 0)
        {
            bot.summon_cards_count--;
        }
        else
        {
            // TODO: Move piece toward the player king
        }
    }
    
    bot.actions_left--;
}

void bot_play_blackjack(void)
{
    // Example
    int bot_hand_value = 12;

    if (bot.difficulty == 1)
    {
        // Easy: To stop hitting till 14 
        while (bot_hand_value < 14)
        {
            bot_hand_value += 2; // Simulation
        }
    }
    else if (bot.difficulty == 2)
    {
        // Medium: To hit till 17
        while (bot_hand_value < 17)
        {
            bot_hand_value += 5; // Simulation
        }
    }
    else if (bot.difficulty == 3)
    {
        // Hard: Push luck and hit till 18
        while (bot_hand_value < 18)
        {
            bot_hand_value += 6; // Simulation
        }
    }

    if (bot_hand_value > 21)
    {
        return 0;
    }
    
    return 1;
}

void bot_blackjack_result(int won_blackjack)
{
    if (won_blackjack)
    {
        // TODO: Shared card decl system function
        if (rand() % 2 == 0)
        {
            bot.summon_cards_count++;
        }
        else
        {
            bot.ability_cards_count++;
        }
    }
    // IF lost skip
    return 0; 
}

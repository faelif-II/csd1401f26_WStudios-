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
    
}

void bot_start_turn()
{
    bot.actions_left = 2;
}

void bot_perform_action()
{
    if (bot.actions_left <= 0)
    {
        return;
    }
    
    // TODO: Implement bot difficulty logic decision.
    
    bot.actions_left--;
}

void bot_blackjack_result(int won_blackjack)
{
    if (won_blackjack)
    {
        // TODO: Draw from card deck system.
    }
}
